file(GLOB_RECURSE SIMPLE_RUNTIME_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

add_library(simple_runtime STATIC
        ${SIMPLE_RUNTIME_SOURCES}
)

target_include_directories(simple_runtime PUBLIC include PRIVATE src)
target_link_libraries(simple_runtime
        PUBLIC simpleos_libc simpleos_kernel_api
        PRIVATE simpleos_picolibc_sources simpleos_dlmalloc_sources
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
