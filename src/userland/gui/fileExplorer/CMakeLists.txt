userspace_elf(fileExplorer
    SOURCES       fileExplorer.cc
    LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
    DEPS          libguiclient mkfree_windowclient libgui libc libipc
    DEPLOY_DIR    bin
)
