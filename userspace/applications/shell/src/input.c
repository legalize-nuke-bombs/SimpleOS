#include "input.h"
#include <simple_runtime.h>
#include <kernel/fs/file_error.h>


#define INPUT_LINE_CAPACITY 1024


static int input_lua_error(lua_State *lua, const char *message);


int input_lua_read_line(lua_State *lua) {
    static char buffer[INPUT_LINE_CAPACITY];
    uint64_t size = 0;
    bool too_long = false;

    while (true) {
        char c;
        const int64_t read = state.api->file_read(0, 1, &c);
        if (read == 1) {
            if (c == '\r') {
                continue;
            }
            if (c == '\n') {
                break;
            }
            if (size + 1 < sizeof(buffer)) {
                buffer[size++] = c;
            }
            else {
                too_long = true;
            }
            continue;
        }
        if (read == file_error_would_block) {
            if (!state.api->sleep_ns(1000000ULL)) {
                return input_lua_error(lua, "failed to wait for shell input");
            }
            continue;
        }
        if (read == 0 && size == 0 && !too_long) {
            lua_pushnil(lua);
            return 1;
        }
        if (read != 0) {
            return input_lua_error(lua, "failed to read shell input");
        }
        break;
    }

    if (too_long) {
        return input_lua_error(lua, "input line is too long");
    }
    lua_pushlstring(lua, buffer, size);
    return 1;
}


static int input_lua_error(lua_State *lua, const char *message) {
    lua_pushnil(lua);
    lua_pushstring(lua, message);
    return 2;
}
