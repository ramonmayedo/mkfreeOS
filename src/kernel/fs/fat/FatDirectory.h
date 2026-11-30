#pragma once
#include "FatVolume.h"
#include "FatTable.h"
#include "FatAllocator.h"
//#include "../VirtualFileSystem.h"   // → core/vfs/
#include "../../core/vfs/VirtualFileSystem.h"
//#include "../../../contracts/filesystem/ITimeProvider.h"   // → fs/fat/
#include "../../contracts/filesystem/ITimeProvider.h"
//#include "../ITimeProvider.h"   // → contracts/filesystem/

static const int FD_FILE = 1;
static const int FD_DIR  = 2;

class FatDirectory {
public:
    FatDirectory(FatVolume *v, FatTable *t, FatAllocator *a);

    // Navega path. mode = FD_FILE o FD_DIR.
    // Retorna 0 en éxito; outFile/outDir alojados con new (caller libera).
    int  openPath(const char *path, int mode,
                  FileEntry *outInfo,
                  FileOpen **outFile,
                  DirOpen  **outDir);

    bool readNext (DirOpen *dir, FileEntry *out);
    int  create   (const char *path, int attrType);   // ATTR_ARCHIVE / ATTR_DIRECTORY
    void getRoot  (FileEntry *out);
    void setProvider(ITimeProvider *tp) { timeProvider = tp; }

private:
    int  findEntry    (u32 *cluster, char *name, bool createHandle, int mode,
                       FileEntry *outInfo, FileOpen **outFile, DirOpen **outDir);
    u32  buildHandle  (DirFat32 *e, const char *name, bool create, int mode,
                       FileEntry *out, FileOpen **outFile, DirOpen **outDir);
    int  getFreeSlots (int parts, u32 dirCluster, u32 *beforeEntry,
                       int *indexEntry, u32 *entryDir);
    int  extractLFN   (int idx, int size, int off, DirLFNFat32 *d, char *out);
    void readSFN      (DirFat32 *e, char *out);
    int  toShort      (char *large, char *out11);
    int  toLarge      (char *name,  DirLFNFat32 *ent, int offset);
    u8   checkSum     (char *n11);
    int  isValidName  (char *name);
    int  isValidChar  (char c);
    u16  getTime      ();
    u16  getDate      ();
    void setAttrib    (DirFat32 *e, u32 cluster, int type);
    void setAttribLFN (DirLFNFat32 *e, int ord, u8 sum);
    void makeSubDir   (u32 newCluster, u32 parentCluster);
    void initRoot     (DirOpen *d);

    FatVolume     *vol;
    FatTable      *table;
    FatAllocator  *alloc;
    ITimeProvider *timeProvider;
};
