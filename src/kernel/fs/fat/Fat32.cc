/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#include "Fat32.h"
#include "../../core/memory/KernelMemoryManager.h"
#include "../../core/memory/KernelPagePool.h"

// ─── Handle types (private to this TU) ───────────────────────────────────────
namespace {

struct FatHandle {
    FileOpen *fileState;   // ownership; allocated by directory.openPath
    FileEntry  info;
};

struct FatDirHandle {
    DirOpen *dirState;         // ownership; allocated by directory.openPath
    DirOpen  initialState;     // snapshot para RewindDir (resetea cursor sin reabrir)
    FileEntry info;
};

// ─── File I/O helpers ─────────────────────────────────────────────────────────

static u32 doReadFile(FatVolume &vol, FatTable &table, FileOpen *f,
                      char *buf, u32 size)
{
    if (f->fileBody.ptrCurFile >= f->fileSize) return 0;
    u32 sizeBuff   = vol.info.bytesPerSector * vol.info.sectorsPerCluster;

    //Buffer local per-call (Fase 2.5h). El anterior vol.ioBuf era compartido
    //en toda la FatVolume: dos readFile concurrentes se pisaban el cluster
    //leido → ELF magic corrupto.
    char *localBuf = new char[sizeBuff];
    if (!localBuf) return 0;

    u32 entryFat   = f->fileBody.phisicalEntryFat;
    u32 readSector = f->fileBody.sectorCount;
    u32 nextChain  = f->fileBody.clusterChain;
    u32 j          = f->fileBody.indexFile, i = 0;

    if (j != 0) vol.readCluster(entryFat, localBuf);
    while (i < size) {
        if (j == 0) {
            if (readSector != 0) {
                entryFat = table.nextChainDir(&nextChain);
                readSector = 0;
            }
            vol.readCluster(entryFat, localBuf);
        }
        buf[i++] = localBuf[j++];
        if (j == sizeBuff) { j = 0; readSector = vol.info.sectorsPerCluster; }
    }
    f->fileBody.clusterChain     = nextChain;
    f->fileBody.phisicalEntryFat = entryFat;
    f->fileBody.sectorCount      = readSector;
    f->fileBody.indexFile        = j;
    if (f->fileBody.ptrCurFile + size > f->fileSize)
        size = f->fileSize - f->fileBody.ptrCurFile;
    f->fileBody.ptrCurFile += size;

    delete[] localBuf;
    return size;
}

static void doGrowFile(FatVolume &vol, FatTable &table, FatAllocator &alloc,
                       FileOpen *f, u32 extra, u16 wtime, u16 wdate)
{
    u32 sizeBuff = vol.info.bytesPerSector * vol.info.sectorsPerCluster;
    char *localBuf = new char[sizeBuff];   //ver comentario en doReadFile
    if (!localBuf) return;

    u32 idx      = f->fileHead.index;
    u32 entryFat = f->fileHead.phisicalEntryFat;
    vol.readCluster(entryFat, localBuf);
    DirFat32 *df = (DirFat32*) localBuf;
    u32 init = (u32)df[idx].fstClusLO | ((u32)df[idx].fstClusHI << 16);
    if (init == 0) {
        u32 newCl = alloc.alloc(END_CHAIN_F);
        df[idx].fstClusHI = u16(newCl >> 16);
        df[idx].fstClusLO = u16(newCl);
        f->fileBody.phisicalEntryFat = table.clusterToSector(newCl);
        f->fileBody.clusterChain     = newCl;
        f->fileBody.entryFat         = newCl;
    }
    df[idx].fileSize += extra;
    f->fileSize      += extra;
    df[idx].wrtTime   = wtime;
    df[idx].wrtDate   = wdate;
    vol.writeCluster(entryFat, localBuf);

    delete[] localBuf;
}

static u32 doWriteFile(FatVolume &vol, FatTable &table, FatAllocator &alloc,
                       FileOpen *f, const char *buf, u32 size, u16 wtime, u16 wdate)
{
    if (f->fileHead.phisicalEntryFat == 0) return 0;
    if (f->fileBody.ptrCurFile + size > f->fileSize)
        doGrowFile(vol, table, alloc, f, size, wtime, wdate);
    u32 sizeBuff   = vol.info.bytesPerSector * vol.info.sectorsPerCluster;

    char *localBuf = new char[sizeBuff];   //ver comentario en doReadFile
    if (!localBuf) return 0;

    u32 readSector = f->fileBody.sectorCount;
    u32 nextChain  = f->fileBody.clusterChain;
    u32 entryFat   = f->fileBody.phisicalEntryFat;
    u32 j = f->fileBody.indexFile, i = 0;

    if (j != 0) vol.readCluster(entryFat, localBuf);
    while (i < size) {
        if (j == 0) {
            if (readSector != 0) {
                entryFat = table.nextChainDir(&nextChain);
                readSector = 0;
                if (!entryFat) entryFat = alloc.extend(&nextChain);
            }
            if (size - i < sizeBuff)
                vol.readCluster(entryFat, localBuf);
        }
        localBuf[j++] = buf[i++];
        if (j == sizeBuff) {
            j = 0;
            vol.writeCluster(entryFat, localBuf);
            readSector = vol.info.sectorsPerCluster;
        }
    }
    if (j != 0) vol.writeCluster(entryFat, localBuf);
    f->fileBody.clusterChain     = nextChain;
    f->fileBody.ptrCurFile      += size;
    f->fileBody.phisicalEntryFat = entryFat;
    f->fileBody.sectorCount      = readSector;
    f->fileBody.indexFile        = j;

    delete[] localBuf;
    return size;
}

// apos matches original int parameter; caller casts s64 offset to u32 then int.
static u32 doSeekFile(FatVolume &vol, FatTable &table, FileOpen *f,
                      int whence, int apos)
{
    //sizeBuff = tamano de cluster. Cluster count = pos/sizeBuff.
    u32 sizeBuff = vol.info.bytesPerSector * vol.info.sectorsPerCluster;
    u32 nextChain, entryFat, pos = 0, sectorCount = 0, j = 0;

    if (whence == 1) { // SEEK_CUR
        if ((int)(f->fileBody.ptrCurFile + apos) > (int)f->fileSize) return 0;
        if ((int)(f->fileBody.ptrCurFile + apos) < 0)                return 0;
        if (apos < 0) {
            nextChain  = f->fileBody.entryFat;
            entryFat   = table.clusterToSector(f->fileBody.entryFat);
            apos       = (int)(f->fileBody.ptrCurFile) + apos;
            f->fileBody.ptrCurFile = 0;
        } else {
            pos         = f->fileBody.ptrCurFile;
            sectorCount = f->fileBody.sectorCount;
            nextChain   = f->fileBody.clusterChain;
            entryFat    = f->fileBody.phisicalEntryFat;
        }
    } else if (whence == 0) { // SEEK_SET
        if ((u32)apos > f->fileSize) return 0;
        nextChain  = f->fileBody.entryFat;
        entryFat   = table.clusterToSector(f->fileBody.entryFat);
        f->fileBody.ptrCurFile = 0;
    } else { // SEEK_END — normalizar a SEEK_SET(fileSize + apos)
        //Antes: dejaba ptrCurFile intacto, +=apos era +=0 → retornaba 0
        //incluso para archivos con contenido. Ahora resetea la traversal
        //al inicio del fichero y trata apos como absoluto (fileSize + apos).
        int abs = (int) f->fileSize + apos;
        if (abs < 0)                    return 0;
        if ((u32) abs > f->fileSize)    return 0;
        apos       = abs;
        nextChain  = f->fileBody.entryFat;
        entryFat   = table.clusterToSector(f->fileBody.entryFat);
        f->fileBody.ptrCurFile = 0;
        //pos y sectorCount se quedan en 0 (init de la funcion) — la logica
        //comun de abajo (pos += apos; sectorCount += pos/sizeBuff; ...) hace
        //el trabajo real, identico a lo que ya hace SEEK_SET.
    }

    pos += (u32)apos;
    u32 clusterCount = pos / sizeBuff;                   // clusters completos que hay que saltar
    u32 index        = pos % sizeBuff;                   // offset dentro del cluster destino
    //readSector queda a 0: nueva semantica —el buffer se recarga por cluster,
    //no por sector— hasta que consumamos el cluster entero (readSector = sectorsPerCluster).
    u32 readSector   = 0;
    sectorCount += clusterCount * vol.info.sectorsPerCluster;
    (void) sectorCount;   // ya no se usa para direccionamiento

    while (j < clusterCount) {
        entryFat = table.nextChainDir(&nextChain);
        if (!entryFat) return 0;
        j++;
    }
    f->fileBody.clusterChain     = nextChain;
    f->fileBody.ptrCurFile      += (u32)apos;
    f->fileBody.phisicalEntryFat = entryFat;
    f->fileBody.sectorCount      = readSector;
    f->fileBody.indexFile        = index;
    return f->fileBody.ptrCurFile;
}

} // namespace

