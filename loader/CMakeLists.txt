include(FetchContent)

FetchContent_Declare(
    gnu_efi
    URL https://github.com/ncroxon/gnu-efi/archive/37cd8f069bde6715eebdc5e38a8f15ee6de5edcf.tar.gz
    URL_HASH SHA256=271e33fd15b49f388c221c8796f60ef75b6761268f8b2f7b6e4254c8f29c25f2
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE
    SOURCE_SUBDIR inc
)
FetchContent_MakeAvailable(gnu_efi)
if(NOT EXISTS "${gnu_efi_SOURCE_DIR}/inc/efi.h")
    message(FATAL_ERROR "gnu-efi archive does not contain inc/efi.h")
endif()

add_library(simpleos_loader_api INTERFACE)
target_include_directories(simpleos_loader_api INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(simpleos_loader_api INTERFACE simpleos_shared)

file(GLOB_RECURSE LOADER_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
add_executable(loader ${LOADER_SOURCES})
target_include_directories(loader PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(loader PRIVATE simpleos_loader_api simpleos_shared_boot_sources)
simpleos_set_freestanding_options(loader)
target_compile_options(loader PRIVATE -mgeneral-regs-only)

target_compile_definitions(loader PRIVATE
    GNU_EFI_USE_MS_ABI
)
target_include_directories(loader SYSTEM PRIVATE "${gnu_efi_SOURCE_DIR}/inc")
target_link_options(loader PRIVATE
    -Wl,--entry,efi_main
    -Wl,--subsystem,efi_application
    -Wl,--no-insert-timestamp
)

set_target_properties(loader PROPERTIES
    PREFIX ""
    SUFFIX ".EFI"
    OUTPUT_NAME "BOOTX64"
    INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE
)

add_dependencies(deploy loader)
install(TARGETS loader RUNTIME DESTINATION ".")
