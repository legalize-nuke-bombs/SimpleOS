file(GLOB SIMPLEOS_SDL_SOURCES CONFIGURE_DEPENDS
    ../upstream/src/*.c
    ../upstream/src/atomic/*.c
    ../upstream/src/audio/*.c
    ../upstream/src/audio/dummy/*.c
    ../upstream/src/camera/*.c
    ../upstream/src/camera/dummy/*.c
    ../upstream/src/core/*.c
    ../upstream/src/cpuinfo/*.c
    ../upstream/src/dialog/*.c
    ../upstream/src/dialog/dummy/*.c
    ../upstream/src/dynapi/*.c
    ../upstream/src/events/*.c
    ../upstream/src/filesystem/*.c
    ../upstream/src/filesystem/dummy/*.c
    ../upstream/src/gpu/*.c
    ../upstream/src/haptic/*.c
    ../upstream/src/haptic/dummy/*.c
    ../upstream/src/hidapi/*.c
    ../upstream/src/io/*.c
    ../upstream/src/io/generic/*.c
    ../upstream/src/joystick/*.c
    ../upstream/src/joystick/dummy/*.c
    ../upstream/src/libm/*.c
    ../upstream/src/loadso/dummy/*.c
    ../upstream/src/locale/*.c
    ../upstream/src/locale/dummy/*.c
    ../upstream/src/main/*.c
    ../upstream/src/main/generic/*.c
    ../upstream/src/misc/*.c
    ../upstream/src/misc/dummy/*.c
    ../upstream/src/power/*.c
    ../upstream/src/process/*.c
    ../upstream/src/process/dummy/*.c
    ../upstream/src/render/*.c
    ../upstream/src/render/software/*.c
    ../upstream/src/sensor/*.c
    ../upstream/src/sensor/dummy/*.c
    ../upstream/src/stdlib/*.c
    ../upstream/src/storage/*.c
    ../upstream/src/storage/generic/*.c
    ../upstream/src/thread/*.c
    ../upstream/src/thread/generic/*.c
    ../upstream/src/time/*.c
    ../upstream/src/timer/*.c
    ../upstream/src/tray/*.c
    ../upstream/src/tray/dummy/*.c
    ../upstream/src/video/*.c
    ../upstream/src/video/dummy/*.c
    ../upstream/src/video/yuv2rgb/*.c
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
    PUBLIC ../upstream/include
    PRIVATE . ../upstream/include/build_config ../upstream/src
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
