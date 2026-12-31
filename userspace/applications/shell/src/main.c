#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <stdio.h>
#include "input.h"
#include "process.h"
#include "repl.h"


int main(const int argc, char **argv) {
    if (argc != 1) {
        fprintf(stderr, "usage: %s\n", argv[0]);
        return 1;
    }

    lua_State *state = luaL_newstate();
    if (state == nullptr) {
        fprintf(stderr, "failed to create Lua state\n");
        return 1;
    }
    luaL_openlibs(state);
    lua_pushcfunction(state, input_lua_read_line);
    lua_setglobal(state, "readline");
    lua_pushcfunction(state, process_lua_execute);
    lua_setglobal(state, "execute");

    const bool result = repl_run(state);
    lua_close(state);
    return result ? 0 : 1;
}
