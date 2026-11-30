# windowing/ — sistema de ventanas mkfree (protocolo + transporte + core).
#
# Estructura:
#   protocol/     wire format cliente<->server (mkfreewire.h + commands.h)
#   transport/    ITransport + implementaciones AF_LOCAL (server + cliente)
#   core/server/  WindowSubsystem, WindowManager, Composer, Objects, HandleTable, Services
#   core/client/  CClient, GClient, ClientObjects (wrappers de handles del server)
#
# Los targets exportados:
#   mkfree_protocol              INTERFACE (solo headers)
#   mkfree_transport             STATIC
#   mkfree_windowserver_core     STATIC (reemplazo del antiguo windowservercore)
#   mkfree_windowclient          STATIC (reemplazo de client/ dentro de libgui + gui/client/)

add_subdirectory(protocol)
add_subdirectory(transport)
add_subdirectory(core/server)
add_subdirectory(core/client)
