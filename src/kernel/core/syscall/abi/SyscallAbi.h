#ifndef SYSCALLABI_H
#define SYSCALLABI_H

//SYNC WITH: library/includes/syscall.h — cualquier cambio aquí debe reflejarse
//en el userspace stub o los procesos userspace romperán al ejecutar syscalls.

enum eSystemCall {
    sysConsole = 1,   //LEGACY — Cpioscreen sigue vivo como red de seguridad post-Fase 4b, sin callers vivos.
    sysTime = 2,
    sysExclusion = 3, sysSystem = 4, sysFlushDisk = 5,
    //sysGraphics (6) RESERVED — antes video legacy. Nueva API vive en ioctl(fd, VIDEO_*, arg). No reutilizar sin migrar clientes.
    sysGraphics = 6, sysMouse = 7, sysAdminProcess = 8,
    sysFileSystem = 9, sysKeyBoard = 10, sysSharedMemory = 11,
    sysLog = 12,   //Diagnóstico: userspace escribe al debugcon del kernel
    //POSIX read/write/ioctl van por sysFileSystem + cmfRead/cmfWrite/cmfIoctl.
    sysSocket = 13 //AF_LOCAL/SOCK_STREAM (socket/bind/listen/accept/connect); send/recv via write/read
};

enum eCommandSytem {
    cmsReset = 1, cmsShutDown = 2
};

#endif
