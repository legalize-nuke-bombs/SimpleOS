function(simpleos_set_freestanding_options target)
    target_compile_options(${target} PRIVATE
        -ffreestanding
        -fno-stack-protector
        -mno-stack-arg-probe
        -fno-stack-check
        -mno-red-zone
        -Wall
        -Wextra
        -Wno-unused-parameter
        $<$<CONFIG:Release>:-O2>
    )
    target_link_options(${target} PRIVATE -nostdlib)
endfunction()

function(simpleos_configure_elf_target target)
    simpleos_set_freestanding_options(${target})
    target_compile_options(${target} PRIVATE
        --target=x86_64-unknown-elf
        -fPIE
    )
    target_link_options(${target} PRIVATE
        --target=x86_64-unknown-elf
        -static
        -Wl,-pie
        -Wl,--entry,_start
    )
    set_target_properties(${target} PROPERTIES
        PREFIX ""
        SUFFIX ".elf"
    )
endfunction()

function(simpleos_configure_application_lifecycle target)
    set(linker_script "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/simpleos-app.ld")
    target_compile_options(${target} PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(${target} PRIVATE
        -Wl,--gc-sections
        -Wl,--build-id=sha1
        -T${linker_script}
    )
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${linker_script}")
endfunction()

# CMake's Windows rule adds PE import-library flags that ELF targets do not need.
macro(simpleos_configure_elf_linking)
    set(CMAKE_C_LINK_EXECUTABLE
        "<CMAKE_C_COMPILER> <FLAGS> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>"
    )
endmacro()
