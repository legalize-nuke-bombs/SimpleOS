set(PICOLIBC_EXTRA_COMPILE_OPTIONS
    --target=x86_64-unknown-elf
    -ffreestanding
    -fPIE
    -fno-stack-check
    -mno-stack-arg-probe
    -mno-red-zone
)
set(__SINGLE_THREAD ON)
set(POSIX_CONSOLE ON)
set(__THREAD_LOCAL_STORAGE OFF)
set(__THREAD_LOCAL_STORAGE_API OFF)
set(TESTS OFF)

add_subdirectory(.. upstream EXCLUDE_FROM_ALL)

add_library(simpleos_libc ALIAS c)
