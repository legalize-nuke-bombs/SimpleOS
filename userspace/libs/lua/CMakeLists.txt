add_library(simpleos_lua STATIC upstream/onelua.c)

target_compile_definitions(simpleos_lua PRIVATE MAKE_LIB)
target_include_directories(simpleos_lua PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/upstream")
target_link_libraries(simpleos_lua PUBLIC simpleos_libc)
simpleos_set_freestanding_options(simpleos_lua)
target_compile_options(simpleos_lua PRIVATE
    --target=x86_64-unknown-elf
    -fPIE
    -ffunction-sections
    -fdata-sections
    -O2
    -include "${CMAKE_CURRENT_SOURCE_DIR}/simpleos/lua_config.h"
)
