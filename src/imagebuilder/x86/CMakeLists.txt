# imagebuilder x86 — nasm image.asm -> disk.img (raw disk bootable).
#
# image.asm hace INCBIN de:
#   - ../bootloader/x86/bootloader.o   (target `bootloader`)
#   - ../bootloader/x86/soloader.o     (target `bootloader`)
#   - ../kernel/kernel.bin             (target `kernel`)
#
# nasm corre con WORKING_DIRECTORY = src/imagebuilder/ para que los paths
# relativos (../bootloader/, ../kernel/) resuelvan al source tree.
# El output disk.img se genera en el source tree (imagebuilder/x86/disk.img)
# — donde bochsrc.bxrc y run-qemu.bat lo referenciaran.

set(IMG_DIR    "${CMAKE_CURRENT_BINARY_DIR}")           # build/x86-debug/imagebuilder/x86/
set(IMG_PARENT "${CMAKE_CURRENT_BINARY_DIR}/..")        # build/x86-debug/imagebuilder/
set(IMG_SRC    "${CMAKE_CURRENT_SOURCE_DIR}")           # src/imagebuilder/x86/

file(MAKE_DIRECTORY ${IMG_DIR})

# nasm CWD = build/x86-debug/imagebuilder/
# INCBIN "../bootloader/x86/bootloader.o" -> build/x86-debug/bootloader/x86/bootloader.o
# INCBIN "../bootloader/x86/soloader.o"   -> build/x86-debug/bootloader/x86/soloader.o
# INCBIN "../kernel/kernel.bin"           -> build/x86-debug/kernel/kernel.bin
#Fix Ninja: `add_custom_target` como DEPENDS es order-only y no re-triggerea
#cuando cambian los archivos internos. Referenciar los .o/.bin directamente
#para que ninja rastree su timestamp y regenere disk.img si alguno cambia.
add_custom_command(
    OUTPUT ${IMG_DIR}/disk.img
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${IMG_SRC}/image.asm
            -o ${IMG_DIR}/disk.img
    DEPENDS ${IMG_SRC}/image.asm
            bootloader
            kernel_bin
            ${CMAKE_BINARY_DIR}/bootloader/x86/bootloader.o
            ${CMAKE_BINARY_DIR}/bootloader/x86/soloader.o
            ${CMAKE_BINARY_DIR}/bootloader/x86/loader.bin
            ${CMAKE_BINARY_DIR}/kernel/kernel.bin
    WORKING_DIRECTORY ${IMG_PARENT}
    COMMENT "imagebuilder: nasm image.asm -> disk.img (raw disk bootable, 1.5MB)"
)

add_custom_target(imagebuilder_disk ALL
    DEPENDS ${IMG_DIR}/disk.img
    COMMENT "imagebuilder/x86/disk.img listo (disco raw para Bochs/QEMU)"
)
