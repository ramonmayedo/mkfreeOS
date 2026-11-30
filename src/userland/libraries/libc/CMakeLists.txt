# libc — POSIX libc freestanding + runtime (_start + stdin/stdout/stderr).
# Archive `libc.lib` que linkean todos los userspace .elf.

add_library(libc STATIC
    # stdio
    code/stdio/file.cc
    code/stdio/print.cc
    code/stdio/scanf.cc
    code/stdio/input.cc
    code/stdio/parse.cc
    code/stdio/console.cc
    code/stdio/convert.cc
    code/stdio/prettyjson.cc

    # syscall + compiler helpers
    code/syscall.cc
    code/compiler/operator.cc

    # POSIX low-level I/O + strings
    code/string.cc
    code/unistd.cc
    code/unistd_io.cc
    code/sys_ioctl.cc

    # I/O user
    code/conio.cc
    code/time.cc

    # stdlib + heap
    code/stdlib.cc
    code/lldiv.cc
    code/memory.cc

    # math (x87 FPU wrappers: sin/cos/tan/atan2/sqrt/exp/log/pow/fabs/floor/ceil)
    code/math.cc

    # POSIX
    code/dirent.cc
    code/ctype.cc

    # shm (POSIX shared memory)
    code/shm.cc

    # threading + sync
    code/thread.cc
    code/pthread.cc
    code/sched.cc
    code/semaphore.cc

    # runtime (_start, stdin/stdout/stderr) + varios
    code/setjmp.asm
    code/system.cc
    code/errno.cc
    code/runtime.cc

    # text: grid + viewport + cursor + parser (genericos — terminal/editor/log)
    code/text/textgrid.cc
    code/text/textviewport.cc
    code/text/textcursor.cc
    code/text/ansiparser.cc
)

target_link_libraries(libc PRIVATE userspace_flags)

# Expose includes/ como PUBLIC — visible tanto a los .cc de libc mismo
# (uintptr_t, size_t via stddef.h) como a los consumers (via link).
target_include_directories(libc PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/includes
)

# Nombre de archive: "libc.lib" en vez del default "liblibc.a".
set_target_properties(libc PROPERTIES
    OUTPUT_NAME "libc"
    PREFIX      ""
    SUFFIX      ".lib"
    ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)
