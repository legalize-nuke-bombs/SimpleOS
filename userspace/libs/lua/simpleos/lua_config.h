#pragma once

#include <time.h>

#define LUA_PATH_DEFAULT "A:/?.lua"
#define LUA_CPATH_DEFAULT ""
#define l_system(cmd) ((cmd) == nullptr ? 0 : -1)
#define LUA_TMPNAMBUFSIZE 1
#define lua_tmpnam(buffer, error) { (error) = 1; }

clock_t simpleos_elapsed_clock();
#define clock() simpleos_elapsed_clock()
