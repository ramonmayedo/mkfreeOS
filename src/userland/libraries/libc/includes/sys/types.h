#ifndef SYS_TYPES_H
#define SYS_TYPES_H

#include <stddef.h>

typedef long          ssize_t;   //POSIX: read/write count con signo (permite -1 en error)
typedef long          off_t;     //POSIX: offset de archivo (lseek). long en sistemas 32-bit.
typedef long          fpos_t;    //C: posicion de archivo opaca (fgetpos/fsetpos).
typedef unsigned long uintptr_t; //C99: entero unsigned suficiente para contener un puntero.
typedef long          intptr_t;  //C99: entero signed suficiente para contener un puntero.
typedef int           pid_t;     //POSIX: process id.
typedef int           key_t;     //POSIX SysV IPC: clave de cola/segmento (msgget/shmget).
typedef unsigned long useconds_t;//POSIX: microsegundos (obsoleto en favor de timespec).
typedef unsigned long ino_t;     //POSIX: inode number. En FAT usamos el sector inicial como token.
typedef unsigned int  mode_t;    //POSIX: permisos octales estilo 0755. Hoy se ignora.

#endif
