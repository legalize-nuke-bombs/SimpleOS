cmake_minimum_required(VERSION 4.3)
project(SimpleOS C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_subdirectory(shared/src)
add_subdirectory(kernel/src)

add_subdirectory(applications/src)