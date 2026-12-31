#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#include <string.h>


int main(const int argc, char **argv) {
    if (argc != 2 || strncmp(argv[1], "A:/", 3) != 0 || argv[1][3] == '\0') {
        return 1;
    }

    lua_State *state = luaL_newstate();
    if (state == nullptr) {
        return 1;
    }
    luaL_openlibs(state);

    int status = luaL_loadfile(state, argv[1]);
    if (status == LUA_OK) {
        status = lua_pcall(state, 0, LUA_MULTRET, 0);
    }
    lua_close(state);
    return status == LUA_OK ? 0 : 1;
}
