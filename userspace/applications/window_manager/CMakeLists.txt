simpleos_add_application(window_manager)
target_link_libraries(window_manager PRIVATE simpleos_sdl bearssl)
target_link_options(window_manager PRIVATE -Wl,--gc-sections)
