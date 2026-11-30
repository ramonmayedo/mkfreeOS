# windowing/core/server — logica core del window server.
# Sin main / composition root — el binario vive en userland/gui/windowserver/.
#
# Layout:
#   WindowSubsystem/          orquestador top-level
#   WindowManager/            lifecycle de ventanas
#   HandleTable/              mapping opaque handle → IServerObject
#   Composer/                 pipeline de composicion + shapes + cursor + video output
#   Objects/                  implementaciones de IServerObject
#   Services/                 procesos long-running del server:
#                               WindowServer, ClientConnection, Frame
#                               events/, windows/, clipboard/, debug/, desktop/,
#                               input/, themes/, interface/
add_library(mkfree_windowserver_core STATIC
    WindowSubsystem/WindowSubsystem.cpp
    WindowManager/WindowManager.cpp
    OverlayManager/OverlayManager.cpp
    OverlayManager/Overlay.cpp
    HandleTable/HandleTable.cpp

    Services/WindowServer.cpp
    Services/ClientConnection.cpp
    Services/OutputQueue.cpp
    Services/Frame.cpp

    Objects/WindowObject.cpp
    Objects/TimerObject.cpp
    Objects/SharedMemoryObject.cpp
    Objects/ClipboardObject.cpp
    Objects/DebugSubscriptionObject.cpp
    Objects/DebugBufferObject.cpp
    Objects/EventObject.cpp

    Services/windows/Window.cpp
    Services/windows/WindowService.cpp
    Services/windows/WindowEventBus.cpp
    Services/windows/LegacyWindowProtocol.cpp
    Services/windows/WirePayloads.cpp
    Services/windows/PlacementManager.cpp

    Services/clipboard/ClipboardService.cpp

    Services/debug/DebugEventBus.cpp

    Services/desktop/Desktop.cpp
    Services/desktop/DesktopService.cpp
    Services/desktop/MainToolBar.cpp
    Services/desktop/ToolApp.cpp
    Services/desktop/Menu.cpp
    Services/desktop/overlays/WindowPreviewOverlay.cpp
    Services/desktop/overlays/WindowThumbnailContent.cpp
    Services/desktop/overlays/DefaultOverlayDecorator.cpp
    Services/desktop/overlays/AppRegistry.cpp
    Services/desktop/overlays/AppLauncherOverlay.cpp
    Services/desktop/overlays/AppGridContent.cpp

    Services/events/EventQueue.cpp
    Services/events/EventDispatcher.cpp
    Services/events/TimerServer.cpp

    Services/input/KeyboardLayout.cpp

    Composer/Composer.cpp
    Composer/WindowComposer.cpp
    Composer/MenuComposer.cpp
    Composer/DesktopComposer.cpp
    Composer/CursorComposer.cpp
    Composer/OverlayComposer.cpp
    Composer/DecorationRenderer.cpp
    Composer/RectWindowShape.cpp
    Composer/RoundWindowShape.cpp
    Composer/Cursor.cpp

    Services/themes/ClassicDecorationTheme.cpp
    Services/themes/ClassicCursorTheme.cpp
)

target_include_directories(mkfree_windowserver_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mkfree_windowserver_core PUBLIC
    userspace_flags
    mkfree_protocol
    mkfree_transport
    libgui
    libc
    libipc
)

set_target_properties(mkfree_windowserver_core PROPERTIES
    OUTPUT_NAME "mkfree_windowserver_core"
    PREFIX      ""
    SUFFIX      ".lib"
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
