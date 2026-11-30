# mkfreeOS — top-level project. Coordina kernel + bootloader + isokernel +
# userspace (library, userland, gui).
#
# Uso (desde src/):
#   cmake --preset x86-debug
#   cmake --build --preset x86-debug --target mkfreeos_all
#
# Outputs (bajo build/x86-debug/):
#   kernel/kernel.o                            kernel ELF32 con simbolos
#   kernel/kernel.bin                          kernel raw, ~1 MB
#   bootloader/x86/bootloader.o                bootloader real, 512 bytes
#   bootloader/x86/soloader.o                  secondary loader
#   imagebuilder/x86/disk.img                  disco raw que boot Bochs/QEMU
#   isokernel/x86/image.o                      ISO El Torito Joliet
#   library/library.lib                        libc freestanding + runtime
#   userland/<prog>.elf                       13 utilidades del shell
#   gui/gui.lib                          toolkit GUI (basics/components/client)
#   gui/windowserver/server.elf          windowserver
#   gui/applications/notepad/notepad.elf notepad GUI
#   gui/applications/fileExplorer/fileExplorer.elf
#   gui/applications/terminal/terminal_w.elf terminal windowed

cmake_minimum_required(VERSION 3.20)

project(mkfreeOS LANGUAGES C CXX ASM_NASM)

# Cache var compartida — cada subproyecto respeta esta arquitectura
set(KERNEL_ARCH "x86" CACHE STRING "Target architecture (x86, x64, arm, ...)")

# compile_commands.json para clangd/IntelliSense
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Helpers deploy (add_deploy_file + target `deploy`). Debe ir ANTES de
# userspace.cmake porque userspace_elf usa add_deploy_file cuando el .elf
# tiene DEPLOY_DIR.
include(cmake/deploy.cmake)

# Helpers userspace (INTERFACE lib userspace_flags + userspace_elf()).
# Se declara ANTES de los subdirs para que esten disponibles al configurar.
include(cmake/userspace.cmake)

# Subproyectos — orden importa: kernel produce kernel.bin y bootloader produce
# bootloader.o + soloader.o, los cuales el imagebuilder INCBIN'ea en disk.img.
# library debe ir antes de userland/gui porque ambos dependen de library.lib.
add_subdirectory(kernel)
add_subdirectory(bootloader)
add_subdirectory(imagebuilder)
add_subdirectory(isokernel)
add_subdirectory(windowing)  # protocolo + transporte + core del window system
add_subdirectory(userland)   # libraries + servers + gui + system CLIs (dep de windowing)
add_subdirectory(root)

# kernel.bin va a la raiz del FAT — el bootloader lo carga desde ::/kernel.bin.
# Espejado a root/kernel.bin y luego deployado (pipeline 2 etapas).
add_mirror_file(${CMAKE_BINARY_DIR}/kernel/kernel.bin kernel.bin)

# Target agregado — "compila todo (kernel + userspace)".
add_custom_target(mkfreeos_all
    DEPENDS kernel bootloader imagebuilder_disk isokernel_image
            libc libipc libgui
            mkfree_windowserver_core mkfree_windowclient
            userland_all
            server_raw notepad_raw fileExplorer_raw terminal_w_raw scrolltest_raw
    COMMENT "mkfreeOS build completo (kernel + userspace)"
)

# Target `deploy` — copia incremental al disk.img. Ver cmake/deploy.cmake.
# Debe llamarse DESPUES de todos los add_subdirectory + add_deploy_file
# para agregar todos los stamps registrados.
add_deploy_aggregator_target()
