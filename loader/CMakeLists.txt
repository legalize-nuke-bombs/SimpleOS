include(FetchContent)

set(GNU_EFI_SOURCE_DIR "${CMAKE_BINARY_DIR}/_deps/gnu_efi-src")
if(NOT EXISTS "${GNU_EFI_SOURCE_DIR}/inc/efi.h")
    FetchContent_Declare(
        gnu_efi
        GIT_REPOSITORY https://github.com/ncroxon/gnu-efi.git
        GIT_TAG 4.0.4
        SOURCE_DIR "${GNU_EFI_SOURCE_DIR}"
    )
    FetchContent_MakeAvailable(gnu_efi)
endif()

add_library(simpleos_loader_api INTERFACE)
target_include_directories(simpleos_loader_api INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(simpleos_loader_api INTERFACE simpleos_shared)

file(GLOB_RECURSE LOADER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
add_executable(loader ${LOADER_SOURCES})
target_include_directories(loader PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(loader PRIVATE simpleos_loader_api simpleos_shared_sources)
simpleos_set_freestanding_options(loader)
target_compile_options(loader PRIVATE -mgeneral-regs-only)

target_compile_definitions(loader PRIVATE
    GNU_EFI_USE_MS_ABI
)
target_include_directories(loader SYSTEM PRIVATE "${GNU_EFI_SOURCE_DIR}/inc")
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
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)

add_dependencies(deploy loader)
install(TARGETS loader RUNTIME DESTINATION ".")
