file(GLOB SIMPLEOS_SDL_SOURCES CONFIGURE_DEPENDS
    ../SDL3/src/*.c
    ../SDL3/src/atomic/*.c
    ../SDL3/src/audio/*.c
    ../SDL3/src/audio/dummy/*.c
    ../SDL3/src/camera/*.c
    ../SDL3/src/camera/dummy/*.c
    ../SDL3/src/core/*.c
    ../SDL3/src/cpuinfo/*.c
    ../SDL3/src/dialog/*.c
    ../SDL3/src/dialog/dummy/*.c
    ../SDL3/src/dynapi/*.c
    ../SDL3/src/events/*.c
    ../SDL3/src/filesystem/*.c
    ../SDL3/src/filesystem/dummy/*.c
    ../SDL3/src/gpu/*.c
    ../SDL3/src/haptic/*.c
    ../SDL3/src/haptic/dummy/*.c
    ../SDL3/src/hidapi/*.c
    ../SDL3/src/io/*.c
    ../SDL3/src/io/generic/*.c
    ../SDL3/src/joystick/*.c
    ../SDL3/src/joystick/dummy/*.c
    ../SDL3/src/libm/*.c
    ../SDL3/src/loadso/dummy/*.c
    ../SDL3/src/locale/*.c
    ../SDL3/src/locale/dummy/*.c
    ../SDL3/src/main/*.c
    ../SDL3/src/main/generic/*.c
    ../SDL3/src/misc/*.c
    ../SDL3/src/misc/dummy/*.c
    ../SDL3/src/power/*.c
    ../SDL3/src/process/*.c
    ../SDL3/src/process/dummy/*.c
    ../SDL3/src/render/*.c
    ../SDL3/src/render/software/*.c
    ../SDL3/src/sensor/*.c
    ../SDL3/src/sensor/dummy/*.c
    ../SDL3/src/stdlib/*.c
    ../SDL3/src/storage/*.c
    ../SDL3/src/storage/generic/*.c
    ../SDL3/src/thread/*.c
    ../SDL3/src/thread/generic/*.c
    ../SDL3/src/time/*.c
    ../SDL3/src/timer/*.c
    ../SDL3/src/tray/*.c
    ../SDL3/src/tray/dummy/*.c
    ../SDL3/src/video/*.c
    ../SDL3/src/video/dummy/*.c
    ../SDL3/src/video/yuv2rgb/*.c
)
list(FILTER SIMPLEOS_SDL_SOURCES EXCLUDE REGEX "SDL_steam_virtual_gamepad\\.c$")
list(REMOVE_DUPLICATES SIMPLEOS_SDL_SOURCES)

add_library(simpleos_sdl STATIC
    ${SIMPLEOS_SDL_SOURCES}
    video.c
    window.c
    events.c
    joystick.c
    timer.c
    time.c
)

target_compile_definitions(simpleos_sdl PRIVATE SDL_PLATFORM_PRIVATE=1)
target_include_directories(simpleos_sdl
    PUBLIC ../SDL3/include
    PRIVATE . ../SDL3/include/build_config ../SDL3/src
)
target_link_libraries(simpleos_sdl PRIVATE simple_runtime)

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
