#include "SysNamespace.h"
#include "SysMemInfo.h"
#include "SysMemHeapInfo.h"
#include "SysMemPageHeapInfo.h"
#include "SysMemDeviceInfo.h"
#include "SysMemCacheInfo.h"
#include "SysMemSharedInfo.h"
#include "SysMemDmaInfo.h"
#include "../../libs/string/kpath.h"
#include "../score.h"
#include "../vfs/DirectoryObject.h"
#include "../../contracts/filesystem/IFileSystem.h"

extern KernelCore core;

void SysNamespace::initialize(VirtualFileSystem* fs) {
    fs->addMount(this);
}

IProcessHandleObject* SysNamespace::open(const char* path, int flags) {
    (void) flags;
    KPath p(path);

    if (p.empty()) {
        DirectoryObject* dir = new DirectoryObject();
        dir->addEntry("mem", ATTRK_DIRECTORY);
        return dir;
    }

    if (p.rootIs("mem") && !p.hasPart(1)) {
        DirectoryObject* dir = new DirectoryObject();
        dir->addEntry("info",   ATTRK_ARCHIVE);
        dir->addEntry("heap",   ATTRK_ARCHIVE);
        dir->addEntry("pheap",  ATTRK_ARCHIVE);
        dir->addEntry("device", ATTRK_ARCHIVE);
        dir->addEntry("cache",  ATTRK_ARCHIVE);
        dir->addEntry("shared", ATTRK_ARCHIVE);
        dir->addEntry("dma",    ATTRK_ARCHIVE);
        return dir;
    }

    if (p.rootIs("mem") && p.hasPart(1)) {
        if (p.partIs(1, "info"))   return new SysMemInfo();
        if (p.partIs(1, "heap"))   return new SysMemHeapInfo();
        if (p.partIs(1, "pheap"))  return new SysMemPageHeapInfo();
        if (p.partIs(1, "device")) return new SysMemDeviceInfo();
        if (p.partIs(1, "cache"))  return new SysMemCacheInfo();
        if (p.partIs(1, "shared")) return new SysMemSharedInfo();
        if (p.partIs(1, "dma"))    return new SysMemDmaInfo();
    }
    return nullptr;
}
