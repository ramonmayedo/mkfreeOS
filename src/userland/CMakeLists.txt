# userland/ — todo lo que corre fuera del kernel.
# Orden: libraries primero (deps de todo lo demas).
add_subdirectory(libraries)
add_subdirectory(system)    # CLI: init, shell, ls, cat, mv, ... (usan libc + libipc)
add_subdirectory(gui)       # apps GUI + windowserver (usan libgui + mkfree_windowclient)
