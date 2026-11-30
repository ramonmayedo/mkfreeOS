# imagebuilder — ensambla el disco raw bootable (disk.img).
#
# Toma los outputs del bootloader (bootloader.o, soloader.o) + kernel.bin
# y los concatena con paddings de sector via nasm+INCBIN.
# Separado conceptualmente de `bootloader/` (que solo contiene codigo).

if(KERNEL_ARCH STREQUAL "x86")
    add_subdirectory(x86)
elseif(KERNEL_ARCH STREQUAL "x64")
    add_subdirectory(x64)
else()
    message(FATAL_ERROR "imagebuilder: KERNEL_ARCH no soportado: ${KERNEL_ARCH}")
endif()
