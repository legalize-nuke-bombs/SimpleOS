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
            -Wno-unused-parameter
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
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/ram_fs"
    )
endfunction()
