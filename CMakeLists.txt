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
        src/core/engine_context.h
        src/core/version.h
        src/modules/module.h
        src/modules/module.c
        src/modules/module_manager.h
        src/modules/module_manager.c
        src/lib/types.h
        src/modules/custom/efi_printer_module.h
        src/modules/custom/efi_printer_module.c
        src/modules/custom/keyboard_module.h
        src/modules/custom/keyboard_module.c
        src/modules/custom/console_module/console_module.h
        src/modules/custom/console_module/console_module.c
        src/lib/saction.h
        src/lib/saction.c
        src/modules/custom/memory_module.h
        src/modules/custom/memory_module.c
        src/lib/memory.h
        src/lib/memory.c
        src/lib/glist.h
        src/lib/glist.c
        src/modules/custom/filesystem_module.h
        src/modules/custom/filesystem_module.c
        src/modules/custom/logger_module.h
        src/modules/custom/logger_module.c
        src/modules/module_status.h
        src/modules/custom/vm_module/vm_module.h
        src/modules/custom/vm_module/vm_module.c
        src/modules/custom/vm_module/process/vm_process.h
        src/modules/custom/vm_module/process/vm_process.c
        src/lib/string.h
        src/lib/string.c
        src/lib/sstack.h
        src/modules/custom/vm_module/process/vm_process_state.h
        src/modules/custom/console_module/console_state.h
        src/modules/custom/vm_module/compiler/vm_compile_error.h
        src/modules/custom/vm_module/vm_error.h
        src/modules/custom/vm_module/commands/vm_command.h
        src/modules/custom/vm_module/process/vm_stack.h
        src/modules/custom/vm_module/commands/vm_dvar.h
        src/modules/custom/vm_module/commands/vm_commands.h
        src/modules/custom/vm_module/commands/vm_commands.c
        src/modules/custom/vm_module/commands/custom/core/vmcmd_push.h
        src/modules/custom/vm_module/commands/custom/core/vmcmd_push.c
        src/modules/custom/vm_module/commands/vm_imm_type.h
        src/modules/custom/vm_module/commands/vm_call.h
        src/lib/tlist.h
        src/lib/limits.h
        src/lib/lexer.h
        src/lib/lexer.c
        src/modules/custom/vm_module/commands/custom/math/vmcmd_math.h
        src/modules/custom/vm_module/commands/custom/math/vmcmd_math.c
        src/modules/custom/vm_module/compiler/vm_calls.h
        src/modules/custom/vm_module/compiler/vm_compiler.h
        src/modules/custom/vm_module/compiler/vm_compiler.c
        src/modules/custom/vm_module/commands/custom/sys/vmcmd_sysinfo.h
        src/modules/custom/vm_module/commands/custom/sys/vmcmd_sysinfo.c
        src/modules/custom/vm_module/commands/custom/branching/vmcmd_j.h
        src/modules/custom/vm_module/commands/custom/branching/vmcmd_j.c
        src/modules/custom/vm_module/process/vm_memory.h
        src/modules/custom/vm_module/commands/custom/memory/vmcmd_load.h
        src/modules/custom/vm_module/commands/custom/memory/vmcmd_load.c
        src/modules/custom/vm_module/commands/custom/memory/vmcmd_store.h
        src/modules/custom/vm_module/commands/custom/memory/vmcmd_store.c
        src/modules/custom/vm_module/commands/custom/core/vmcmd_pop.h
        src/modules/custom/vm_module/commands/custom/core/vmcmd_pop.c
        src/lib/math.h
        src/lib/math.c
        src/modules/custom/vm_module/commands/vm_runtime_error.h
        src/modules/custom/random_module.h
        src/modules/custom/random_module.c
        src/modules/custom/vm_module/commands/custom/rand/vmcmd_rand.h
        src/modules/custom/vm_module/commands/custom/rand/vmcmd_rand.c
        src/modules/custom/crash_handler/crash_handler_module.h
        src/modules/custom/crash_handler/crash_handler_module.c
        src/lib/efi/efi_cpu_arch_protocol.h
        src/modules/custom/graphics_module/graphics_module.h
        src/modules/custom/graphics_module/graphics_module.c
        src/lib/colors.h
        src/lib/colors.c
        src/lib/time.h
        src/lib/time.c
        src/modules/custom/graphics_module/debug_font.h
        src/modules/custom/graphics_module/debug_font.c
        src/modules/custom/vm_module/commands/custom/sys/vmcmd_sysspecial.h
        src/modules/custom/vm_module/commands/custom/sys/vmcmd_sysspecial.c
        src/modules/custom/vm_module/commands/custom/sys/vmcmd_sysprint.h
        src/modules/custom/vm_module/commands/custom/sys/vmcmd_sysprint.c
)

target_compile_definitions(SimpleOS PRIVATE GNU_EFI_USE_MS_ABI)
target_include_directories(SimpleOS SYSTEM PRIVATE "${gnu_efi_SOURCE_DIR}/inc")
target_compile_options(SimpleOS PRIVATE
    -ffreestanding
    -fno-stack-protector
    -mno-stack-arg-probe
    -fno-stack-check
    -mno-red-zone
    -Wall
    -Wextra
    $<$<CONFIG:Release>:-O2>
)
target_link_options(SimpleOS PRIVATE
    -nostdlib
    -Wl,--entry,efi_main
    -Wl,--subsystem,10
    $<$<CONFIG:Release>:-O2>
)

set_target_properties(SimpleOS PROPERTIES
    PREFIX ""
    SUFFIX ".EFI"
    OUTPUT_NAME "BOOTX64"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
