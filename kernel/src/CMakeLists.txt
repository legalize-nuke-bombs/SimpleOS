simpleos_configure_elf_linking()

file(GLOB_RECURSE KERNEL_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
add_executable(kernel ${KERNEL_SOURCES} ${SIMPLEOS_SHARED_SOURCES})
target_include_directories(kernel PRIVATE "." "${CMAKE_SOURCE_DIR}/shared/src" "${CMAKE_SOURCE_DIR}/loader/src")
simpleos_configure_elf_target(kernel)

set_target_properties(kernel PROPERTIES
    OUTPUT_NAME "kernel"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
