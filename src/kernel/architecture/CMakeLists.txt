# Selector de arquitectura. Basado en KERNEL_ARCH cache var (default x86).
# Nuevas arquitecturas (x64, arm) solo requieren nuevo subdir + toolchain-*.cmake.

# Código común a toda la familia Intel (x86 + x64). No compilar para arm u otras archs.
if(KERNEL_ARCH STREQUAL "x86" OR KERNEL_ARCH STREQUAL "x64")
    add_subdirectory(intel)
endif()

if(KERNEL_ARCH STREQUAL "x86")
    add_subdirectory(x86)
elseif(KERNEL_ARCH STREQUAL "x64")
    add_subdirectory(x64)
elseif(KERNEL_ARCH STREQUAL "arm")
    add_subdirectory(arm)
else()
    message(FATAL_ERROR "Unsupported KERNEL_ARCH: ${KERNEL_ARCH}")
endif()

# arch.cc es arch-neutral (struct Arch definition). Todas las archs lo comparten.
target_sources(kernel PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/arch.cc)
