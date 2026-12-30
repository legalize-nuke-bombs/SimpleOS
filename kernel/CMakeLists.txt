simpleos_configure_elf_linking()

add_library(simpleos_kernel_api INTERFACE)
target_include_directories(simpleos_kernel_api INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(simpleos_kernel_api INTERFACE simpleos_shared)

file(GLOB_RECURSE KERNEL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
add_executable(kernel ${KERNEL_SOURCES})
target_include_directories(kernel PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(kernel PRIVATE simpleos_loader_api simpleos_kernel_api simpleos_shared_sources simpleos_dlmalloc_sources)
simpleos_configure_elf_target(kernel)
target_compile_options(kernel PRIVATE -mgeneral-regs-only)
target_compile_definitions(kernel PRIVATE
    SIMPLEOS_VERSION_MAJOR=${PROJECT_VERSION_MAJOR}
    SIMPLEOS_VERSION_MINOR=${PROJECT_VERSION_MINOR}
    SIMPLEOS_VERSION_PATCH=${PROJECT_VERSION_PATCH}
)

set_target_properties(kernel PROPERTIES
    OUTPUT_NAME "kernel"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)

add_dependencies(deploy kernel)
install(TARGETS kernel RUNTIME DESTINATION ".")
install(FILES data/config.ini data/signatures.ini DESTINATION ".")
