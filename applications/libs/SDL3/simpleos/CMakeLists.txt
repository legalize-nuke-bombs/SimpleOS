add_library(simpleos_sdl STATIC
    ../src/SDL.c
)

target_include_directories(simpleos_sdl
    PUBLIC ../include
    PRIVATE ../include/build_config ../src
)
target_link_libraries(simpleos_sdl PRIVATE simpleos_libc)

target_compile_options(simpleos_sdl PRIVATE
    --target=x86_64-unknown-elf
    -ffreestanding
    -fPIE
    -fno-stack-protector
    -fno-stack-check
    -mno-stack-arg-probe
    -mno-red-zone
)
