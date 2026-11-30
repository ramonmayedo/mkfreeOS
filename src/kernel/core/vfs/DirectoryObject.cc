#include "DirectoryObject.h"
#include "../../contracts/filesystem/IFileSystem.h"   //FileEntry (para usarlo, no solo fwd)
//#include "../../storage/filesystem/IFileSystem.h"   // → contracts/filesystem/
#include "../../libs/string/kstring.h"

DirectoryObject::DirectoryObject() : cursor(0) {
    entries.initialize();
}

DirectoryObject::~DirectoryObject() {
    for (int i = 0; i < entries.count(); i++)
        delete entries.getItem(i);
}

void DirectoryObject::addEntry(const char* name, int typeFile) {
    DirEntry* e = new DirEntry();
    int i = 0;
    for (; i < 254 && name[i]; i++) e->name[i] = name[i];
    e->name[i]    = 0;
    e->typeFile   = typeFile;
    entries.add(e);
}

bool DirectoryObject::hasEntry(const char* name) {
    for (int i = 0; i < entries.count(); i++)
        if (KString::equals(entries.getItem(i)->name, name)) return true;
    return false;
}

bool DirectoryObject::readDir(FileEntry* out) {
    if (!out) return false;
    if (cursor >= entries.count()) return false;
    DirEntry* e = entries.getItem(cursor);
    int i = 0;
    for (; e->name[i] && i < 254; i++) out->name[i] = e->name[i];
    out->name[i]  = 0;
    out->typeFile = e->typeFile;
    out->fileSize = 0;
    out->handle   = 0;
    cursor++;
    return true;
}

bool DirectoryObject::rewind() {
    cursor = 0;
    return true;
}
