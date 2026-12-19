simpleos_add_application(hello_world start.c main.c)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_custom_command(TARGET hello_world POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/kernel/data"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:hello_world>"
            "${CMAKE_SOURCE_DIR}/kernel/data/hello_world.elf"
        VERBATIM
    )
endif()

add_dependencies(SimpleOS hello_world)