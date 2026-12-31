simpleos_configure_elf_linking()

include_directories("${CMAKE_CURRENT_SOURCE_DIR}/applications/window_manager/include")

add_subdirectory(libs/picolibc/simpleos)
add_subdirectory(libs/simple_runtime)
add_subdirectory(libs/SDL3/simpleos)
add_subdirectory(libs/lua)
add_subdirectory(libs/BearSSL)
add_subdirectory(applications)
