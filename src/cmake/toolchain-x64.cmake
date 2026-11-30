# Cross-compiler toolchain para x64 (long mode, 64-bit freestanding).
# Mismo compilador que x86 (x86_64-elf-g++) pero sin -m32:
# GCC emite código 64-bit por defecto para este target.
include(${CMAKE_CURRENT_LIST_DIR}/toolchain-common.cmake)

set(CMAKE_SYSTEM_NAME       Generic)
set(CMAKE_SYSTEM_PROCESSOR  x86_64)

set(CMAKE_C_COMPILER        "${TOOLCHAIN_ROOT}/bin/x86_64-elf-gcc.exe")
set(CMAKE_CXX_COMPILER      "${TOOLCHAIN_ROOT}/bin/x86_64-elf-g++.exe")
set(CMAKE_ASM_NASM_COMPILER "${NASM_ROOT}/nasm.exe")
set(CMAKE_LINKER            "${TOOLCHAIN_ROOT}/bin/x86_64-elf-ld.exe")

# NASM formato ELF64 para objetos del kernel x64.
set(CMAKE_ASM_NASM_OBJECT_FORMAT elf64)

# Linkeo directo con ld (paridad con x86).
set(CMAKE_CXX_LINK_EXECUTABLE
    "<CMAKE_LINKER> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>"
    CACHE INTERNAL "Kernel link command (ld directo)"
)

set(CMAKE_C_COMPILER_WORKS   1)
set(CMAKE_CXX_COMPILER_WORKS 1)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
