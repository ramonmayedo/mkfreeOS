# windowing/protocol — wire format compartido cliente<->server.
# Header-only. Sin dependencias del core ni del transport.
#
# Los headers reales se agregan cuando se muevan desde libipc/includes/.
add_library(mkfree_protocol INTERFACE)

target_include_directories(mkfree_protocol INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)
