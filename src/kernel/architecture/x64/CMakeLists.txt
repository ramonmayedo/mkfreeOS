# Impl x64 — sources arch-specific + ASM stubs + linker.ld.

# Linker script ELF64 — kernel en 0x100000, datos en 0x200000
target_link_options(kernel PRIVATE
    -T${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
)

# bootCPUs.o: ensamblado como RAW BIN (ORG 0x1000, sin -f elf).
# star.asm hace INCBIN "../kernel/architecture/x64/bootCPUs.o".
# Path INCBIN relativo al pwd del ensamblador (binary dir) → se genera ahi.
add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/bootCPUs.o
    COMMAND ${CMAKE_ASM_NASM_COMPILER}
            ${CMAKE_CURRENT_SOURCE_DIR}/bootCPUs.asm
            -o ${CMAKE_CURRENT_BINARY_DIR}/bootCPUs.o
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/bootCPUs.asm
    COMMENT "Assembling x64 bootCPUs.asm (AP trampoline 16→32→64, raw bin)"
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

# Sources del arch x64. entry.asm primero (trampolin en 0x100000).
target_sources(kernel PRIVATE
    entry.asm
    X64Components.cc
    ModeProtected.cc
    star.asm
    IntFunction.cc
    VirtualMemoryX64.cc
    X64ThreadContext.cc
    X64CpuInfo.cc
    X64CpuDevice.cc
    Smp.cc
    Lapic.cc
    IntHandler.cc
    X64Cpu.cc
    X64Debug.cc
)
