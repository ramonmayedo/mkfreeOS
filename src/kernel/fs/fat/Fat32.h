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

#ifndef FAT32_H
#define FAT32_H
#include "FatDirectory.h"
//#include "../../../contracts/filesystem/IFileSystem.h"   // → fs/fat/
#include "../../contracts/filesystem/IFileSystem.h"
//#include "../../../contracts/filesystem/IKernelServices.h"   // → fs/fat/
#include "../../contracts/filesystem/IKernelServices.h"

class KernelPagePool;

class Fat32 : public IFileSystem {
public:
    Fat32(IPartitionBlock *p, IKernelServices *s);

    void* Open      (const char *path, u32 flags, FileEntry *outInfo)  override;
    u64   Read      (void *handle, void *buffer, u64 size)             override;
    u64   Write     (void *handle, const void *buffer, u64 size)       override;
    u64   Seek      (void *handle, int whence, s64 offset)             override;
    bool  Close     (void *handle)                                     override;
    bool  Create    (const char *path)                                 override;
    bool  Mkdir     (const char *path)                                 override;
    bool  Delete    (const char *path)                                 override;
    bool  Rename    (const char *oldPath, const char *newPath)         override;
    void* OpenDir   (const char *path, FileEntry *outInfo)             override;
    bool  ReadDir   (void *dirHandle, FileEntry *out)                  override;
    bool  RewindDir (void *dirHandle)                                  override;
    bool  CloseDir  (void *dirHandle)                                  override;
    bool        GetInfo      (const char *path, FileEntry *out)        override;
    VolumeInfo* GetInfoVolume()                                        override;

private:
    IKernelServices *services;

    //Orden de declaracion = orden de construccion: `pool` primero para que
    //este disponible cuando se construya `vol` (que lo recibe).
    KernelPagePool *pool;
    FatVolume       vol;
    FatTable        table;
    FatAllocator    alloc;
    FatDirectory    directory;
};

#endif
