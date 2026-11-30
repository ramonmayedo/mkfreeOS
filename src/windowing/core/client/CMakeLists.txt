# windowing/core/client — cliente base del window server (neutral, sin plataforma).
#
# Layout:
#   CClient/          protocolo cliente puro (sin toolkit ni transport concreto)
#   ClientObjects/    wrappers de handles server-side (CWindow, LocalTimerService,
#                     Clipboard, WindowSurface, CDebug)
#
# El composition root (GClient + LocalClientTransport) vive en
# userland/gui/client/ — es implementacion de plataforma mkfreeOS.
# Los widgets del toolkit (button, label, treeview, etc.) siguen viviendo en
# userland/libraries/libgui/widget/ y linkean contra este target.
add_library(mkfree_windowclient STATIC
    CClient/CClient.cpp

    ClientObjects/CWindow.cpp
    ClientObjects/ClientDispatcher.cpp
    ClientObjects/Clipboard.cpp
    ClientObjects/LocalTimerService.cpp
    ClientObjects/WindowSurface.cpp
    ClientObjects/CDebug.cpp
)

target_include_directories(mkfree_windowclient PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mkfree_windowclient PUBLIC
    userspace_flags
    mkfree_protocol
    mkfree_transport
    libc
    libipc
    libgui
)

set_target_properties(mkfree_windowclient PROPERTIES
    OUTPUT_NAME "mkfree_windowclient"
    PREFIX      ""
    SUFFIX      ".lib"
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
