add_library(simple_runtime STATIC
    src/runtime.c
    src/memory.c
    src/file.c
)

target_include_directories(simple_runtime PUBLIC include)
target_link_libraries(simple_runtime
    PUBLIC simpleos_libc simpleos_kernel_api
)

target_compile_options(simple_runtime PRIVATE
    --target=x86_64-unknown-elf
    -ffreestanding
    -fPIE
    -fno-stack-protector
    -fno-stack-check
    -mno-stack-arg-probe
    -mno-red-zone
    -Wall
    -Wextra
    -Wno-unused-parameter
)
