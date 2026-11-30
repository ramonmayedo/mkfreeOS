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

#ifndef IPARTITIONBLOCK_H
#define IPARTITIONBLOCK_H
#include "../../defines/types.h"

//Contrato LOGICO: una instancia por particion. NO es hardware.
//Envuelve un `IBlockDevice` + `startLBA` y ofrece I/O relativa al
//inicio de la particion. Los drivers de FS (Cfat, Iso9660, ...) solo
//conocen este contrato — no saben si el disco es ATA, SATA, NVMe, USB
//o RAM disk, ni en que offset fisico esta la particion.
class IPartitionBlock {
public:
    virtual ~IPartitionBlock() {}
    //`block` = LBA RELATIVO al inicio de la particion (0 = boot block).
    virtual int readBlock  (u64 block, u32 count, char *buffer) = 0;
    virtual int writeBlock (u64 block, u32 count, char *buffer) = 0;
    //Tamaño en bloques de la particion (no del disco fisico entero).
    virtual u64 getSectorCount() = 0;
    virtual u32 getBlockSize()   = 0;
    //Tipo del MBR (FAT_32=0xC, ISO9660=0x91, ...). Usado por
    //`FsManager::detectFilesystem` para elegir el driver correcto.
    virtual u8  getPartitionType() = 0;
};

#endif
