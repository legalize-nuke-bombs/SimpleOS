set(CMAKE_C_LINK_EXECUTABLE
    "<CMAKE_C_COMPILER> <FLAGS> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>"
)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
add_executable(Kernel ${SOURCES} ${SIMPLEOS_SHARED_SOURCES})
target_include_directories(Kernel PRIVATE "." "${CMAKE_SOURCE_DIR}/shared/src" "${CMAKE_SOURCE_DIR}/loader/src")

target_compile_options(Kernel PRIVATE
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
    $<$<CONFIG:Release>:-O2>
)
target_link_options(Kernel PRIVATE
    --target=x86_64-unknown-elf
    -static
    -Wl,-pie
    -nostdlib
    -Wl,--entry,_start
)

set_target_properties(Kernel PROPERTIES
    PREFIX ""
    SUFFIX ".elf"
    OUTPUT_NAME "kernel"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