// ─── Fat32 ──────────────────────────────────────────────────────────────────

Fat32::Fat32(IPartitionBlock *p, IKernelServices *s)
    : services(s),
      pool(kernelMemory->createPool(FAT_MAX_CLUSTER_PAGES)),
      vol(p, pool), table(&vol), alloc(&vol, &table),
      directory(&vol, &table, &alloc)
{
    if (services)
        directory.setProvider(services->clock());
}

void* Fat32::Open(const char *path, u32 flags, FileEntry *outInfo) {
    (void) flags;
    FileEntry  info  = {};
    FileOpen *file  = 0;
    if (directory.openPath(path, FD_FILE, &info, &file, 0) != 0) return 0;
    FatHandle *h = new FatHandle;
    h->fileState = file;
    h->info      = info;
    if (outInfo) *outInfo = info;
    return h;
}

u64 Fat32::Read(void *handle, void *buffer, u64 size) {
    if (!handle) return 0;
    FatHandle *h = (FatHandle*) handle;
    return (u64) doReadFile(vol, table, h->fileState, (char*) buffer, (u32) size);
}

u64 Fat32::Write(void *handle, const void *buffer, u64 size) {
    if (!handle) return 0;
    FatHandle *h = (FatHandle*) handle;
    u16 wtime = 0, wdate = 0;
    if (services) {
        FileTimestamp ts = services->clock()->now();
        wtime = (ts.second / 2) | (ts.minute << 5) | (ts.hour  << 11);
        wdate =  ts.day         | (ts.month  << 5) | ((ts.year - 1980) << 9);
    }
    return (u64) doWriteFile(vol, table, alloc, h->fileState,
                             (const char*) buffer, (u32) size, wtime, wdate);
}

