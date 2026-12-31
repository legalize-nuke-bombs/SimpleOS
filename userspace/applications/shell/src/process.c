#include "process.h"
#include <lauxlib.h>
#include <simple_runtime.h>
#include <stdio.h>
#include <stdlib.h>


#define PROCESS_MAX_ARGS 64


static bool process_read_file(const char *path, char **out_data, uint64_t *out_size);
static bool process_execute(const char *path, uint64_t user_args_num, const char **user_args, int64_t *out_exit_code);
static void process_print_execute_error(task_execute_error error);


int process_lua_execute(lua_State *lua) {
    const int argc = lua_gettop(lua);
    if (argc < 1 || argc > PROCESS_MAX_ARGS) {
        return luaL_error(lua, "execute expects a program and at most %d arguments", PROCESS_MAX_ARGS - 1);
    }

    const char *arguments[PROCESS_MAX_ARGS];
    for (int i = 0; i < argc; i++) {
        arguments[i] = luaL_checkstring(lua, i + 1);
    }

    int64_t exit_code;
    if (!process_execute(arguments[0], (uint64_t)(argc - 1), arguments + 1, &exit_code)) {
        lua_pushnil(lua);
        return 1;
    }
    lua_pushinteger(lua, (lua_Integer)exit_code);
    return 1;
}


static bool process_read_file(const char *path, char **out_data, uint64_t *out_size) {
    if (path == nullptr || out_data == nullptr || out_size == nullptr) {
        return false;
    }
    FILE *file = fopen(path, "rb");
    if (file == nullptr) {
        return false;
    }
    if (fseek(file, 0, SEEK_END) != 0) {
        fclose(file);
        return false;
    }
    const int64_t signed_size = ftell(file);
    if (signed_size < 0) {
        fclose(file);
        return false;
    }
    rewind(file);

    const uint64_t size = (uint64_t)signed_size;
    char *data = malloc(size + 1);
    if (data == nullptr) {
        fclose(file);
        return false;
    }
    const uint64_t read = fread(data, 1, size, file);
    fclose(file);
    if (read != size) {
        free(data);
        return false;
    }
    data[size] = 0;
    *out_data = data;
    *out_size = size;
    return true;
}
static bool process_execute(const char *path, const uint64_t user_args_num, const char **user_args, int64_t *out_exit_code) {
    char *data;
    uint64_t data_size;
    if (!process_read_file(path, &data, &data_size)) {
        printf("failed to read executable\n");
        return false;
    }

    const uint64_t stdio[3] = {0, 1, 2};
    const task_execute_result executed = state.api->execute(path, data, data_size, false, stdio, user_args_num, user_args);
    free(data);
    if (!executed.ok) {
        process_print_execute_error(executed.error);
        return false;
    }

    while (true) {
        child_exit exit;
        const child_exit_result result = state.api->take_specific_child_exit(executed.pid, &exit);
        if (result == child_exit_taken) {
            *out_exit_code = exit.exit_code;
            return true;
        }
        if (result == child_exit_no_child) {
            printf("failed to wait for process\n");
            return false;
        }
        if (!state.api->sleep_ns(1000000ULL)) {
            printf("failed to wait for process\n");
            return false;
        }
    }
}
static void process_print_execute_error(const task_execute_error error) {
    const char *message = "failed to execute program";
    switch (error) {
        case task_execute_error_untrusted:
            message = "program is untrusted";
            break;
        case task_execute_error_unsupported_image:
            message = "unsupported executable image";
            break;
        case task_execute_error_invalid_image:
            message = "invalid executable image";
            break;
        case task_execute_error_memory_error:
            message = "not enough memory";
            break;
        case task_execute_error_invalid_argument:
            message = "invalid process arguments";
            break;
        case task_execute_error_pid_exhausted:
            message = "process identifiers exhausted";
            break;
        case task_execute_error_invalid_parent:
            message = "invalid parent process";
            break;
        case task_execute_error_invalid_stdio:
            message = "invalid process stdio";
            break;
    }
    printf("%s\n", message);
}
