# windowserver — entry point (composition root) + impls concretas mkfreeOS.
# El core abstracto vive en windowing/core/server/ (mkfree_windowserver_core);
# aca viven main.cpp + los backends concretos que dependen de la plataforma:
#   LocalSocketTransport  — IWindowTransport sobre AF_LOCAL socket
#   PrimaryVideoOutput    — IVideoOutput sobre dev/video/primary0 + ioctl
#   EventServer           — reader de dev/input/mouse0 + dev/input/keyboard0
#                           (empuja IEvent* a EventQueue del core via push())
userspace_elf(server
    SOURCES
        main.cpp
        LocalSocketTransport.cpp
        PrimaryVideoOutput.cpp
        SystemVSharedMemory.cpp
        EventServer.cpp
    LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/linker.ld
    INCLUDES      ${CMAKE_CURRENT_SOURCE_DIR}
    DEPS          mkfree_windowserver_core mkfree_transport libgui libc libipc
    DEPLOY_DIR    bin
)
