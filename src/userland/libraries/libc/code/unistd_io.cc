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

//POSIX low-level I/O — impl del header unistd.h. Wrappers finos sobre
//sysFileSystem + cmf*. ioctl vive aparte en sys_ioctl.cc.
//Casts (uintptr_t) preparan la libc para migracion x64 sin tocar codigo.
#include "../includes/syscall.h"
#include "../includes/unistd.h"
#include "../includes/sys/types.h"

enum commandFileSystem {
    cmfOpen = 6, cmfRead = 7, cmfWrite = 8, cmfClose = 9, cmfLSeek = 11
};

int open(const char* filename, int flags, ...) {
    return sysCall_3(sysFileSystem, cmfOpen, (uintptr_t) filename, (uintptr_t) flags);
}

ssize_t read(int fd, void* abuffer, size_t count) {
    return (ssize_t) sysCall_4(sysFileSystem, cmfRead, fd,
                               (uintptr_t) abuffer, (uintptr_t) count);
}

ssize_t write(int fd, const void* abuffer, size_t count) {
    return (ssize_t) sysCall_4(sysFileSystem, cmfWrite, fd,
                               (uintptr_t) abuffer, (uintptr_t) count);
}

int close(int fd) {
    return sysCall_2(sysFileSystem, cmfClose, fd);
}

off_t lseek(int fd, off_t aoffset, int awhence) {
    return (off_t) sysCall_4(sysFileSystem, cmfLSeek, fd,
                             (uintptr_t) aoffset, (uintptr_t) awhence);
}
