# INTERFACE library con flags compartidos del kernel. Los modulos hacen
# target_link_libraries(kernel PRIVATE kernel_flags) — auto propaga flags,
# link options e include dirs. Patron estandar CMake modern.

add_library(kernel_flags INTERFACE)

# Flags comunes a todas las archs Intel (x86 + x64).
set(_KERNEL_CXX_COMMON
    $<$<COMPILE_LANGUAGE:CXX>:-ffreestanding>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-builtin>
    $<$<COMPILE_LANGUAGE:CXX>:-nostdlib>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-stack-protector>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-pic>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-sized-deallocation>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-sse>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-sse2>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-mmx>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-3dnow>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-avx>
    $<$<COMPILE_LANGUAGE:CXX>:-mno-red-zone>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-tree-vectorize>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-strict-aliasing>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-isolate-erroneous-paths-dereference>
    $<$<COMPILE_LANGUAGE:CXX>:-fno-isolate-erroneous-paths-attribute>
    $<$<COMPILE_LANGUAGE:CXX>:-std=c++17>
    $<$<COMPILE_LANGUAGE:CXX>:-fpermissive>
)

# Flags y link options específicos de cada arch.
# C++ flags SOLO para CXX (NASM no entiende -m32, -march, etc).
# $<COMPILE_LANGUAGE:CXX> = generator expression que restringe al lenguaje.
if(KERNEL_ARCH STREQUAL "x64")
    target_compile_options(kernel_flags INTERFACE
        ${_KERNEL_CXX_COMMON}
        $<$<COMPILE_LANGUAGE:CXX>:-m64>
    )
    target_link_options(kernel_flags INTERFACE
        -static -nostdlib -m elf_x86_64 --no-warn-rwx-segments
        --build-id=none
    )
else()  # x86 (32-bit, por defecto)
    target_compile_options(kernel_flags INTERFACE
        ${_KERNEL_CXX_COMMON}
        $<$<COMPILE_LANGUAGE:CXX>:-m32>
        $<$<COMPILE_LANGUAGE:CXX>:-march=i686>
        $<$<COMPILE_LANGUAGE:CXX>:-mpreferred-stack-boundary=2>
    )
    # Link options (extraidos de LDFLAG). Se pasan directo a `ld` (no g++ driver)
    # gracias a CMAKE_CXX_LINK_EXECUTABLE override en el toolchain file.
    # El script -T linker.ld viene del arch subdir.
    target_link_options(kernel_flags INTERFACE
        -static -nostdlib -m elf_i386 --no-warn-rwx-segments
        --build-id=none
    )
endif()

# Include base — todos los headers usan paths relativos desde src/kernel/
target_include_directories(kernel_flags INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# NASM necesita trailing slash en -I (CMake no lo pone). star.asm hace
# INCBIN "../kernel/architecture/x86/bootCPUs.o", que resuelve como:
#   search_path/../kernel/architecture/x86/bootCPUs.o
# Apuntando -I a ${CMAKE_CURRENT_BINARY_DIR}/ (build/x86-debug/kernel/),
# ../kernel/architecture/x86/bootCPUs.o = build/x86-debug/kernel/architecture/x86/bootCPUs.o
# donde el custom_command genera bootCPUs.o.
target_compile_options(kernel_flags INTERFACE
    $<$<COMPILE_LANGUAGE:ASM_NASM>:-I${CMAKE_CURRENT_BINARY_DIR}/>
)

# NOTA: CMAKE_ASM_NASM_OBJECT_FORMAT se fija en el toolchain-x86.cmake
# porque debe estar antes de project() en el root CMakeLists.txt.
