cmake_minimum_required(VERSION 4.0)
project(SimpleOS C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(cmake/SimpleOS.cmake)

add_subdirectory(shared/src)
add_subdirectory(loader/src)
add_subdirectory(kernel/src)
add_subdirectory(applications/src)

include(cmake/SimpleOSDeploy.cmake)
