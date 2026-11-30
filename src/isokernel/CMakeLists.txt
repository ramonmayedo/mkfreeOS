# isokernel — subproyecto. Produce isokernel/x86/image.o (ISO El Torito).
# bootloader.asm hace INCBIN de loader.bin + kernel.bin (variante ISO).

if(KERNEL_ARCH STREQUAL "x86" OR KERNEL_ARCH STREQUAL "x64")
    add_subdirectory(x86)
else()
    message(FATAL_ERROR "isokernel: KERNEL_ARCH no soportado: ${KERNEL_ARCH}")
endif()
