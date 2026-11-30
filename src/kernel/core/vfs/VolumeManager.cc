#include "VolumeManager.h"
#include "../../core/score.h"

extern KernelCore core;

VolumeManager::VolumeManager() {
    mediaOcuped = 0;
    mediaFree   = MAX_UNI;
    indexFree   = 0;
    for (int i = 0; i < MAX_UNI; i++) media[i].flags = 0;
}

void VolumeManager::initialize() {
    //Ya no se auto-registra en el VFS — VolumeMount (IVirtualMount por
    //letra) envuelve este manager. Una instancia por letra montada.
}

int VolumeManager::mount(IFileSystem* fs) {
    if (!fs) return -1;
    if (indexFree >= MAX_UNI) return -1;
    Media& m = media[indexFree];
    m.letter = 'a' + indexFree;
    m.flags  = MEDIA_BUSY;
    m.fs     = fs;
    m.type   = 0;
    m.idDisk = 0;
    m.offsetSectorPartition = 0;
    //Auto-mount en el VFS: instanciamos el IVirtualMount para esta letra
    //(hasta hoy se hacia a mano desde start() solo para 'a'). Primer disco -> 'a',
    //segundo -> 'b', etc. — sin que kernel.cc necesite saber cuantos hay.
    mounts[indexFree].initialize(m.letter);
    int idx = indexFree;
    indexFree++;
    return idx;
}

int VolumeManager::getIndexMedia(char letter) {
    for (int i = 0; i < MAX_UNI; i++)
        if ((media[i].flags & MEDIA_BUSY) && media[i].letter == letter) return i;
    return -1;
}

int VolumeManager::selectVolume(char letter) {
    return getIndexMedia(letter);
}

IFileSystem* VolumeManager::resolve(const char* fullPath, const char** subPath) {
    if (!fullPath || fullPath[0] == 0) return 0;
    int i = getIndexMedia(fullPath[0]);
    if (i == -1) return 0;
    if (fullPath[1] != '/') return 0;
    if (subPath) *subPath = fullPath + 2;
    return media[i].fs;
}

bool VolumeManager::Create(const char* path) {
    const char* sub;
    IFileSystem* fs = resolve(path, &sub);
    return fs ? fs->Create(sub) : false;
}

bool VolumeManager::Mkdir(const char* path) {
    const char* sub;
    IFileSystem* fs = resolve(path, &sub);
    return fs ? fs->Mkdir(sub) : false;
}

bool VolumeManager::Delete(const char* path) {
    const char* sub;
    IFileSystem* fs = resolve(path, &sub);
    return fs ? fs->Delete(sub) : false;
}

bool VolumeManager::Rename(const char* from, const char* to) {
    const char* subFrom;
    IFileSystem* fs = resolve(from, &subFrom);
    if (!fs) return false;
    if (!to || to[0] != from[0] || to[1] != '/') return false;   //cross-volume no soportado
    return fs->Rename(subFrom, to + 2);
}

VolumeInfo* VolumeManager::getInfoVolume(char letter) {
    int i = getIndexMedia(letter);
    if (i == -1) return 0;
    return media[i].fs->GetInfoVolume();
}

