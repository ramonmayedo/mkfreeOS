#pragma once
#include "Iso9660Types.h"
#include "Iso9660Volume.h"
//#include "../../../contracts/filesystem/IFileSystem.h"   // → fs/iso9660/
#include "../../contracts/filesystem/IFileSystem.h"
//#include "../../../libs/string/kstring.h"   // → fs/iso9660/
#include "../../libs/string/kstring.h"

#define ISO_CHECK     0
#define ISO_OPEN_FILE 1
#define ISO_OPEN_DIR  2

class Iso9660PathTable {
public:
    Iso9660PathTable(Iso9660Volume *v);

    int find(const char *path, int openMode,
             DirOpenIso9660  **outDir,
             FileOpenIso9660 **outFile,
             FileEntry *fi);

    int isValidChar(char *c);

private:
    int dirExist (char *name, u8 size, CahePathSearch *cache, int endFound,
                  DirOpenIso9660 **outDir, FileOpenIso9660 **outFile, FileEntry *fi);
    int fileExist(char *name, u8 size, CahePathSearch *cache,
                  FileOpenIso9660 **outFile, FileEntry *fi);

    Iso9660Volume *vol;
    char           buf[2048];
    char           name[255];
    KString        string;
};
