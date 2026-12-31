#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <stdio.h>
#include "input.h"
#include "process.h"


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

    int status = luaL_loadfile(state, "A:/shell.lua");
    if (status == LUA_OK) {
        status = lua_pcall(state, 0, LUA_MULTRET, 0);
    }
    if (status != LUA_OK) {
        const char *message = lua_tostring(state, -1);
        fprintf(stderr, "%s\n", message != nullptr ? message : "shell script failed");
    }
    lua_close(state);
    return status == LUA_OK ? 0 : 1;
}
