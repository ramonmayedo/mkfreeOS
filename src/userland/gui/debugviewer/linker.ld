OUTPUT_FORMAT(elf32-i386)
OUTPUT_ARCH(i386)
ENTRY(_start)

SECTIONS{
    . = 0x40000000;

    .text : {
        *(.text*)
        *(.rodata*)
    }

    .data ALIGN (0x1000) : {
        start_ctors = .;
        *(.ctor*)
        end_ctors = .;
        start_dtors = .;
        *(.dtor*)
        end_dtors = .;
        *(.data*)
    }

    .bss : {
        sbss = .;
        *(COMMON)
        *(.bss*)
        ebss = .;
    }

    /DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) }
}
