function(simpleos_add_application name)
    add_executable(${name} ${ARGN})
    set_property(GLOBAL APPEND PROPERTY SIMPLEOS_APPLICATION_TARGETS ${name})
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/data")
        set_property(TARGET ${name} PROPERTY SIMPLEOS_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data")
    endif()
    target_link_libraries(${name} PRIVATE simple_runtime)
    simpleos_configure_elf_target(${name})
    set_target_properties(${name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/ram_fs"
    )
endfunction()
