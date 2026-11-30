# bootloader x86 — cadena de 5 pasos (produce bootloader.o + soloader.o + loader.bin).
#
# 1. readDisk.c  -> readDisk.o      (g++ freestanding)
# 2. readDisk.o  -> loader.b         (ld ELF con linker.ld)
# 3. loader.b    -> loader.bin       (objcopy raw)
# 4. bootloader.asm -> bootloader.o  (nasm raw bin, ORG 0x1000)
# 5. soloader.asm  -> soloader.o     (nasm raw bin, INCBIN loader.bin)
#
# NOTA: el ensamblado del disco (image.asm -> disk.img) vive en imagebuilder/.
# Outputs generados en source tree — necesario porque soloader.asm hace
# INCBIN "x86/loader.bin" (path relativo desde src/bootloader/).

include(${CMAKE_SOURCE_DIR}/cmake/freestanding-flags.cmake)

set(BOOTLOADER_DIR    "${CMAKE_CURRENT_BINARY_DIR}")           # build/x86-debug/bootloader/x86/
set(BOOTLOADER_PARENT "${CMAKE_CURRENT_BINARY_DIR}/..")        # build/x86-debug/bootloader/
set(BOOTLOADER_SRC    "${CMAKE_CURRENT_SOURCE_DIR}")           # src/bootloader/x86/ (sources)

# Toolchain: C_COMPILER + LINKER + NASM + OBJCOPY vienen del toolchain file

# Crear el subdir x86/ dentro de build/bootloader/ (make dir para outputs)
file(MAKE_DIRECTORY ${BOOTLOADER_DIR})

# ---------- 1. readDisk.c -> readDisk.o ----------
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/readDisk.o
    COMMAND ${CMAKE_CXX_COMPILER} ${FREESTANDING_FLAGS}
            -c ${BOOTLOADER_SRC}/readDisk.c
            -o ${BOOTLOADER_DIR}/readDisk.o
    DEPENDS ${BOOTLOADER_SRC}/readDisk.c
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader: readDisk.c -> readDisk.o"
)

# ---------- 2. readDisk.o + linker.ld -> loader.b (ELF) ----------
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/loader.b
    COMMAND ${CMAKE_LINKER}
            -static -L ./ -T ${BOOTLOADER_SRC}/linker.ld -m elf_i386
            -o ${BOOTLOADER_DIR}/loader.b
            ${BOOTLOADER_DIR}/readDisk.o
    DEPENDS ${BOOTLOADER_DIR}/readDisk.o ${BOOTLOADER_SRC}/linker.ld
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader: link -> loader.b (ELF)"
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
    COMMENT "bootloader: objcopy -> loader.bin (raw)"
)

# ---------- 4. bootloader.asm -> bootloader.o (nasm raw bin, ORG 0x1000) ----------
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/bootloader.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${BOOTLOADER_SRC}/bootloader.asm
            -o ${BOOTLOADER_DIR}/bootloader.o
    DEPENDS ${BOOTLOADER_SRC}/bootloader.asm
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader: nasm bootloader.asm -> bootloader.o"
)

# ---------- 5. soloader.asm -> soloader.o (INCBIN "x86/loader.bin") ----------
# CWD = build/x86-debug/bootloader/ ==> INCBIN resuelve al espejo build/
add_custom_command(
    OUTPUT ${BOOTLOADER_DIR}/soloader.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${BOOTLOADER_SRC}/soloader.asm
            -o ${BOOTLOADER_DIR}/soloader.o
    DEPENDS ${BOOTLOADER_SRC}/soloader.asm ${BOOTLOADER_DIR}/loader.bin
    WORKING_DIRECTORY ${BOOTLOADER_PARENT}
    COMMENT "bootloader: nasm soloader.asm -> soloader.o (INCBIN loader.bin)"
)

# Target agregado — "compila bootloader entero (sin ensamblar el disco)"
# imagebuilder/x86/CMakeLists.txt hace INCBIN de bootloader.o + soloader.o.
add_custom_target(bootloader
    DEPENDS ${BOOTLOADER_DIR}/bootloader.o
            ${BOOTLOADER_DIR}/soloader.o
            ${BOOTLOADER_DIR}/loader.bin
    COMMENT "bootloader: bootloader.o + soloader.o + loader.bin listos"
)
