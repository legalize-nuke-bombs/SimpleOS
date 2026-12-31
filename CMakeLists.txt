cmake_minimum_required(VERSION 4.0)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_BINARY_DIR)
    message(FATAL_ERROR "In-source builds are not supported; use the debug or release preset")
endif()
project(SimpleOS VERSION 0.6.2 LANGUAGES C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)
add_compile_options(
    "-ffile-prefix-map=${CMAKE_SOURCE_DIR}=."
    "-ffile-prefix-map=${CMAKE_BINARY_DIR}=./build"
    -fdebug-compilation-dir=.
)

include(cmake/SimpleOS.cmake)
include(cmake/SimpleOSApplication.cmake)

set(SIMPLEOS_DEPLOY_DIR "${CMAKE_BINARY_DIR}/deploy")
set(SIMPLEOS_DEPLOY_BOOT_DIR "${SIMPLEOS_DEPLOY_DIR}/EFI/BOOT")

add_custom_target(deploy
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${SIMPLEOS_DEPLOY_BOOT_DIR}"
    COMMAND "${CMAKE_COMMAND}"
        "-DCMAKE_INSTALL_PREFIX=${SIMPLEOS_DEPLOY_BOOT_DIR}"
        -P "${CMAKE_BINARY_DIR}/cmake_install.cmake"
    COMMENT "Deploying SimpleOS to ${SIMPLEOS_DEPLOY_BOOT_DIR}"
    VERBATIM
)

add_subdirectory(shared)
add_subdirectory(loader)
add_subdirectory(kernel)
add_subdirectory(userspace)

simpleos_register_deploy_file("BOOTX64.EFI" "loader")
simpleos_register_deploy_file("kernel.elf" "kernel")
simpleos_register_deploy_file("config.ini" "kernel")
simpleos_register_deploy_file("signatures.ini" "kernel")
