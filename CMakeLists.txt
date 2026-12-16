cmake_minimum_required(VERSION 4.3)
project(SimpleOS C)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    gnu_efi
    GIT_REPOSITORY https://github.com/ncroxon/gnu-efi.git
    GIT_TAG 4.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(gnu_efi)

add_executable(SimpleOS
        src/main.h
        src/main.c
        src/core/engine.h
        src/core/engine.c
        src/core/engine_boot_context.h
        src/core/version.h
        src/modules/module.h
        src/modules/module.c
        src/modules/module_manager.h
        src/modules/module_manager.c
        src/lib/types.h
        src/modules/core/console_module/console_module.h
        src/modules/core/console_module/console_module.c
        src/modules/user/keyboard_module/keyboard_module.h
        src/modules/user/keyboard_module/keyboard_module.c
        src/lib/saction.h
        src/lib/saction.c
        src/modules/user/filesystem_module/filesystem_module.h
        src/modules/user/filesystem_module/filesystem_module.c
        src/modules/core/logger_module/logger_module.h
        src/modules/core/logger_module/logger_module.c
        src/lib/string.h
        src/lib/string.c
        src/lib/limits.h
        src/lib/math.h
        src/lib/math.c
        src/modules/user/random_module/random_module.h
        src/modules/user/random_module/random_module.c
        src/modules/core/graphics_module/graphics_module.h
        src/modules/core/graphics_module/graphics_module.c
        src/lib/colors.h
        src/lib/colors.c
        src/modules/core/console_module/debug_font.h
        src/modules/core/console_module/debug_font.c
        src/modules/core/interruption_handler_module/interruption_handler_module.h
        src/modules/core/interruption_handler_module/interruption_handler_module.c
        src/lib/cpu.h
        src/lib/cpu.c
        src/modules/core/interruption_handler_module/interruption_code.h
        src/modules/core/interruption_handler_module/interruption_code.c
        src/modules/core/panic_module/panic_module.h
        src/modules/core/panic_module/panic_module.c
        src/modules/user/pic_module/pic_module.h
        src/modules/user/pic_module/pic_module.c
        src/lib/memory.h
        src/lib/memory.c
        src/lib/monocypher/monocypher.h
        src/lib/monocypher/monocypher.c
        src/modules/core/console_module/console_tab.h
        src/modules/core/console_module/console_tab.c
        src/modules/user/console_tab_switcher_module/console_tab_switcher_module.h
        src/modules/user/console_tab_switcher_module/console_tab_switcher_module.c
        src/modules/user/power_module/power_module.h
        src/modules/user/power_module/power_module.c
        src/lib/string/printf/printf.h
        src/lib/string/printf/printf.c
        src/modules/user/timer_module/timer_module.h
        src/modules/user/timer_module/timer_module.c
        src/modules/user/random_module/jitter.h
        src/modules/user/random_module/jitter.c
        src/modules/user/memory_module/memory_module.h
        src/modules/user/memory_module/memory_module.c
        src/lib/algorithms.h
        src/lib/algorithms.c
        src/modules/user/memory_module/mpages_table.h
        src/modules/user/memory_module/mpages_table.c
        src/lib/bitmap.h
        src/lib/bitmap.c
        src/modules/user/hgraphics_module/hgraphics_module.h
        src/modules/user/hgraphics_module/hgraphics_module.c
        src/modules/user/gui_module/gui_module.h
        src/modules/user/gui_module/gui_module.c
        src/modules/core_module.h
        src/modules/core_module.c
        src/modules/user_module.h
        src/modules/user_module.c
)

target_compile_definitions(SimpleOS PRIVATE GNU_EFI_USE_MS_ABI)
target_include_directories(SimpleOS SYSTEM PRIVATE "${gnu_efi_SOURCE_DIR}/inc")
target_compile_options(SimpleOS PRIVATE
    -ffreestanding
    -fno-stack-protector
    -mno-stack-arg-probe
    -fno-stack-check
    -mno-red-zone
    -mgeneral-regs-only
    -Wall
    -Wextra
    $<$<CONFIG:Release>:-O2>
)
target_link_options(SimpleOS PRIVATE
    -nostdlib
    -Wl,--entry,efi_main
    $<$<C_COMPILER_ID:GNU>:-Wl,--subsystem,10>
    $<$<C_COMPILER_ID:Clang>:-Wl,--subsystem,efi_application>
    $<$<CONFIG:Release>:-O2>
)
add_definitions(-DPRINTF_DISABLE_SUPPORT_FLOAT -DPRINTF_DISABLE_SUPPORT_EXPONENTIAL -DPRINTF_DISABLE_SUPPORT_PUTCHAR)


set_target_properties(SimpleOS PROPERTIES
    PREFIX ""
    SUFFIX ".EFI"
    OUTPUT_NAME "BOOTX64"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
