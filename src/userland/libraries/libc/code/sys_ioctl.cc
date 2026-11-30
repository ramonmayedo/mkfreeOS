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

//ioctl — impl del header sys/ioctl.h. Comparte backend con unistd_io.cc
//(sysFileSystem + cmfIoctl) pero se separa para alinear con su header POSIX.
#include "../includes/syscall.h"
#include "../includes/sys/ioctl.h"
#include "../includes/sys/types.h"

enum commandFileSystem {
    cmfIoctl = 12
};

int ioctl(int fd, unsigned int cmd, void* arg) {
    return sysCall_4(sysFileSystem, cmfIoctl, fd,
                     (uintptr_t) cmd, (uintptr_t) arg);
}
