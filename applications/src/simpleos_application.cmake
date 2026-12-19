function(simpleos_add_application name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/kernel/src" "${CMAKE_SOURCE_DIR}/shared/src")

    target_compile_options(${name} PRIVATE
            --target=x86_64-unknown-elf
            -ffreestanding
            -fPIE
            -fno-stack-protector
            -mno-stack-arg-probe
            -fno-stack-check
            -mno-red-zone
            -mgeneral-regs-only
            -Wall
            -Wextra
    )
    target_link_options(${name} PRIVATE
            --target=x86_64-unknown-elf
            -static
            -Wl,-pie
            -nostdlib
            -Wl,--entry,_start
    )
    set_target_properties(${name} PROPERTIES
            PREFIX ""
            SUFFIX ".elf"
    )

    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_custom_command(TARGET ${name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_SOURCE_DIR}/kernel/data"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "$<TARGET_FILE:${name}>"
                "${CMAKE_SOURCE_DIR}/kernel/data/"
                VERBATIM
        )
    endif()

    add_dependencies(SimpleOS ${name})
endfunction()
