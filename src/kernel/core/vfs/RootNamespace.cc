#include "RootNamespace.h"
#include "DirectoryObject.h"
#include "../../libs/string/kstring.h"
#include "../../libs/string/kpath.h"
#include "../../contracts/filesystem/IFileSystem.h"   //ATTRK_DIRECTORY
//#include "IFileSystem.h"   // → contracts/filesystem/

void RootNamespace::initialize() {
    mounts.initialize();
}

void RootNamespace::addMount(IVirtualMount* m) {
    if (m) mounts.add(m);
}

IVirtualMount* RootNamespace::findMount(const char* first, u32 firstLen) {
    for (int i = 0; i < mounts.count(); i++) {
        IVirtualMount* m = mounts.getItem(i);
        u32 nameLen = KString::length(m->getName());
        if (nameLen != firstLen) continue;
        if (!KString::equalsN(m->getName(), first, nameLen)) continue;
        return m;
    }
    return 0;
}

IProcessHandleObject* RootNamespace::openRootDirectory() {
    DirectoryObject* dir = new DirectoryObject();
    for (int i = 0; i < mounts.count(); i++)
        dir->addEntry(mounts.getItem(i)->getName(), ATTRK_DIRECTORY);
    return dir;
}

IProcessHandleObject* RootNamespace::open(const char* path, int flags) {
    if (!path || path[0] == 0) return openRootDirectory();
    PathParts p;
    if (!splitPath(path, '/', p)) {
        //Sin '/' — path es solo un nombre de mount. Devolver dir raiz.
        for (int i = 0; i < mounts.count(); i++) {
            IVirtualMount* m = mounts.getItem(i);
            if (KString::equals(m->getName(), path)) return m->open("", flags);
        }
        return 0;
    }
    IVirtualMount* m = findMount(p.first, p.firstLen);
    return m ? m->open(p.second, flags) : 0;
}

bool RootNamespace::create(const char* path) {
    PathParts p;
    if (!splitPath(path, '/', p)) return false;
    IVirtualMount* m = findMount(p.first, p.firstLen);
    return m ? m->create(p.second) : false;
}

bool RootNamespace::mkdir(const char* path) {
    PathParts p;
    if (!splitPath(path, '/', p)) return false;
    IVirtualMount* m = findMount(p.first, p.firstLen);
    return m ? m->mkdir(p.second) : false;
}

bool RootNamespace::remove(const char* path) {
    PathParts p;
    if (!splitPath(path, '/', p)) return false;
    IVirtualMount* m = findMount(p.first, p.firstLen);
    return m ? m->remove(p.second) : false;
}

bool RootNamespace::rename(const char* from, const char* to) {
    PathParts pf, pt;
    if (!splitPath(from, '/', pf)) return false;
    if (!splitPath(to,   '/', pt)) return false;
    //Cross-mount rename no soportado (seria un move fisico entre backends).
    if (pf.firstLen != pt.firstLen) return false;
    if (!KString::equalsN(pf.first, pt.first, pf.firstLen)) return false;
    IVirtualMount* m = findMount(pf.first, pf.firstLen);
    return m ? m->rename(pf.second, pt.second) : false;
}
