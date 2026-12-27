file(GLOB_RECURSE BEARSSL_SOURCES CONFIGURE_DEPENDS "src/*.c")

add_library(bearssl STATIC ${BEARSSL_SOURCES})

target_include_directories(bearssl
        PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/inc"
        PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(bearssl PRIVATE simpleos_libc)

target_compile_options(bearssl PRIVATE
        --target=x86_64-unknown-elf
        -ffreestanding
        -fPIE
        -O2
        -ffunction-sections
        -fdata-sections
        -fno-stack-protector
        -fno-stack-check
        -mno-stack-arg-probe
        -mno-red-zone
)
