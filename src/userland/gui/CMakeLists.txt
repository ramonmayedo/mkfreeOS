# userland/gui — windowserver (composition root) + composition root cliente + apps GUI.
# El nucleo abstracto del cliente (CClient, ClientObjects) vive en
# windowing/core/client/. Aca en gui/ viven:
#   client/       composition root del cliente (GClient + LocalClientTransport)
#   windowserver/ composition root del server (main.cpp + impls concretas)
#   {apps}/       binarios de las apps GUI que usan GClient.
add_subdirectory(client)         # libguiclient.lib — dep de todas las apps
add_subdirectory(windowserver)   # server.elf — composition root del window server
add_subdirectory(notepad)
add_subdirectory(fileExplorer)
add_subdirectory(terminal_w)
add_subdirectory(terminal2)
add_subdirectory(scrolltest)
add_subdirectory(debugviewer)
