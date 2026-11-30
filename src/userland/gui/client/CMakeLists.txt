# userland/gui/client — composition root del cliente GUI.
# GClient:              crea LocalClientTransport y construye CClient.
# LocalClientTransport: impl AF_LOCAL de IClientTransport.
# Analogo simetrico a userland/gui/windowserver/ del lado server.
#
# El nucleo abstracto (CClient + ClientObjects) vive en
# windowing/core/client/ (target mkfree_windowclient). Las interfaces de
# transport viven en windowing/transport/ (target mkfree_transport).
add_library(libguiclient STATIC
    GClient/GClient.cpp
    LocalClientTransport.cpp
)

target_include_directories(libguiclient PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(libguiclient PUBLIC
    userspace_flags
    mkfree_windowclient
    mkfree_transport
    libgui
    libc
    libipc
)

set_target_properties(libguiclient PROPERTIES
    OUTPUT_NAME "libguiclient"
    PREFIX      ""
    SUFFIX      ".lib"
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
