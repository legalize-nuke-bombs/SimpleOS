simpleos_add_application(doom)
# SIMPLEOS marks the local read-only save/load guards in m_menu.c.
target_compile_definitions(doom PRIVATE
    SIMPLEOS
    DOOMGENERIC_RESX=320
    DOOMGENERIC_RESY=200
)
target_include_directories(doom PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(doom PRIVATE simpleos_sdl)
