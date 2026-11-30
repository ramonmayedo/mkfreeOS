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

#ifndef IFILESYSTEM_H
#define IFILESYSTEM_H

#include "../../defines/types.h"

//Flags de attr en FileEntry — usados por los drivers de FS al popular el
//entry de un ReadDir/GetInfo, y por userspace (dirent.h) al inspeccionarlo.
//Antes vivian en VirtualFileSystem.h; se movieron aqui al adelgazar el VFS.
#define ATTRK_DIRECTORY  0x01
#define ATTRK_ARCHIVE    0x02
#define ATTRK_VOLUME_ID  0x04

enum FsError {
    FS_OK = 0,
    FS_FILE_NOT_FOUND,
    FS_FILE_EXISTS,
    FS_NAME_TOO_LONG,
    FS_INVALID_NAME,
    FS_NOT_DIRECTORY,
    FS_IS_DIRECTORY,
    FS_NO_SPACE,
    FS_PERMISSION_DENIED,
    FS_IO_ERROR
};

struct VolumeInfo {
    char labelVolume[12];
    char labelType[9];
    char labelOem[9];
    u32  size;
};

struct FileEntry {
    char name[255];
    int  typeFile;
    u32  fileSize;
    u32  handle;
};

class IFileSystem {
public:
    virtual ~IFileSystem() = default;

    virtual void* Open   (const char *path, u32 flags, FileEntry *outInfo) = 0;
    virtual u64   Read   (void *handle, void *buffer, u64 size)             = 0;
    virtual u64   Write  (void *handle, const void *buffer, u64 size)       = 0;
    virtual u64   Seek   (void *handle, int whence, s64 offset)             = 0;
    virtual bool  Close  (void *handle)                                     = 0;

    virtual bool  Create (const char *path)                                 = 0;
    virtual bool  Mkdir  (const char *path)                                 = 0;
    virtual bool  Delete (const char *path)                                 = 0;
    virtual bool  Rename (const char *oldPath, const char *newPath)         = 0;

    virtual void* OpenDir  (const char *path, FileEntry *outInfo)          = 0;
    virtual bool  ReadDir  (void *dirHandle, FileEntry *out)               = 0;
    virtual bool  RewindDir(void *dirHandle)                                = 0;
    virtual bool  CloseDir (void *dirHandle)                               = 0;

    virtual bool         GetInfo      (const char *path, FileEntry *out)   = 0;
    virtual VolumeInfo* GetInfoVolume()                                    = 0;
};

#endif
