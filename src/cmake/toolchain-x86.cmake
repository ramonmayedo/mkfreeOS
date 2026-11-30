# Cross-compiler toolchain para x86 32-bit freestanding.
# Se pasa via `cmake -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-x86.cmake ..` o
# automaticamente via CMakePresets.json.
#
# Para cambiar la ubicacion del toolchain edita toolchain-common.cmake
# (TOOLCHAIN_ROOT / NASM_ROOT). No tocar este archivo.
include(${CMAKE_CURRENT_LIST_DIR}/toolchain-common.cmake)

set(CMAKE_SYSTEM_NAME       Generic)   # freestanding: sin host OS detection
set(CMAKE_SYSTEM_PROCESSOR  i686)

# Cross-compiler moderno x86_64-elf-g++ + nasm en Windows.
set(CMAKE_C_COMPILER        "${TOOLCHAIN_ROOT}/bin/x86_64-elf-gcc.exe")
set(CMAKE_CXX_COMPILER      "${TOOLCHAIN_ROOT}/bin/x86_64-elf-g++.exe")
set(CMAKE_ASM_NASM_COMPILER "${NASM_ROOT}/nasm.exe")
set(CMAKE_LINKER            "${TOOLCHAIN_ROOT}/bin/x86_64-elf-ld.exe")

# NASM formato ELF32 (forzado): en Windows/x86_64 CMake defaultea a elf64.
# Debe fijarse antes de enable_language(ASM_NASM) — por eso va aqui.
set(CMAKE_ASM_NASM_OBJECT_FORMAT elf32)

# Linkeo directo con ld (paridad con makefile). g++ driver no reconoce
# `-m elf_i386` ni `--no-warn-rwx-segments` (son opciones de ld puras).
set(CMAKE_CXX_LINK_EXECUTABLE
    "<CMAKE_LINKER> <LINK_FLAGS> <OBJECTS> -o <TARGET> <LINK_LIBRARIES>"
    CACHE INTERNAL "Kernel link command (ld directo)"
)

# Skip compiler ID/ABI checks — kernel freestanding no puede linkear test progs
# (no hay crt0, no hay _start, no hay libc).
set(CMAKE_C_COMPILER_WORKS   1)
set(CMAKE_CXX_COMPILER_WORKS 1)

# try_compile usa STATIC_LIBRARY (evita intentar linkear con crt).
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
