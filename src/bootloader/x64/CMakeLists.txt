# bootloader x64 — misma cadena de 5 pasos que x86.
# Los archivos comunes (bootloader.asm, readDisk.c, linker.ld) se referencian
# desde ../x86/ para no duplicarlos. Solo soloader.asm es arch-especifico
# (INCBIN "x64/loader.bin" en vez de "x86/loader.bin").

include(${CMAKE_SOURCE_DIR}/cmake/freestanding-flags.cmake)
# FREESTANDING_FLAGS tiene -m32 -march=i686: correcto porque readDisk.c
# corre en 32-bit protected mode, antes de que entry.asm entre a long mode.

set(BOOTLOADER_DIR    "${CMAKE_CURRENT_BINARY_DIR}")           # build/x64-debug/bootloader/x64/
set(BOOTLOADER_PARENT "${CMAKE_CURRENT_BINARY_DIR}/..")        # build/x64-debug/bootloader/
set(BOOTLOADER_SRC    "${CMAKE_CURRENT_SOURCE_DIR}")           # src/bootloader/x64/ (solo soloader.asm)
set(BOOTLOADER_COMMON "${CMAKE_CURRENT_SOURCE_DIR}/../x86")    # src/bootloader/x86/ (archivos comunes)

file(MAKE_DIRECTORY ${BOOTLOADER_DIR})

# ---------- 1. readDisk.c -> readDisk.o ----------
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/readDisk.o
    COMMAND ${CMAKE_CXX_COMPILER} ${FREESTANDING_FLAGS}
            -c ${BOOTLOADER_COMMON}/readDisk.c
            -o ${BOOTLOADER_DIR}/readDisk.o
    DEPENDS ${BOOTLOADER_COMMON}/readDisk.c
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader x64: readDisk.c -> readDisk.o"
)

# ---------- 2. readDisk.o + linker.ld -> loader.b (ELF) ----------
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/loader.b
    COMMAND ${CMAKE_LINKER}
            -static -L ./ -T ${BOOTLOADER_COMMON}/linker.ld -m elf_i386
            -o ${BOOTLOADER_DIR}/loader.b
            ${BOOTLOADER_DIR}/readDisk.o
    DEPENDS ${BOOTLOADER_DIR}/readDisk.o ${BOOTLOADER_COMMON}/linker.ld
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader x64: link -> loader.b (ELF)"
)

# ---------- 3. loader.b -> loader.bin (raw) ----------
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/loader.bin
    COMMAND ${TOOLCHAIN_OBJCOPY}
            -R .note -R .comment -R .eh_frame -S -O binary
            ${BOOTLOADER_DIR}/loader.b
            ${BOOTLOADER_DIR}/loader.bin
    DEPENDS ${BOOTLOADER_DIR}/loader.b
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader x64: objcopy -> loader.bin (raw)"
)

# ---------- 4. bootloader.asm -> bootloader.o (nasm raw bin) ----------
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/bootloader.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${BOOTLOADER_COMMON}/bootloader.asm
            -o ${BOOTLOADER_DIR}/bootloader.o
    DEPENDS ${BOOTLOADER_COMMON}/bootloader.asm
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader x64: nasm bootloader.asm -> bootloader.o"
)

# ---------- 5. soloader.asm -> soloader.o (INCBIN "x64/loader.bin") ----------
# CWD = build/x64-debug/bootloader/ => INCBIN "x64/loader.bin" resuelve a
# build/x64-debug/bootloader/x64/loader.bin
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/soloader.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${BOOTLOADER_SRC}/soloader.asm
            -o ${BOOTLOADER_DIR}/soloader.o
    DEPENDS ${BOOTLOADER_SRC}/soloader.asm ${BOOTLOADER_DIR}/loader.bin
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader x64: nasm soloader.asm -> soloader.o (INCBIN x64/loader.bin)"
)

add_custom_target(bootloader
    DEPENDS ${BOOTLOADER_DIR}/bootloader.o
            ${BOOTLOADER_DIR}/soloader.o
            ${BOOTLOADER_DIR}/loader.bin
    COMMENT "bootloader x64: bootloader.o + soloader.o + loader.bin listos"
)
