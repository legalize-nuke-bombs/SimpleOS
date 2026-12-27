cmake_minimum_required(VERSION 4.0)
project(SimpleOS C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(cmake/SimpleOS.cmake)
include(cmake/SimpleOSApplication.cmake)

set(SIMPLEOS_DEPLOY_DIR "${CMAKE_BINARY_DIR}/deploy" CACHE PATH "Root directory for the SimpleOS EFI deployment")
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