u64 Fat32::Seek(void *handle, int whence, s64 offset) {
    if (!handle) return 0;
    FatHandle *h = (FatHandle*) handle;
    return (u64) doSeekFile(vol, table, h->fileState, whence, (int)(u32) offset);
}

bool Fat32::Close(void *handle) {
    if (!handle) return false;
    FatHandle *h = (FatHandle*) handle;
    if (h->fileState) delete h->fileState;
    delete h;
    return true;
}

bool Fat32::Create(const char *path) { return directory.create(path, ATTR_ARCHIVE)   == 0; }
bool Fat32::Mkdir (const char *path) { return directory.create(path, ATTR_DIRECTORY) == 0; }

bool Fat32::Delete(const char *path) { (void) path; return false; }
bool Fat32::Rename(const char *a, const char *b) { (void) a; (void) b; return false; }

void* Fat32::OpenDir(const char *path, FileEntry *outInfo) {
    FileEntry info = {};
    DirOpen *dir  = 0;
    if (directory.openPath(path, FD_DIR, &info, 0, &dir) != 0) return 0;
    FatDirHandle *h = new FatDirHandle;
    h->dirState    = dir;
    h->initialState = *dir;     //snapshot para rewind
    h->info        = info;
    if (outInfo) *outInfo = info;
    return h;
}

bool Fat32::ReadDir(void *dirHandle, FileEntry *out) {
    if (!dirHandle) return false;
    FatDirHandle *h = (FatDirHandle*) dirHandle;
    return directory.readNext(h->dirState, out);
}

bool Fat32::RewindDir(void *dirHandle) {
    if (!dirHandle) return false;
    FatDirHandle *h = (FatDirHandle*) dirHandle;
    if (!h->dirState) return false;
    *h->dirState = h->initialState;   //restaura cursor al estado post-OpenDir
    return true;
}

bool Fat32::CloseDir(void *dirHandle) {
    if (!dirHandle) return false;
    FatDirHandle *h = (FatDirHandle*) dirHandle;
    if (h->dirState) delete h->dirState;
    delete h;
    return true;
}

bool Fat32::GetInfo(const char *path, FileEntry *out) { (void) path; (void) out; return false; }

VolumeInfo* Fat32::GetInfoVolume() { return &vol.infoMedia; }
