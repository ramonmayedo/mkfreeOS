#pragma once
#include "Iso9660Types.h"
#include "Iso9660Volume.h"
//#include "../../../contracts/filesystem/IFileSystem.h"   // → fs/iso9660/
#include "../../contracts/filesystem/IFileSystem.h"
//#include "../../../libs/string/kstring.h"   // → fs/iso9660/
#include "../../libs/string/kstring.h"

class Iso9660Directory {
public:
    Iso9660Directory(Iso9660Volume *v);
    int  readNext(DirOpenIso9660 *dir, FileEntry *fi);
    void initRoot(DirOpenIso9660 *dir);
private:
    Iso9660Volume *vol;
    char           buf[2048];
    KString        string;
};
