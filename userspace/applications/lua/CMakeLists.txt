simpleos_add_application(lua onelua.c)
target_compile_definitions(lua PRIVATE MAKE_LUA)
target_include_directories(lua PRIVATE src)
