file(GLOB DOOMGENERIC_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/upstream/doomgeneric/*.c"
)
add_library(doomgeneric STATIC ${DOOMGENERIC_SOURCES})
target_include_directories(doomgeneric PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/upstream/doomgeneric")
# SIMPLEOS marks the local read-only save/load guards in m_menu.c.
target_compile_definitions(doomgeneric
    PRIVATE SIMPLEOS
    PUBLIC
        DOOMGENERIC_RESX=320
        DOOMGENERIC_RESY=200
)
target_link_libraries(doomgeneric PRIVATE simpleos_libc)
simpleos_set_freestanding_options(doomgeneric)
target_compile_options(doomgeneric PRIVATE
    --target=x86_64-unknown-elf
    -fPIE
    -ffunction-sections
    -fdata-sections
)

simpleos_add_application(doom)
target_include_directories(doom PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(doom PRIVATE doomgeneric simpleos_sdl)
