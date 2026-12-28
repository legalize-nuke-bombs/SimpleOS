simpleos_add_application(doom)
target_compile_definitions(doom PRIVATE
    NORMALUNIX
    LINUX
    DOOMGENERIC_RESX=320
    DOOMGENERIC_RESY=200
)
target_include_directories(doom PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(doom PRIVATE simpleos_sdl)
target_link_options(doom PRIVATE -Wl,--gc-sections)
