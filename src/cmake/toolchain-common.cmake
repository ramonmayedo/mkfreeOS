# Raices del toolchain — unico lugar donde cambiar la ubicacion del compilador.
# Incluido por toolchain-x86.cmake (y futuras variantes toolchain-x64.cmake, etc).
#
# Cambiar TOOLCHAIN_ROOT aqui actualiza automaticamente todos los compiladores y
# herramientas (objcopy, ld, gcc, g++) en todo el proyecto.

set(TOOLCHAIN_ROOT "C:/gcc"  CACHE PATH "Raiz del cross-compiler (bin/x86_64-elf-*)")
set(NASM_ROOT      "C:/nasm" CACHE PATH "Raiz de NASM")

# FORCE: recalculado en cada configure para mantenerse coherente con TOOLCHAIN_ROOT.
set(TOOLCHAIN_OBJCOPY "${TOOLCHAIN_ROOT}/bin/x86_64-elf-objcopy.exe"
    CACHE FILEPATH "objcopy del cross-compiler" FORCE)
