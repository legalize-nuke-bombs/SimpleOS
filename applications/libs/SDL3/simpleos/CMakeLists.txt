file(GLOB SIMPLEOS_SDL_SOURCES CONFIGURE_DEPENDS
    ../src/*.c
    ../src/atomic/*.c
    ../src/audio/*.c
    ../src/audio/dummy/*.c
    ../src/camera/*.c
    ../src/camera/dummy/*.c
    ../src/core/*.c
    ../src/cpuinfo/*.c
    ../src/dialog/*.c
    ../src/dynapi/*.c
    ../src/events/*.c
    ../src/filesystem/*.c
    ../src/filesystem/dummy/*.c
    ../src/gpu/*.c
    ../src/haptic/*.c
    ../src/haptic/dummy/*.c
    ../src/hidapi/*.c
    ../src/io/*.c
    ../src/io/generic/*.c
    ../src/joystick/*.c
    ../src/joystick/dummy/*.c
    ../src/libm/*.c
    ../src/loadso/dummy/*.c
    ../src/locale/*.c
    ../src/locale/dummy/*.c
    ../src/main/*.c
    ../src/main/generic/*.c
    ../src/misc/*.c
    ../src/misc/dummy/*.c
    ../src/power/*.c
    ../src/process/*.c
    ../src/process/dummy/*.c
    ../src/render/*.c
    ../src/render/software/*.c
    ../src/sensor/*.c
    ../src/sensor/dummy/*.c
    ../src/stdlib/*.c
    ../src/storage/*.c
    ../src/storage/generic/*.c
    ../src/thread/*.c
    ../src/thread/generic/*.c
    ../src/time/*.c
    ../src/timer/*.c
    ../src/tray/*.c
    ../src/tray/dummy/*.c
    ../src/video/*.c
    ../src/video/dummy/*.c
    ../src/video/yuv2rgb/*.c
)
list(FILTER SIMPLEOS_SDL_SOURCES EXCLUDE REGEX "SDL_steam_virtual_gamepad\\.c$")
list(REMOVE_DUPLICATES SIMPLEOS_SDL_SOURCES)

add_library(simpleos_sdl STATIC
    ${SIMPLEOS_SDL_SOURCES}
    disabled_joystick.c
    platform.c
)

target_compile_definitions(simpleos_sdl PRIVATE SDL_PLATFORM_PRIVATE=1)
target_include_directories(simpleos_sdl
    PUBLIC ../include
    PRIVATE . ../include/build_config ../src
)
target_link_libraries(simpleos_sdl PRIVATE simpleos_libc)

target_compile_options(simpleos_sdl PRIVATE
    --target=x86_64-unknown-elf
    -ffreestanding
    -fPIE
    -ffunction-sections
    -fdata-sections
    -fno-stack-protector
    -fno-stack-check
    -mno-stack-arg-probe
    -mno-red-zone
    -Wno-unknown-pragmas
    -Wno-unused-parameter
)
