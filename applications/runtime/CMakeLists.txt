add_library(simpleos_runtime STATIC src/runtime.c)

target_include_directories(simpleos_runtime PUBLIC include)
target_link_libraries(simpleos_runtime
    PUBLIC simpleos_libc
    PRIVATE simpleos_kernel_api
)

target_compile_options(simpleos_runtime PRIVATE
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
