# isokernel x86 — cadena identica al bootloader pero variante ISO.
#
# 1. readDisk.c  -> readDisk.o
# 2. readDisk.o  -> loader.b
# 3. loader.b    -> loader.bin
# 4. bootloader.asm (INCBIN loader.bin + ../Kernel/kernel.bin) -> bootloader.o
# 5. soloader.asm  (INCBIN loader.bin) -> soloader.o
# 6. image.asm    (INCBIN bootloader.o) -> image.o (FINAL, ISO Joliet)
#
# Outputs generados en build/x86-debug/isokernel/x86/ (mirror del source tree).
# nasm corre con CWD = build/x86-debug/isokernel/ para que los INCBIN
# relativos ("x86/loader.bin", "../Kernel/kernel.bin") resuelvan al espejo build/.

include(${CMAKE_SOURCE_DIR}/cmake/freestanding-flags.cmake)

set(ISO_DIR    "${CMAKE_CURRENT_BINARY_DIR}")           # build/x86-debug/isokernel/x86/
set(ISO_PARENT "${CMAKE_CURRENT_BINARY_DIR}/..")        # build/x86-debug/isokernel/
set(ISO_SRC    "${CMAKE_CURRENT_SOURCE_DIR}")           # src/isokernel/x86/

file(MAKE_DIRECTORY ${ISO_DIR})

# ---------- 1. readDisk.c -> readDisk.o ----------
add_custom_command(
    OUTPUT ${ISO_DIR}/readDisk.o
    COMMAND ${CMAKE_CXX_COMPILER} ${FREESTANDING_FLAGS}
            -c ${ISO_SRC}/readDisk.c
            -o ${ISO_DIR}/readDisk.o
    DEPENDS ${ISO_SRC}/readDisk.c
    WORKING_DIRECTORY ${ISO_PARENT}
    COMMENT "isokernel: readDisk.c -> readDisk.o"
)

# ---------- 2. readDisk.o + linker.ld -> loader.b (ELF) ----------
add_custom_command(
    OUTPUT ${ISO_DIR}/loader.b
    COMMAND ${CMAKE_LINKER}
            -static -L ./ -T ${ISO_SRC}/linker.ld -m elf_i386
            -o ${ISO_DIR}/loader.b
            ${ISO_DIR}/readDisk.o
    DEPENDS ${ISO_DIR}/readDisk.o ${ISO_SRC}/linker.ld
    WORKING_DIRECTORY ${ISO_PARENT}
    COMMENT "isokernel: link -> loader.b (ELF)"
)

# ---------- 3. loader.b -> loader.bin (raw) ----------
add_custom_command(
    OUTPUT ${ISO_DIR}/loader.bin
    COMMAND ${TOOLCHAIN_OBJCOPY}
            -R .note -R .comment -R .eh_frame -S -O binary
            ${ISO_DIR}/loader.b
            ${ISO_DIR}/loader.bin
    DEPENDS ${ISO_DIR}/loader.b
    WORKING_DIRECTORY ${ISO_PARENT}
    COMMENT "isokernel: objcopy -> loader.bin (raw)"
)

# ---------- 4. bootloader.asm -> bootloader.o (INCBIN loader.bin + kernel.bin) ----------
add_custom_command(
    OUTPUT ${ISO_DIR}/bootloader.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${ISO_SRC}/bootloader.asm
            -o ${ISO_DIR}/bootloader.o
    DEPENDS ${ISO_SRC}/bootloader.asm
            ${ISO_DIR}/loader.bin
            kernel                                            # kernel.bin en build/kernel/
    WORKING_DIRECTORY ${ISO_PARENT}
    COMMENT "isokernel: nasm bootloader.asm -> bootloader.o (INCBIN loader.bin + kernel.bin)"
)

# ---------- 5. soloader.asm -> soloader.o (INCBIN loader.bin) ----------
add_custom_command(
    OUTPUT ${ISO_DIR}/soloader.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${ISO_SRC}/soloader.asm
            -o ${ISO_DIR}/soloader.o
    DEPENDS ${ISO_SRC}/soloader.asm ${ISO_DIR}/loader.bin
    WORKING_DIRECTORY ${ISO_PARENT}
    COMMENT "isokernel: nasm soloader.asm -> soloader.o"
)

# ---------- 6. image.asm -> image.o (INCBIN bootloader.o) ----------
add_custom_command(
    OUTPUT ${ISO_DIR}/image.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${ISO_SRC}/image.asm
            -o ${ISO_DIR}/image.o
    DEPENDS ${ISO_SRC}/image.asm
            ${ISO_DIR}/bootloader.o
            ${ISO_DIR}/soloader.o
    WORKING_DIRECTORY ${ISO_PARENT}
    COMMENT "isokernel: nasm image.asm -> image.o (FINAL ISO)"
)

add_custom_target(isokernel_image
    DEPENDS ${ISO_DIR}/image.o
    COMMENT "isokernel/x86/image.o listo"
)
