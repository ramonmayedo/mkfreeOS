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

#ifndef FILE_H
#define FILE_H

#include "../../contracts/filesystem/IFileSystem.h"
//#include "IFileSystem.h"   // → contracts/filesystem/
#include "../syscall/abi/VfsAbi.h"
#include "../../contracts/object/IProcessHandleObject.h"

//Wrapper per-proceso sobre un handle de IFileSystem — SOLO archivos
//regulares. Los directorios se abren como FsDirectoryObject (que expone
//IDirectoryObject via queryInterface). Cada File posee su propio handle;
//el destructor lo cierra. Sin estado compartido entre instancias.
//
//Firmas de read/write alineadas con IProcessHandleObject (base) — asi el
//dispatcher del VFS (cmfRead/cmfWrite) usa `h->read/write` directamente,
//sin static_cast.
class File : public IProcessHandleObject {
public:
    File(const char *afileName, u32 aflags);
    ~File();

    int  read     (void* buffer, u32 size)   override;
    int  write    (void* buffer, u32 size)   override;
    int  seek     (int offset, int whence)   override;
    int  getSize  ()                         override { return info.fileSize; }
    const char* typeName() const             override { return "file"; }

    int   getTypeFile(){ return info.typeFile; }
    char *getName()    { return info.name;     }
    int   getError()   { return error;         }

private:
    IFileSystem *fs;         //driver del volumen que resolvio el path
    void        *handle;     //handle de archivo del driver
    FileEntry   info;       //metadata por valor — poblada por Open
    u32          flags;
    int          error;
};

#endif
