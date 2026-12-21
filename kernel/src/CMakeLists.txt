simpleos_configure_elf_linking()

add_library(simpleos_kernel_api INTERFACE)
target_include_directories(simpleos_kernel_api INTERFACE "${CMAKE_SOURCE_DIR}/kernel/include")
target_link_libraries(simpleos_kernel_api INTERFACE simpleos_shared)

file(GLOB_RECURSE KERNEL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
add_executable(kernel ${KERNEL_SOURCES} ${SIMPLEOS_SHARED_SOURCES})
target_include_directories(kernel PRIVATE ".")
target_link_libraries(kernel PRIVATE simpleos_loader_api simpleos_kernel_api)
simpleos_configure_elf_target(kernel)
target_compile_options(kernel PRIVATE -mgeneral-regs-only)

set_target_properties(kernel PROPERTIES
    OUTPUT_NAME "kernel"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
