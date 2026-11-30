# windowing/transport — interfaces abstractas del canal cliente<->server.
# Solo headers, sin implementaciones concretas.
#
# Contenido:
#   IWindowTransport.h   interface server-side (listen/accept/send/recv/close)
#   IClientTransport.h   interface cliente-side (send/recv/available/fd/close)
#
# Los impls concretos AF_LOCAL viven junto a sus composition roots
# (mkfreeOS-specific):
#   LocalSocketTransport   → userland/gui/windowserver/
#   LocalClientTransport   → userland/gui/client/
add_library(mkfree_transport INTERFACE)

target_include_directories(mkfree_transport INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(mkfree_transport INTERFACE
    mkfree_protocol
)
