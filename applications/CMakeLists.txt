simpleos_configure_elf_linking()

include(simpleos_application.cmake)

add_subdirectory(libs/picolibc/simpleos)
add_subdirectory(libs/SDL3/simpleos)
add_subdirectory(libs/simple_runtime)
add_subdirectory(hello_world)
add_subdirectory(entropy)
add_subdirectory(vterminal)
add_subdirectory(window_manager)
add_subdirectory(initd)