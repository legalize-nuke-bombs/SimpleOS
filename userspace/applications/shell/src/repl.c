#include "repl.h"
#include <lauxlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "input.h"


#define REPL_EOF_MARK "<eof>"


static bool repl_read_line(lua_State *state, char **out_line, bool *out_eof);
static bool repl_append_line(char **buffer, uint64_t *size, const char *line);
static bool repl_is_blank(const char *buffer);
static bool repl_run_buffer(lua_State *state, const char *buffer, uint64_t size);
static int repl_load_expression(lua_State *state, const char *buffer, uint64_t size);
static bool repl_is_incomplete(lua_State *state);
static void repl_print_error(lua_State *state);
static int repl_help(lua_State *state);
static int repl_exit(lua_State *state);


bool repl_run(lua_State *const state) {
    if (state == nullptr) {
        return false;
    }

    lua_pushcfunction(state, repl_help);
    lua_setglobal(state, "help");
    lua_pushcfunction(state, repl_exit);
    lua_setglobal(state, "exit");
    puts("SimpleOS shell. Type 'help()' for help.");
    fflush(stdout);

    char *buffer = nullptr;
    uint64_t buffer_size = 0;
    bool continuing = false;
    bool result = true;
    while (true) {
        fputs(continuing ? ">>" : ">", stdout);
        fflush(stdout);

        char *line;
        bool eof;
        if (!repl_read_line(state, &line, &eof)) {
            result = false;
            break;
        }
        if (eof) {
            if (continuing) {
                fputs("incomplete input\n", stderr);
                result = false;
            }
            break;
        }
        if (!repl_append_line(&buffer, &buffer_size, line)) {
            fputs("not enough memory\n", stderr);
            free(line);
            result = false;
            break;
        }
        free(line);

        if (!continuing && repl_is_blank(buffer)) {
            free(buffer);
            buffer = nullptr;
            buffer_size = 0;
            continue;
        }
        if (repl_run_buffer(state, buffer, buffer_size)) {
            free(buffer);
            buffer = nullptr;
            buffer_size = 0;
            continuing = false;
        }
        else {
            continuing = true;
        }
    }

    free(buffer);
    return result;
}


static bool repl_read_line(lua_State *const state, char **const out_line, bool *const out_eof) {
    *out_line = nullptr;
    *out_eof = false;
    lua_pushcfunction(state, input_lua_read_line);
    if (lua_pcall(state, 0, 2, 0) != LUA_OK) {
        repl_print_error(state);
        lua_pop(state, 1);
        return false;
    }
    if (!lua_isnil(state, -1)) {
        repl_print_error(state);
        lua_pop(state, 2);
        return false;
    }
    if (lua_isnil(state, -2)) {
        *out_eof = true;
        lua_pop(state, 2);
        return true;
    }

    const char *const text = lua_tostring(state, -2);
    if (text == nullptr) {
        fputs("failed to read shell input\n", stderr);
        lua_pop(state, 2);
        return false;
    }
    const uint64_t size = strlen(text);
    char *const copy = malloc(size + 1);
    if (copy == nullptr) {
        fputs("not enough memory\n", stderr);
        lua_pop(state, 2);
        return false;
    }
    memcpy(copy, text, size + 1);
    lua_pop(state, 2);
    *out_line = copy;
    return true;
}
static bool repl_append_line(char **const buffer, uint64_t *const size, const char *const line) {
    const uint64_t line_size = strlen(line);
    const uint64_t separator = *size ? 1 : 0;
    if (*size > UINT64_MAX - separator - 1 || line_size > UINT64_MAX - *size - separator - 1) {
        return false;
    }

    const uint64_t new_size = *size + separator + line_size;
    char *const new_buffer = realloc(*buffer, new_size + 1);
    if (new_buffer == nullptr) {
        return false;
    }
    if (separator) {
        new_buffer[*size] = '\n';
    }
    memcpy(new_buffer + *size + separator, line, line_size);
    new_buffer[new_size] = '\0';
    *buffer = new_buffer;
    *size = new_size;
    return true;
}
static bool repl_is_blank(const char *const buffer) {
    for (const char *cursor = buffer; *cursor; cursor++) {
        if (!isspace((unsigned char)*cursor)) {
            return false;
        }
    }
    return true;
}
static bool repl_run_buffer(lua_State *const state, const char *const buffer, const uint64_t size) {
    bool statement_incomplete = false;
    bool expression = false;
    int status = luaL_loadbufferx(state, buffer, size, "=stdin", nullptr);
    if (status == LUA_ERRSYNTAX) {
        statement_incomplete = repl_is_incomplete(state);
        lua_pop(state, 1);
        status = repl_load_expression(state, buffer, size);
        expression = status == LUA_OK;
    }
    if (status != LUA_OK) {
        if (status == LUA_ERRSYNTAX && (statement_incomplete || repl_is_incomplete(state))) {
            lua_pop(state, 1);
            return false;
        }
        repl_print_error(state);
        lua_pop(state, 1);
        return true;
    }

    status = lua_pcall(state, 0, expression ? LUA_MULTRET : 0, 0);
    if (status != LUA_OK) {
        repl_print_error(state);
        lua_pop(state, 1);
        return true;
    }

    const int results = lua_gettop(state);
    if (results) {
        lua_getglobal(state, "print");
        lua_insert(state, 1);
        if (lua_pcall(state, results, 0, 0) != LUA_OK) {
            repl_print_error(state);
            lua_pop(state, 1);
        }
        fflush(stdout);
    }
    lua_settop(state, 0);
    return true;
}
static int repl_load_expression(lua_State *const state, const char *const buffer, const uint64_t size) {
    const uint64_t prefix_size = sizeof("return ") - 1;
    if (size > UINT64_MAX - prefix_size - 1) {
        lua_pushliteral(state, "input is too long");
        return LUA_ERRMEM;
    }

    char *const expression = malloc(size + prefix_size + 1);
    if (expression == nullptr) {
        lua_pushliteral(state, "not enough memory");
        return LUA_ERRMEM;
    }
    memcpy(expression, "return ", prefix_size);
    memcpy(expression + prefix_size, buffer, size);
    expression[size + prefix_size] = '\0';
    const int status = luaL_loadbufferx(state, expression, size + prefix_size, "=stdin", nullptr);
    free(expression);
    return status;
}
static bool repl_is_incomplete(lua_State *const state) {
    const char *const message = lua_tostring(state, -1);
    if (message == nullptr) {
        return false;
    }
    const uint64_t size = strlen(message);
    const uint64_t mark_size = sizeof(REPL_EOF_MARK) - 1;
    return size >= mark_size && strcmp(message + size - mark_size, REPL_EOF_MARK) == 0;
}
static void repl_print_error(lua_State *const state) {
    const char *const message = lua_tostring(state, -1);
    fprintf(stdout, "%s\n", message != nullptr ? message : "execution failed");
    fflush(stdout);
}
static int repl_help(lua_State *const state) {
    puts("execute(path, ...) - Run a program and print its exit code");
    puts("exit([code]) - Exit the shell");
    return 0;
}
static int repl_exit(lua_State *const state) {
    const int code = (int)luaL_optinteger(state, 1, 0);
    lua_close(state);
    exit(code);
}
