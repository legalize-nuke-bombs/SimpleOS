add_library(simpleos_shared INTERFACE)
target_include_directories(simpleos_shared INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

file(GLOB_RECURSE SIMPLEOS_SHARED_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c")
set(SIMPLEOS_DLMALLOC_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/dlmalloc.c")
set(SIMPLEOS_DLMALLOC_UPSTREAM "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/dlmalloc/malloc.c")
list(REMOVE_ITEM SIMPLEOS_SHARED_SOURCES "${SIMPLEOS_DLMALLOC_SOURCE}" "${SIMPLEOS_DLMALLOC_UPSTREAM}")

add_library(simpleos_dlmalloc_sources INTERFACE)
target_sources(simpleos_dlmalloc_sources INTERFACE "${SIMPLEOS_DLMALLOC_SOURCE}")
target_link_libraries(simpleos_dlmalloc_sources INTERFACE simpleos_shared)

add_library(simpleos_shared_sources INTERFACE)
target_sources(simpleos_shared_sources INTERFACE ${SIMPLEOS_SHARED_SOURCES})
target_link_libraries(simpleos_shared_sources INTERFACE simpleos_shared)

add_library(simpleos_shared_boot_sources INTERFACE)
target_sources(simpleos_shared_boot_sources INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/cpu.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/memory.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/string.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/string/printf/printf.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/shared/elf/elf.c"
)
target_link_libraries(simpleos_shared_boot_sources INTERFACE simpleos_shared)
