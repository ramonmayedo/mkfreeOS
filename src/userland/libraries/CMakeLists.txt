# userland/libraries — bibliotecas linkables por targets user.
# Orden: libc primero (base), libipc despues (depende de libc via syscall),
# libgui al final (depende de libc + libipc).
add_subdirectory(libc)
add_subdirectory(libipc)
add_subdirectory(libgui)
