simpleos_add_application(window_manager src/main.c)
target_link_libraries(window_manager PRIVATE simpleos_sdl)
target_link_options(window_manager PRIVATE -Wl,--gc-sections)
set_property(GLOBAL APPEND PROPERTY SIMPLEOS_APPLICATION_DATA_FILES "${CMAKE_CURRENT_SOURCE_DIR}/data/1.png")
