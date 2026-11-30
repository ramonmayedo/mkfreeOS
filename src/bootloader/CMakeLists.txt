# bootloader — subproyecto. Produce bootloader/x86/image.o (disk boot image).
# Contiene bootloader.o + soloader.o + kernel.bin (via INCBIN de image.asm).

if(KERNEL_ARCH STREQUAL "x86")
    add_subdirectory(x86)
elseif(KERNEL_ARCH STREQUAL "x64")
    add_subdirectory(x64)
else()
    message(FATAL_ERROR "bootloader: KERNEL_ARCH no soportado: ${KERNEL_ARCH}")
endif()
