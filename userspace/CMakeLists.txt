simpleos_configure_elf_linking()

include(simpleos_application.cmake)

add_subdirectory(libs/picolibc/simpleos)
add_subdirectory(libs/SDL3/simpleos)
add_subdirectory(libs/simple_runtime)





add_subdirectory(applications/vterminal)
add_subdirectory(applications/window_manager)

add_subdirectory(applications/initd)

add_subdirectory(applications/hello_world)
add_subdirectory(applications/sysinfo)
add_subdirectory(applications/lua)