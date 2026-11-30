# Impl x86 — sources arch-specific + ASM stubs + linker.ld.

# Linker script (-T architecture/x86/linker.ld) — pinning symbols en 0x100000
target_link_options(kernel PRIVATE
    -T${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
)

# bootCPUs.o: assembled como RAW BIN (formato nasm default, NO -f elf).
# Usa `ORG` directive que solo es valida en formato bin. star.asm hace
# INCBIN "../kernel/architecture/x86/bootCPUs.o" en tiempo de ensamblado.
# Path INCBIN es relativo al pwd del ensamblador — se genera en source tree
# para preservar la ruta esperada por star.asm.
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/bootCPUs.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${CMAKE_CURRENT_SOURCE_DIR}/bootCPUs.asm
            -o ${CMAKE_CURRENT_BINARY_DIR}/bootCPUs.o
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/bootCPUs.asm
    COMMENT "Assembling bootCPUs.asm (SMP AP trampoline, raw bin INCBIN'd by star.asm)"
)
add_custom_target(bootCPUs_binary
    DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/bootCPUs.o
)
add_dependencies(kernel bootCPUs_binary)

# star.asm depende de bootCPUs.o (INCBIN)
set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/star.asm
    PROPERTIES OBJECT_DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/bootCPUs.o
)

# Sources del arch x86. entry.asm PRIMERO — trampolin en 0x100000
# (paridad con order de architecture/x86/makefile).
target_sources(kernel PRIVATE
    entry.asm
    X86Components.cc
    ModeProtected.cc
    star.asm
    IntFunction.cc
    VirtualMemoryX86.cc
    X86ThreadContext.cc
    X86CpuInfo.cc
    Smp.cc
    Lapic.cc
    IntHandler.cc
    X86Cpu.cc
    X86Debug.cc
    X86CpuDevice.cc
)
