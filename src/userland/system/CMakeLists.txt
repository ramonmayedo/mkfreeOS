# userland/system — utilidades del shell (init, console, ls, cat, mv, ...).
# Cada una es un .cc simple + linker.ld comun. userspace_elf() encapsula el
# patron ld → objcopy → .elf.
#
# Los programas del sistema (init, shell, ls, cat, mv, ...) se despliegan a
# ::/system/bin/ con `ninja deploy`. Los tests (servertest, clienttest) y
# rename (obsoleto) se compilan pero NO se despliegan.

set(SYSTEM_PROGS_DEPLOY
    shell init exec help
    mdir move rd reset
    deldir delete time cat
    hexdump
    terminal
    #Nuevos comandos:
    pwd echo sleep sync uname
    cp touch stat
    head tail wc grep
    ps kill
)

set(SYSTEM_PROGS_NODEPLOY
    servertest clienttest rename
)

foreach(prog ${SYSTEM_PROGS_DEPLOY})
    if (prog STREQUAL "terminal")
        # terminal standalone: motor compartido (terminal_engine.cpp) + entry standalone.
        # Sin dep de gui — el motor solo usa libc + libipc.
        # La app windowed vive en userland/gui/terminal_w/.
        userspace_elf(terminal
            SOURCES
                terminal/terminal.cc
                terminal/terminal_engine.cpp
                terminal/terminalrenderer.cpp
            LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
            DEPS          libc libipc
            DEPLOY_DIR    system/bin
        )
    else()
        userspace_elf(${prog}
            SOURCES       ${prog}.cc
            LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
            DEPS          libc libipc
            DEPLOY_DIR    system/bin
        )
    endif()
endforeach()

foreach(prog ${SYSTEM_PROGS_NODEPLOY})
    userspace_elf(${prog}
        SOURCES       ${prog}.cc
        LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
        DEPS          libc libipc
        #Sin DEPLOY_DIR — se compila pero no llega al disco.
    )
endforeach()

# Meta-target — 'ninja userland_all' compila todos.
set(USERLAND_TARGETS "")
foreach(prog ${SYSTEM_PROGS_DEPLOY} ${SYSTEM_PROGS_NODEPLOY})
    list(APPEND USERLAND_TARGETS ${prog}_raw)
endforeach()
add_custom_target(userland_all DEPENDS ${USERLAND_TARGETS}
    COMMENT "userland/system: utilidades del shell"
)
