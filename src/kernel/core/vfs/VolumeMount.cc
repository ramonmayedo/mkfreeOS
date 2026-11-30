#include "VolumeMount.h"
#include "File.h"
#include "FsDirectoryObject.h"
#include "VolumeManager.h"
#include "../../core/score.h"

//SYNC WITH library/code/dirent.cc: DIR_R flag decide dir vs archivo regular.
#define DIR_R 0x10

extern KernelCore core;

VolumeMount::VolumeMount() : letter(0) { name[0] = 0; name[1] = 0; }

void VolumeMount::initialize(char letter_) {
    letter  = letter_;
    name[0] = letter_;
    name[1] = 0;
    core.fileSystem.addMount(this);
}

//Reconstruye "<letter>/<rest>" en el buffer del caller. Los backends
//(File, volumeManager) esperan el path con letra al principio.
void VolumeMount::makeVolumePath(char* buf, const char* rest) {
    buf[0] = letter;
    buf[1] = '/';
    int i = 0;
    for (; i < 296 && rest[i]; i++) buf[i + 2] = rest[i];
    buf[i + 2] = 0;
}

IProcessHandleObject* VolumeMount::open(const char* path, int flags) {
    char buf[300];
    makeVolumePath(buf, path);
    if (flags & DIR_R) {
        FsDirectoryObject* dir = new FsDirectoryObject(buf, (u32) flags);
        if (dir->getError() != 0) { delete dir; return 0; }
        return dir;
    }
    File* file = new File(buf, (u32) flags);
    if (file->getError() != 0) { delete file; return 0; }
    return file;
}

bool VolumeMount::create(const char* path) {
    char buf[300]; makeVolumePath(buf, path);
    return core.volumeManager.Create(buf);
}

bool VolumeMount::mkdir(const char* path) {
    char buf[300]; makeVolumePath(buf, path);
    return core.volumeManager.Mkdir(buf);
}

bool VolumeMount::remove(const char* path) {
    char buf[300]; makeVolumePath(buf, path);
    return core.volumeManager.Delete(buf);
}

bool VolumeMount::rename(const char* from, const char* to) {
    char bufFrom[300]; makeVolumePath(bufFrom, from);
    char bufTo[300];   makeVolumePath(bufTo,   to);
    return core.volumeManager.Rename(bufFrom, bufTo);
}
