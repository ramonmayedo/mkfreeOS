# terminal_w — terminal windowed como cliente del windowserver.
# El motor (Terminal, LineEditor, shellReaderThreadFn) viene de terminal_engine.cpp
# compartido con userland/terminal (standalone). Solo main.cc es exclusivo de este target.
userspace_elf(terminal_w
    SOURCES
        main.cc
        ../../system/terminal/terminal_engine.cpp
        ../../system/terminal/terminalrenderer.cpp
    LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
    DEPS          libguiclient mkfree_windowclient libgui libc libipc
    DEPLOY_DIR    bin
)
