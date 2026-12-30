file(GLOB_RECURSE BEARSSL_SOURCES CONFIGURE_DEPENDS "upstream/src/*.c")

add_library(bearssl STATIC EXCLUDE_FROM_ALL ${BEARSSL_SOURCES})

target_include_directories(bearssl
        PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/upstream/inc"
        PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/upstream/src"
)

target_link_libraries(bearssl PRIVATE simpleos_libc)
simpleos_set_freestanding_options(bearssl)

target_compile_definitions(bearssl PRIVATE
        BR_USE_URANDOM=0
        BR_USE_WIN32_RAND=0
        BR_USE_WIN32_TIME=0
        BR_USE_UNIX_TIME=0
        BR_RDRAND=0
)

target_compile_options(bearssl PRIVATE
        --target=x86_64-unknown-elf
        -fPIE
        -ffunction-sections
        -fdata-sections
)
