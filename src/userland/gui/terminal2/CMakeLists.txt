#terminal2 — nuevo terminal basado en widget tree (GWindowWidget + GTerminal + GScrollBar).
#GTerminal envuelve el motor Terminal (userland/terminal/) sobre un lienzo propio.
userspace_elf(terminal2
    SOURCES
        main.cc
        gterminal.cpp
        ../../system/terminal/terminal_engine.cpp
        ../../system/terminal/terminalrenderer.cpp
    LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
    DEPS          libguiclient mkfree_windowclient libgui libc libipc
    #Deploy como term2.elf — nombre 8.3 puro para evitar LFN clash con
    #terminal_w.elf en FAT (TERMIN~1.ELF colisiona sino).
    DEPLOY_DIR    bin
    DEPLOY_AS     term2.elf
)
