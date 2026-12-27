add_library(simpleos_shared INTERFACE)
target_include_directories(simpleos_shared INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

file(GLOB_RECURSE SIMPLEOS_SHARED_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")

add_library(simpleos_shared_sources INTERFACE)
target_sources(simpleos_shared_sources INTERFACE ${SIMPLEOS_SHARED_SOURCES})
target_link_libraries(simpleos_shared_sources INTERFACE simpleos_shared)
