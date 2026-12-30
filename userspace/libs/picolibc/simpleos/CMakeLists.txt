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
set(ENABLE_MALLOC OFF)
set(__STDIO_EXIT_FLUSH ON)

add_subdirectory(../picolibc upstream EXCLUDE_FROM_ALL)

add_library(simpleos_libc ALIAS c)

file(GLOB SIMPLEOS_PICOLIBC_PORT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
add_library(simpleos_picolibc_sources INTERFACE)
target_sources(simpleos_picolibc_sources INTERFACE ${SIMPLEOS_PICOLIBC_PORT_SOURCES})
