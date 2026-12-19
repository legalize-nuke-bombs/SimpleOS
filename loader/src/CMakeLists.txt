include(FetchContent)

FetchContent_Declare(
    gnu_efi
    GIT_REPOSITORY https://github.com/ncroxon/gnu-efi.git
    GIT_TAG 4.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(gnu_efi)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
add_executable(Loader ${SOURCES} ${SIMPLEOS_SHARED_SOURCES})
target_include_directories(Loader PRIVATE "." "${CMAKE_SOURCE_DIR}/shared/src")


target_compile_definitions(Loader PRIVATE
    GNU_EFI_USE_MS_ABI
)
target_include_directories(Loader SYSTEM PRIVATE "${gnu_efi_SOURCE_DIR}/inc")
target_compile_options(Loader PRIVATE
    -ffreestanding
    -fno-stack-protector
    -mno-stack-arg-probe
    -fno-stack-check
    -mno-red-zone
    -mgeneral-regs-only
    -Wall
    -Wextra
    -Wno-unused-parameter
    $<$<CONFIG:Release>:-O2>
)
target_link_options(Loader PRIVATE
    -nostdlib
    -Wl,--entry,efi_main
    $<$<C_COMPILER_ID:GNU>:-Wl,--subsystem,10>
    $<$<C_COMPILER_ID:Clang>:-Wl,--subsystem,efi_application>
    $<$<CONFIG:Release>:-O2>
)

set_target_properties(Loader PROPERTIES
    PREFIX ""
    SUFFIX ".EFI"
    OUTPUT_NAME "BOOTX64"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
