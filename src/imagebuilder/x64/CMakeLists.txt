# imagebuilder x64 — ensambla disk.img usando image.asm compartido con x86.
# Pasa -DARCH_X64 a NASM para que image.asm seleccione los INCBIN de ../bootloader/x64/.
# El kernel.bin, los padding y el tamaño total son identicos al x86.

set(IMG_DIR    "${CMAKE_CURRENT_BINARY_DIR}")           # build/x64-debug/imagebuilder/x64/
set(IMG_PARENT "${CMAKE_CURRENT_BINARY_DIR}/..")        # build/x64-debug/imagebuilder/
set(IMG_SRC    "${CMAKE_CURRENT_SOURCE_DIR}/../x86")    # src/imagebuilder/x86/ (image.asm compartido)

file(MAKE_DIRECTORY ${IMG_DIR})

# nasm CWD = build/x64-debug/imagebuilder/
# INCBIN "../bootloader/x64/bootloader.o" -> build/x64-debug/bootloader/x64/bootloader.o
# INCBIN "../bootloader/x64/soloader.o"   -> build/x64-debug/bootloader/x64/soloader.o
# INCBIN "../kernel/kernel.bin"           -> build/x64-debug/kernel/kernel.bin
add_custom_command(
    OUTPUT ${IMG_DIR}/disk.img
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            -DARCH_X64
            ${IMG_SRC}/image.asm
            -o ${IMG_DIR}/disk.img
    DEPENDS ${IMG_SRC}/image.asm
            bootloader
            kernel
            ${CMAKE_BINARY_DIR}/bootloader/x64/bootloader.o
            ${CMAKE_BINARY_DIR}/bootloader/x64/soloader.o
            ${CMAKE_BINARY_DIR}/bootloader/x64/loader.bin
            ${CMAKE_BINARY_DIR}/kernel/kernel.bin
    WORKING_DIRECTORY ${IMG_PARENT}
    COMMENT "imagebuilder x64: nasm image.asm -DARCH_X64 -> disk.img"
)

add_custom_target(imagebuilder_disk ALL
    DEPENDS ${IMG_DIR}/disk.img
    COMMENT "imagebuilder/x64/disk.img listo (disco raw para QEMU)"
)
