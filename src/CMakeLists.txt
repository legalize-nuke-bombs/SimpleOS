include(FetchContent)

FetchContent_Declare(
    gnu_efi
    GIT_REPOSITORY https://github.com/ncroxon/gnu-efi.git
    GIT_TAG 4.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(gnu_efi)

add_executable(SimpleOS
        main.h
        main.c
        core/engine.h
        core/engine.c
        core/engine_boot_context.h
        core/version.h
        modules/module.h
        modules/module.c
        modules/module_manager.h
        modules/module_manager.c
        lib/types.h
        modules/core/console_module/console_module.h
        modules/core/console_module/console_module.c
        modules/user/keyboard_module/keyboard_module.h
        modules/user/keyboard_module/keyboard_module.c
        lib/saction.h
        lib/saction.c
        modules/user/filesystem_module/filesystem_module.h
        modules/user/filesystem_module/filesystem_module.c
        modules/core/logger_module/logger_module.h
        modules/core/logger_module/logger_module.c
        lib/string.h
        lib/string.c
        lib/limits.h
        lib/math.h
        lib/math.c
        modules/user/random_module/random_module.h
        modules/user/random_module/random_module.c
        modules/core/graphics_module/graphics_module.h
        modules/core/graphics_module/graphics_module.c
        lib/colors.h
        lib/colors.c
        modules/core/console_module/debug_font.h
        modules/core/console_module/debug_font.c
        modules/core/interruption_handler_module/interruption_handler_module.h
        modules/core/interruption_handler_module/interruption_handler_module.c
        lib/cpu.h
        lib/cpu.c
        modules/core/interruption_handler_module/interruption_code.h
        modules/core/interruption_handler_module/interruption_code.c
        modules/core/panic_module/panic_module.h
        modules/core/panic_module/panic_module.c
        modules/user/pic_module/pic_module.h
        modules/user/pic_module/pic_module.c
        lib/memory.h
        lib/memory.c
        lib/monocypher/monocypher.h
        lib/monocypher/monocypher.c
        modules/core/console_module/console_tab.h
        modules/core/console_module/console_tab.c
        modules/user/console_tab_switcher_module/console_tab_switcher_module.h
        modules/user/console_tab_switcher_module/console_tab_switcher_module.c
        modules/user/power_module/power_module.h
        modules/user/power_module/power_module.c
        lib/string/printf/printf.h
        lib/string/printf/printf.c
        modules/user/timer_module/timer_module.h
        modules/user/timer_module/timer_module.c
        modules/user/random_module/jitter.h
        modules/user/random_module/jitter.c
        modules/user/memory_module/memory_module.h
        modules/user/memory_module/memory_module.c
        lib/algorithms.h
        lib/algorithms.c
        modules/user/memory_module/mpages_table.h
        modules/user/memory_module/mpages_table.c
        lib/bitmap.h
        lib/bitmap.c
        modules/user/hgraphics_module/hgraphics_module.h
        modules/user/hgraphics_module/hgraphics_module.c
        modules/user/gui_module/gui_module.h
        modules/user/gui_module/gui_module.c
        modules/core_module.h
        modules/core_module.c
        modules/user_module.h
        modules/user_module.c
        modules/user/usermode_helper_module/usermode_helper_module.h
        modules/user/usermode_helper_module/usermode_helper_module.c
        modules/user/usermode_helper_module/user_init_loader.h
        modules/user/usermode_helper_module/user_init_loader.c
)

target_compile_definitions(SimpleOS PRIVATE
    GNU_EFI_USE_MS_ABI
    PRINTF_DISABLE_SUPPORT_FLOAT
    PRINTF_DISABLE_SUPPORT_EXPONENTIAL
    PRINTF_DISABLE_SUPPORT_PUTCHAR
)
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

set_target_properties(SimpleOS PROPERTIES
    PREFIX ""
    SUFFIX ".EFI"
    OUTPUT_NAME "BOOTX64"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
