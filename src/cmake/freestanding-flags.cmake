# Flags de compilacion freestanding compartidos por bootloader e isokernel (readDisk.c).
# Incluido por bootloader/x86/CMakeLists.txt e isokernel/x86/CMakeLists.txt.
set(FREESTANDING_FLAGS
    -m32 -march=i686 -ffreestanding -fno-builtin -nostdlib
    -fno-rtti -fno-exceptions -fno-stack-protector -fno-pic
    -mno-sse -mno-sse2 -mno-mmx -mno-3dnow -mno-avx -mno-red-zone
    -fno-tree-vectorize -fno-strict-aliasing
    -mpreferred-stack-boundary=2 -fpermissive
)
