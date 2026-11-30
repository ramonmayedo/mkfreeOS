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

#include "File.h"
#include "../../core/score.h"

extern KernelCore core;


File::File(const char *afileName, u32 aflags) :
    fs(0), handle(0), flags(aflags), error(0)
{
    info.name[0] = 0;
    info.typeFile = 0;
    info.fileSize = 0;
    info.handle = 0;

    const char *sub = 0;
    fs = core.volumeManager.resolve(afileName, &sub);
    if (!fs) { error = -1; return; }

    if (flags & FILE_CREATE) {
        //Si existe y no se trunca, error. Si existe y hay TRUNCATE, borrar.
        if (fs->GetInfo(sub, &info)) {
            if (flags & FILE_TRUNCATE) fs->Delete(sub);
            else { error = FS_FILE_EXISTS; return; }
        }
        if (!fs->Create(sub)) { error = 1; return; }
    }

    if (flags & FILE_RW) {
        handle = fs->Open(sub, flags, &info);
        if (!handle) error = 1;
    } else {
        error = 1;   //Sin FILE_RW no hay uso valido para File (dirs → FsDirectoryObject)
    }
}

File::~File() {
    if (!fs) return;
    if (handle) fs->Close(handle);
}

int File::read(void* buffer, u32 size) {
    if (error || !handle || !(flags & FILE_R)) return 0;
    return (int) fs->Read(handle, (char*) buffer, (u64) size);
}

int File::write(void* buffer, u32 size) {
    if (error || !handle || !(flags & FILE_W)) return 0;
    return (int) fs->Write(handle, (char*) buffer, (u64) size);
}

int File::seek(int offset, int whence) {
    if (error || !handle) return 0;
    return (int) fs->Seek(handle, whence, (s64) offset);
}

