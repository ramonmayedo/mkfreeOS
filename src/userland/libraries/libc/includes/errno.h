#ifndef ERRNO_H
#define ERRNO_H

extern int errno;

//Constantes POSIX (valores canonicos Linux/BSD). Coinciden con
//kernel/defines/errno.h para que ambos lados hablen el mismo lenguaje.
#define EPERM    1     //Operation not permitted
#define ENOENT   2     //No such file or directory
#define EIO      5     //I/O error
#define EBADF    9     //Bad file descriptor
#define EAGAIN   11    //Resource temporarily unavailable
#define ENOMEM   12    //Cannot allocate memory
#define EACCES   13    //Permission denied
#define EFAULT   14    //Bad address
#define EBUSY    16    //Device or resource busy
#define EEXIST   17    //File exists
#define ENOTDIR  20    //Not a directory
#define EISDIR   21    //Is a directory
#define EINVAL   22    //Invalid argument
#define ENFILE   23    //Too many open files in system
#define EMFILE   24    //Too many open files (process)
#define ENOSPC   28    //No space left on device
#define EROFS    30    //Read-only file system
#define ERANGE   34    //Out of range

#endif
