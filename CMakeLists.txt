cmake_minimum_required(VERSION 4.3)
project(SimpleOS C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(cmake/dependencies.cmake)

add_subdirectory(src)
