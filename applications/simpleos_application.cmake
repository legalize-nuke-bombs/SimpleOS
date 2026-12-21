function(simpleos_add_application name)
    add_executable(${name} ${ARGN})
    set_property(GLOBAL APPEND PROPERTY SIMPLEOS_APPLICATION_TARGETS ${name})
    target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/kernel/src" "${CMAKE_SOURCE_DIR}/shared/src")
    simpleos_configure_elf_target(${name})
    set_target_properties(${name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/ram_fs"
    )
endfunction()
