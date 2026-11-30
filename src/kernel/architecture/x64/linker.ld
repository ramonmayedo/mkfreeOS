OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(kernel_entry)
SECTIONS
{
  . = 0x100000;
  .text : {
    *entry.o(.text)
    *entry.asm.obj(.text)
    *(.text*)
  }
  .rodata ALIGN(0x1000) : { *(.rodata*) }

  .init_array ALIGN(8) : {
    PROVIDE(__init_array_start = .);
    KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) SORT_BY_INIT_PRIORITY(.ctors.*)))
    KEEP(*(.init_array .ctors))
    PROVIDE(__init_array_end = .);
  }
  .fini_array ALIGN(8) : {
    PROVIDE(__fini_array_start = .);
    KEEP(*(.fini_array .dtors))
    PROVIDE(__fini_array_end = .);
  }

  . = 0x200000;
  .data : { *(.data*) }
  .bss  : { *(.bss*) *(COMMON) }
  /DISCARD/ : { *(.eh_frame) *(.comment) *(.note*) }
}
