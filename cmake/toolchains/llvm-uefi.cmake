set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(SIMPLEOS_LLVM_HINTS)
if(LLVM_ROOT)
    list(APPEND SIMPLEOS_LLVM_HINTS "${LLVM_ROOT}/bin" "${LLVM_ROOT}")
endif()
if(DEFINED ENV{LLVM_ROOT})
    list(APPEND SIMPLEOS_LLVM_HINTS "$ENV{LLVM_ROOT}/bin" "$ENV{LLVM_ROOT}")
endif()
if(CMAKE_HOST_WIN32)
    list(APPEND SIMPLEOS_LLVM_HINTS "C:/Program Files/LLVM/bin")
elseif(CMAKE_HOST_APPLE)
    list(APPEND SIMPLEOS_LLVM_HINTS "/opt/homebrew/opt/llvm/bin" "/usr/local/opt/llvm/bin")
endif()

find_program(SIMPLEOS_CLANG
    NAMES clang
    HINTS ${SIMPLEOS_LLVM_HINTS}
)
if(NOT SIMPLEOS_CLANG)
    message(FATAL_ERROR "Clang was not found. Install LLVM, add clang to PATH, set LLVM_ROOT, or set SIMPLEOS_CLANG to its full path.")
endif()

get_filename_component(SIMPLEOS_CLANG_DIRECTORY "${SIMPLEOS_CLANG}" DIRECTORY)
find_program(SIMPLEOS_LLD
    NAMES ld.lld
    HINTS "${SIMPLEOS_CLANG_DIRECTORY}" ${SIMPLEOS_LLVM_HINTS}
)
if(NOT SIMPLEOS_LLD)
    message(FATAL_ERROR "LLD was not found. Install LLVM, add ld.lld to PATH, set LLVM_ROOT, or set SIMPLEOS_LLD to its full path.")
endif()

set(CMAKE_C_COMPILER "${SIMPLEOS_CLANG}")
set(CMAKE_C_COMPILER_TARGET x86_64-w64-windows-gnu)

set(CMAKE_C_STANDARD_LIBRARIES "")
set(CMAKE_EXE_LINKER_FLAGS_INIT "--ld-path=\"${SIMPLEOS_LLD}\"")
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
