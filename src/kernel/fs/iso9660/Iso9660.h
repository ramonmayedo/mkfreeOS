#pragma once
#include "Iso9660Types.h"
#include "Iso9660Volume.h"
#include "Iso9660PathTable.h"
#include "Iso9660Directory.h"
//#include "../../../contracts/filesystem/IFileSystem.h"   // → fs/iso9660/
#include "../../contracts/filesystem/IFileSystem.h"

class Iso9660 : public IFileSystem {
public:
    Iso9660(IPartitionBlock *partition);

    void* Open   (const char *path, u32 flags, FileEntry *outInfo)  override;
    u64   Read   (void *handle, void *buffer, u64 size)             override;
    u64   Write  (void *handle, const void *buffer, u64 size)       override;
    u64   Seek   (void *handle, int whence, s64 offset)             override;
    bool  Close  (void *handle)                                     override;
    bool  Create (const char *path)                                 override;
    bool  Mkdir  (const char *path)                                 override;
    bool  Delete (const char *path)                                 override;
    bool  Rename (const char *oldPath, const char *newPath)         override;
    void* OpenDir  (const char *path, FileEntry *outInfo)           override;
    bool  ReadDir  (void *dirHandle, FileEntry *out)                override;
    bool  RewindDir(void *dirHandle)                                override;
    bool  CloseDir (void *dirHandle)                                override;
    bool        GetInfo      (const char *path, FileEntry *out)     override;
    VolumeInfo* GetInfoVolume()                                     override;

private:
    int readFile  (FileOpenIso9660 *state, char *abuffer, u32 size);
    u32 setPosFile(FileOpenIso9660 *state, int whence, u32 offset);

    Iso9660Volume    vol;
    Iso9660PathTable pathTable;
    Iso9660Directory directory;
    char             readBuf[SIZE_BUFFER];
};
