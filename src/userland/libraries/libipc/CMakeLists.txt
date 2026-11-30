# libipc — comunicacion inter-proceso (mailbox + sockets + msg + semaforos).
# Archive `libipc.lib`. Depende de libc para las llamadas syscall.

add_library(libipc STATIC
    code/mailboxipc.cc
    code/sys_msg.cc
    code/sys_socket.cc
)

# mkfree_protocol PUBLIC — libipc mismo usa `struct mkfree_msg` (sys_msg.cc)
# y los consumers de libipc (windowserver core, apps) tambien esperan
# resolver <mkfreewire.h> transitivamente. Vive ahora en windowing/protocol/.
target_link_libraries(libipc PUBLIC userspace_flags libc mkfree_protocol)

# Expose includes/ como PUBLIC — para <sys/socket.h>, <sys/msg.h>.
target_include_directories(libipc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/includes
)

set_target_properties(libipc PROPERTIES
    OUTPUT_NAME "libipc"
    PREFIX      ""
    SUFFIX      ".lib"
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
