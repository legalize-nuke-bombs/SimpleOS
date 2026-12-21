include(FetchContent)

FetchContent_Declare(
    gnu_efi
    GIT_REPOSITORY https://github.com/ncroxon/gnu-efi.git
    GIT_TAG 4.0.4
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(gnu_efi)

add_library(simpleos_loader_api INTERFACE)
target_include_directories(simpleos_loader_api INTERFACE "${CMAKE_SOURCE_DIR}/loader/include")
target_link_libraries(simpleos_loader_api INTERFACE simpleos_shared)

file(GLOB_RECURSE LOADER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.c")
add_executable(loader ${LOADER_SOURCES} ${SIMPLEOS_SHARED_SOURCES})
target_include_directories(loader PRIVATE ".")
target_link_libraries(loader PRIVATE simpleos_loader_api)
simpleos_set_freestanding_options(loader)
target_compile_options(loader PRIVATE -mgeneral-regs-only)

target_compile_definitions(loader PRIVATE
    GNU_EFI_USE_MS_ABI
)
target_include_directories(loader SYSTEM PRIVATE "${gnu_efi_SOURCE_DIR}/inc")
target_link_options(loader PRIVATE
    -Wl,--entry,efi_main
    $<$<C_COMPILER_ID:GNU>:-Wl,--subsystem,10>
    $<$<C_COMPILER_ID:Clang>:-Wl,--subsystem,efi_application>
    $<$<CONFIG:Release>:-O2>
)

set_target_properties(loader PROPERTIES
    PREFIX ""
    SUFFIX ".EFI"
    OUTPUT_NAME "BOOTX64"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)
