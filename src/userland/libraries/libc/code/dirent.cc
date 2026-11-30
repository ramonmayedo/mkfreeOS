/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

//POSIX <dirent.h> + <sys/stat.h>/mkdir + <unistd.h>/rmdir sobre sysFileSystem.
//Kernel escribe su FileEntry crudo (name/typeFile/handle/fileSize); readdir
//traduce en el buffer del DIR opaco y devuelve un puntero interno reutilizado.
#include "../includes/dirent.h"
#include "../includes/sys/stat.h"
#include "../includes/unistd.h"
#include "../includes/syscall.h"
#include "../includes/stdlib.h"
#include "../includes/sys/types.h"

//SYNC WITH: kernel/core/syscall/handlers/filesystem.cc (enum commandFileSystem)
enum commandFileSystem {
    cmfCreateDir = 1, cmfDeleteFile = 2, cmfDeleteFolder = 3,
    cmfRenameFile = 4, cmfMoveFile = 5,
    cmfOpen = 6, cmfRead = 7, cmfWrite = 8, cmfClose = 9,
    cmfGetEntDir = 10, cmfLSeek = 11, cmfIoctl = 12,
    cmfRewindDir = 13
};

#define DIR_R 0x10          //SYNC WITH kernel/core/vfs/VolumeMount.cc

//SYNC WITH FileEntry en kernel/contracts/filesystem/IFileSystem.h:49-54.
//El kernel lo escribe raw; readdir traduce typeFile ATTRK_* a d_type DT_*.
struct KernelDirEntry {
    char         name[255];
    int          typeFile;  //0x01=DIR (ATTRK_DIRECTORY), 0x02=ARCH (ATTRK_ARCHIVE)
    unsigned int fileSize;
    unsigned int handle;
};

struct DIR {
    int           fd;
    int           flags;
    struct dirent current;  //Buffer devuelto por readdir; sobrescrito cada llamada
};

static unsigned char translateType(int attrk) {
    if (attrk & 0x01) return DT_DIR;
    if (attrk & 0x02) return DT_REG;
    return DT_UNKNOWN;
}

DIR *opendir(const char *name) {
    if (name == 0) return 0;
    int fd = sysCall_3(sysFileSystem, cmfOpen,
                       (uintptr_t) name, (uintptr_t) DIR_R);
    if (fd < 0) return 0;
    DIR *dir = (DIR*) malloc(sizeof(DIR));
    if (!dir) { sysCall_2(sysFileSystem, cmfClose, fd); return 0; }
    dir->fd    = fd;
    dir->flags = DIR_R;
    return dir;
}

struct dirent *readdir(DIR *dirp) {
    if (!dirp) return 0;
    struct KernelDirEntry raw;
    int more = sysCall_3(sysFileSystem, cmfGetEntDir,
                         dirp->fd, (uintptr_t) &raw);
    if (more == 0) return 0;
    dirp->current.d_ino    = raw.handle;
    dirp->current.d_type   = translateType(raw.typeFile);
    dirp->current.fileSize = raw.fileSize;
    int i = 0;
    while (raw.name[i] && i < 255) { dirp->current.d_name[i] = raw.name[i]; i++; }
    dirp->current.d_name[i] = 0;
    return &dirp->current;
}

int closedir(DIR *dirp) {
    if (!dirp) return -1;
    int r = sysCall_2(sysFileSystem, cmfClose, dirp->fd);
    free(dirp);
    return (r >= 0) ? 0 : -1;
}

void rewinddir(DIR *dirp) {
    if (!dirp) return;
    sysCall_2(sysFileSystem, cmfRewindDir, dirp->fd);
}

int mkdir(const char *path, mode_t mode) {
    (void) mode;    //TODO: propagar permisos cuando el kernel los soporte
    if (path == 0) return -1;
    return sysCall_2(sysFileSystem, cmfCreateDir, (uintptr_t) path);
}

int rmdir(const char *path) {
    if (path == 0) return -1;
    return sysCall_2(sysFileSystem, cmfDeleteFolder, (uintptr_t) path);
}
