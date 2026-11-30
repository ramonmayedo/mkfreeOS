#include "Iso9660.h"

namespace {
    struct IsoFileHandle {
        FileOpenIso9660 *fileState;
        FileEntry         info;
    };
    struct IsoDirHandle {
        DirOpenIso9660 *dirState;
        DirOpenIso9660  initialState;   //snapshot para RewindDir
        FileEntry        info;
    };
}

Iso9660::Iso9660(IPartitionBlock *partition)
    : vol(partition), pathTable(&vol), directory(&vol) {}

void* Iso9660::Open(const char *path, u32 flags, FileEntry *outInfo) {
    (void) flags;
    FileOpenIso9660 *fileState = 0;
    FileEntry fi = {};
    if (pathTable.find(path, ISO_OPEN_FILE, 0, &fileState, &fi) != 0) return 0;
    IsoFileHandle *h = new IsoFileHandle;
    h->fileState = fileState;
    h->info      = fi;
    if (outInfo) *outInfo = fi;
    return h;
}

u64 Iso9660::Read(void *handle, void *buffer, u64 size) {
    if (!handle) return 0;
    IsoFileHandle *h = (IsoFileHandle*) handle;
    return (u64) readFile(h->fileState, (char*) buffer, (u32) size);
}

u64 Iso9660::Write(void *handle, const void *buffer, u64 size) {
    (void) handle; (void) buffer; (void) size;
    return 0;
}

u64 Iso9660::Seek(void *handle, int whence, s64 offset) {
    if (!handle) return 0;
    IsoFileHandle *h = (IsoFileHandle*) handle;
    return (u64) setPosFile(h->fileState, whence, (u32) offset);
}

bool Iso9660::Close(void *handle) {
    if (!handle) return false;
    IsoFileHandle *h = (IsoFileHandle*) handle;
    if (h->fileState) delete h->fileState;
    delete h;
    return true;
}

bool Iso9660::Create(const char *path) { (void) path; return false; }
bool Iso9660::Mkdir (const char *path) { (void) path; return false; }
bool Iso9660::Delete(const char *path) { (void) path; return false; }

bool Iso9660::Rename(const char *oldPath, const char *newPath) {
    (void) oldPath; (void) newPath;
    return false;
}

void* Iso9660::OpenDir(const char *path, FileEntry *outInfo) {
    DirOpenIso9660 *dirState = 0;
    FileEntry fi = {};
    if (pathTable.find(path, ISO_OPEN_DIR, &dirState, 0, &fi) != 0) return 0;
    IsoDirHandle *h = new IsoDirHandle;
    h->dirState    = dirState;
    h->initialState = *dirState;   //snapshot para rewind
    h->info        = fi;
    if (outInfo) *outInfo = fi;
    return h;
}

bool Iso9660::ReadDir(void *dirHandle, FileEntry *out) {
    if (!dirHandle) return false;
    IsoDirHandle *h = (IsoDirHandle*) dirHandle;
    FileEntry fi = {};
    bool ok = (directory.readNext(h->dirState, &fi) == 0);
    if (ok && out) *out = fi;
    return ok;
}

bool Iso9660::RewindDir(void *dirHandle) {
    if (!dirHandle) return false;
    IsoDirHandle *h = (IsoDirHandle*) dirHandle;
    if (!h->dirState) return false;
    *h->dirState = h->initialState;
    return true;
}

bool Iso9660::CloseDir(void *dirHandle) {
    if (!dirHandle) return false;
    IsoDirHandle *h = (IsoDirHandle*) dirHandle;
    if (h->dirState) delete h->dirState;
    delete h;
    return true;
}

bool Iso9660::GetInfo(const char *path, FileEntry *out) {
    FileEntry fi = {};
    if (pathTable.find(path, ISO_CHECK, 0, 0, &fi) == 0) {
        if (out) *out = fi;
        return true;
    }
    return false;
}

VolumeInfo* Iso9660::GetInfoVolume() {
    return &vol.infoMedia;
}

int Iso9660::readFile(FileOpenIso9660 *state, char *abuffer, u32 asize) {
    if (state->ptrCurFile >= state->fileSize) return 0;
    u32 size = asize;
    u32 i    = 0;
    u32 j    = state->currentByteLBA;
    if (state->ptrCurFile + asize > state->fileSize) size = state->fileSize - state->ptrCurFile;
    vol.readBlock(state->locationFileLBA + state->currentLBA, readBuf, 1);

    while (i < size) {
        abuffer[i] = readBuf[j];
        j++;
        i++;
        if (j == vol.blockSize()) {
            j = 0;
            state->currentLBA++;
            vol.readBlock(state->locationFileLBA + state->currentLBA, readBuf, 1);
        }
    }
    state->ptrCurFile += size;
    state->currentLBA  = j;
    return size;
}

u32 Iso9660::setPosFile(FileOpenIso9660 *state, int whence, u32 offset) {
    u32 pos;
    if      (whence == 0) pos = offset;
    else if (whence == 1) pos = state->ptrCurFile + offset;
    else                  pos = state->fileSize   + offset;
    if (pos > state->fileSize)    pos = state->fileSize;
    if (pos == state->ptrCurFile) return 0;
    state->currentLBA     = pos / vol.blockSize();
    state->ptrCurFile     = pos;
    state->currentByteLBA = pos % vol.blockSize();
    return 0;
}
