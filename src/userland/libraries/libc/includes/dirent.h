#ifndef DIRENT_H
#define DIRENT_H
#include "sys/types.h"

//POSIX <dirent.h>. Directorios via handle opaco `DIR`; readdir devuelve
//puntero a un struct dirent interno reusado por el DIR — valido hasta la
//siguiente llamada a readdir/closedir sobre el mismo DIR. Sin allocs por
//entrada.

//Tipos POSIX d_type. Se exponen todos por convencion aunque el kernel solo
//emita DT_DIR y DT_REG hoy (traducidos por readdir desde el formato interno).
#define DT_UNKNOWN  0
#define DT_FIFO     1
#define DT_CHR      2
#define DT_DIR      4
#define DT_BLK      6
#define DT_REG      8
#define DT_LNK     10
#define DT_SOCK    12

typedef struct DIR DIR;         //Opaco — layout en dirent.cc

struct dirent {
    ino_t         d_ino;        //Identificador de la entrada (sector inicial en FAT)
    unsigned char d_type;       //DT_*
    char          d_name[256];  //Nombre terminado en \0

    //Extension no-POSIX: tamano en bytes (0 para directorios). rd/ls lo usan.
    unsigned int  fileSize;
};

DIR           *opendir  (const char *name);
struct dirent *readdir  (DIR *dirp);
int            closedir (DIR *dirp);
void           rewinddir(DIR *dirp);

#endif
