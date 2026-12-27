function(simpleos_add_application name)
    file(GLOB_RECURSE APPLICATION_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
    if(NOT APPLICATION_SOURCES AND NOT ARGN)
        message(FATAL_ERROR "Application ${name} has no sources")
    endif()

    add_executable(${name} ${APPLICATION_SOURCES} ${ARGN})
    target_link_libraries(${name} PRIVATE simple_runtime)
    simpleos_configure_elf_target(${name})

    add_dependencies(deploy ${name})
    install(TARGETS ${name} RUNTIME DESTINATION ".")
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/data/" DESTINATION "." OPTIONAL)
endfunction()
