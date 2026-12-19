set(CMAKE_C_LINK_EXECUTABLE
    "<CMAKE_C_COMPILER> <FLAGS> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>"
)

include(simpleos_application.cmake)

add_subdirectory(hello_world)
add_subdirectory(entropy)