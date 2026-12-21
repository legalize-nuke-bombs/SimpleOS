simpleos_add_application(window_manager src/start.c src/main.c)
target_link_libraries(window_manager PRIVATE simpleos_sdl)
