#include "FsDirectoryObject.h"
#include "VolumeManager.h"
#include "../score.h"

extern KernelCore core;

FsDirectoryObject::FsDirectoryObject(const char *path, u32 flags) :
    fs(0), dirHandle(0), error(0)
{
    (void) flags;   //DIR_R implicito — este object solo se instancia para dirs
    info.name[0] = 0;
    info.typeFile = 0;
    info.fileSize = 0;
    info.handle   = 0;

    const char *sub = 0;
    fs = core.volumeManager.resolve(path, &sub);
    if (!fs) { error = -1; return; }

    dirHandle = fs->OpenDir(sub, &info);
    if (!dirHandle) error = 1;
}

FsDirectoryObject::~FsDirectoryObject() {
    if (fs && dirHandle) fs->CloseDir(dirHandle);
}

bool FsDirectoryObject::readDir(FileEntry* out) {
    if (error || !dirHandle) return false;
    return fs->ReadDir(dirHandle, out);
}

bool FsDirectoryObject::rewind() {
    if (error || !dirHandle) return false;
    return fs->RewindDir(dirHandle);
}
