simpleos_add_application(window_manager src/main.c)
target_link_libraries(window_manager PRIVATE simpleos_sdl)
target_link_options(window_manager PRIVATE -Wl,--gc-sections)
