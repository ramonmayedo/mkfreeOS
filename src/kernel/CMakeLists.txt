# mkfreeOS kernel — subproyecto (invocado desde src/CMakeLists.txt).
# El target `kernel` produce build/<preset>/kernel.o (ELF32) + kernel.bin (raw).

# Helpers locales — flags/link/includes especificos del kernel
include(cmake/flags.cmake)     # INTERFACE lib kernel_flags
include(cmake/linker.cmake)    # kernel_objcopy() function

# Target ejecutable — nombre final kernel.o (paridad con makefile)
add_executable(kernel)
set_target_properties(kernel PROPERTIES
    OUTPUT_NAME "kernel"
    SUFFIX      ".o"
)

# INTERFACE lib inyecta flags/link/includes en el target
target_link_libraries(kernel PRIVATE kernel_flags)

# Modulos — cada uno aporta sources al target `kernel`
add_subdirectory(architecture)
add_subdirectory(defines)
add_subdirectory(core)
add_subdirectory(drivers)
add_subdirectory(graphics)
add_subdirectory(storage)
add_subdirectory(device)
add_subdirectory(fs)
add_subdirectory(init)
add_subdirectory(partition)
add_subdirectory(libs)

# Post-build: kernel.o -> kernel.bin
kernel_objcopy(kernel)
