#include "FatDirectory.h"
//#include "../../../contracts/filesystem/IFileSystem.h"   // → fs/fat/
#include "../../contracts/filesystem/IFileSystem.h"
//#include "../../../libs/string/kstring.h"   // → fs/fat/
#include "../../libs/string/kstring.h"

static KString string;

FatDirectory::FatDirectory(FatVolume *v, FatTable *t, FatAllocator *a)
    : vol(v), table(t), alloc(a), timeProvider(0) {}

// ─── Public API ────────────────────────────────────────────────────────────────

int FatDirectory::openPath(const char *path, int mode,
                            FileEntry *outInfo,
                            FileOpen **outFile,
                            DirOpen  **outDir)
{
    char gname[256];
    int len = string.strLenght(path);
    if (len == 0) {
        if (mode == FD_FILE) return FS_FILE_NOT_FOUND;
        DirOpen *d = new DirOpen;
        initRoot(d);
        if (outDir)  *outDir  = d; else delete d;
        if (outFile) *outFile = 0;
        if (outInfo) {
            outInfo->name[0] = 0;
            outInfo->typeFile = ATTRK_DIRECTORY;
            outInfo->fileSize = 0;
            outInfo->handle   = table->clusterToSector(vol->info.rootCluster);
        }
        return 0;
    }

    u32 curCluster = vol->info.rootCluster;
    int err = 0, ptr = 0;
    for (int i = 0; i <= len; i++) {
        if (path[i] != '/' && i != len) {
            gname[ptr++] = path[i];
            if (ptr >= 255) return FS_NAME_TOO_LONG;
        } else {
            gname[ptr] = 0;
            if ((err = isValidName(gname))) return err;
            bool last = (i == len);
            err = findEntry(&curCluster, gname, last, mode,
                            outInfo, outFile, outDir);
            if (err) return err;
            ptr = 0;
        }
    }

    if (outInfo) {
        if (mode == FD_FILE && outInfo->typeFile != ATTRK_ARCHIVE)    return FS_FILE_NOT_FOUND;
        if (mode == FD_DIR  && outInfo->typeFile != ATTRK_DIRECTORY)  return FS_FILE_NOT_FOUND;
    }
    return 0;
}

//Iteracion por cluster: idx es indice global dentro del cluster (0..maxEPD-1
//con maxEPD = sectorsPerCluster * bytesPerSector / 32). Al llegar a maxEPD
//saltamos al siguiente cluster de la chain FAT.
bool FatDirectory::readNext(DirOpen *dir, FileEntry *out) {
    char *gbuf = new char[FAT_CLUSTER_BUF_SIZE];
    char ename[256];
    int   maxEPD  = (int)(vol->info.bytesPerSector * vol->info.sectorsPerCluster) / 32;
    int   idx     = dir->indexFile;
    u32   chain   = dir->clusterChain;
    u32   entry   = dir->phisicalEntryFat;

    for (int i = 0; i < 255; i++) ename[i] = 0;

    if (idx < maxEPD) vol->readCluster(entry, gbuf);

    DirFat32    *dirFat = (DirFat32*)    gbuf;
    DirLFNFat32 *dirLFN = (DirLFNFat32*) gbuf;

    if (idx == 0 && dirFat[0].attrib == ATTR_VOLUME_ID) idx = 1;

    while (1) {
        if (idx == maxEPD) {
            u32 next = table->nextChainDir(&chain);
            if (!next) { delete[] gbuf; return false; }
            entry = next;
            vol->readCluster(entry, gbuf);
            idx = 0;
        }

        if (dirFat[idx].name[0] == 0x00) { delete[] gbuf; return false; }
        if (dirFat[idx].name[0] == 0xE5) { idx++; continue; }

        if (dirFat[idx].attrib == ATTR_DIRECTORY || dirFat[idx].attrib == ATTR_ARCHIVE) {
            readSFN(&dirFat[idx], ename);
        } else if (dirFat[idx].attrib == ATTR_LONG_FILE_NAME) {
            int sizeLFN = dirFat[idx].name[0] - 0x40;
            if (sizeLFN < 1 || sizeLFN > 20) { delete[] gbuf; return false; }
            if (idx + sizeLFN >= maxEPD) {
                int part = maxEPD - idx;
                extractLFN(idx, part, sizeLFN, dirLFN, ename);
                u32 next = table->nextChainDir(&chain);
                if (!next) { delete[] gbuf; return false; }
                entry = next;
                vol->readCluster(entry, gbuf);
                idx = sizeLFN - part;
                extractLFN(0, idx, 0, dirLFN, ename);
            } else {
                extractLFN(idx, sizeLFN, 0, dirLFN, ename);
                idx += sizeLFN;
            }
        } else {
            idx++;
            continue;
        }

        // entrada válida encontrada
        dir->indexFile       = idx + 1;
        dir->clusterChain    = chain;
        dir->phisicalEntryFat = entry;
        dir->sectorCount     = 0;   // obsoleto — offset intra-cluster ya no existe

        if (out) {
            u32 cl = (u32)dirFat[idx].fstClusLO | ((u32)dirFat[idx].fstClusHI << 16);
            if (cl == 0) cl = 2;
            string.strCopy(out->name, ename, string.strLenght(ename));
            out->handle   = table->clusterToSector(cl);
            out->typeFile = (dirFat[idx].attrib & ATTR_DIRECTORY) ? ATTRK_DIRECTORY : ATTRK_ARCHIVE;
            out->fileSize = dirFat[idx].fileSize;
        }
        delete[] gbuf;
        return true;
    }
}

int FatDirectory::create(const char *path, int attrType) {
    char gname[256];
    char shortName[12];
    char *gbuf = new char[FAT_CLUSTER_BUF_SIZE];
    u32 entryDir = vol->info.dataStart;
    u32 parentCluster = vol->info.rootCluster;

    // Reutilizamos openPath para navegar el padre: parseamos el path para
    // separar padre/nombre. Buscamos la última '/'.
    int len = string.strLenght(path);
    int lastSlash = -1;
    for (int i = len - 1; i >= 0; i--)
        if (path[i] == '/') { lastSlash = i; break; }

    if (lastSlash >= 0) {
        // Hay directorio padre — navegarlo
        char parentPath[256];
        for (int i = 0; i < lastSlash; i++) parentPath[i] = path[i];
        parentPath[lastSlash] = 0;
        for (int i = 0; path[lastSlash + 1 + i]; i++)
            gname[i] = path[lastSlash + 1 + i],
            gname[i + 1] = 0;

        FileEntry  pInfo;
        DirOpen  *pDir = 0;
        if (openPath(parentPath, FD_DIR, &pInfo, 0, &pDir) != 0) { delete[] gbuf; return FS_FILE_NOT_FOUND; }
        entryDir      = pDir->phisicalEntryFat;
        parentCluster = pDir->entryFat;
        delete pDir;
    } else {
        // Sin padre — nombre es el path completo
        for (int i = 0; path[i]; i++) gname[i] = path[i], gname[i + 1] = 0;
    }

    // Verificar que el nombre ya no existe (como archivo o directorio)
    {
        u32 tmp = parentCluster;
        FileEntry tmpInfo;
        FileOpen *tf = 0; DirOpen *td = 0;
        if (findEntry(&tmp, gname, false, FD_FILE, &tmpInfo, &tf, &td) == 0)
            { delete[] gbuf; return FS_FILE_EXISTS; }
        tmp = parentCluster; tf = 0; td = 0;
        if (findEntry(&tmp, gname, false, FD_DIR,  &tmpInfo, &tf, &td) == 0)
            { delete[] gbuf; return FS_FILE_EXISTS; }
    }

    if (int err = isValidName(gname)) { delete[] gbuf; return err; }

    int parts = (string.strLenght(gname) + 12) / 13;
    int indexEntry = 0;
    u32 beforeEntry = 0;
    if (int err = getFreeSlots(parts, parentCluster, &beforeEntry, &indexEntry, &entryDir))
        { delete[] gbuf; return err; }

    toShort(gname, shortName);
    vol->readCluster(entryDir, gbuf);

    DirLFNFat32 *dirLFN = (DirLFNFat32*) gbuf;
    DirFat32    *dirFat  = (DirFat32*)    gbuf;
    int          maxEPD  = (int)(vol->info.bytesPerSector * vol->info.sectorsPerCluster) / 32;

    u32 newCluster = 0;
    if (attrType == ATTR_DIRECTORY) {
        newCluster = alloc->alloc(END_CHAIN_F);
        if (!newCluster) { delete[] gbuf; return FAT_FAT_ENTRY_FULL; }
    }

    u8 sum = checkSum(shortName);
    for (int d = 0; d <= parts; d++) {
        int index = indexEntry - d;
        if (d == 0) {
            string.strCopy((char*) dirFat[index].name, shortName, sizeof(dirFat[index].name));
            setAttrib(&dirFat[index], newCluster, attrType);
        } else {
            toLarge(gname, &dirLFN[index], d - 1);
            int ord = (d == parts) ? (0x40 | parts) : d;
            setAttribLFN(&dirLFN[index], ord, sum);
        }
        if (index == 0 && d < parts) {
            //Cruzamos al cluster anterior: persistimos el actual, retrocedemos
            //y recargamos, indexeando al final del cluster anterior.
            vol->writeCluster(entryDir, gbuf);
            if (beforeEntry != 0) entryDir = beforeEntry;
            entryDir   -= vol->info.sectorsPerCluster;
            indexEntry  = maxEPD + d;
            vol->readCluster(entryDir, gbuf);
        }
    }
    vol->writeCluster(entryDir, gbuf);

    if (attrType == ATTR_DIRECTORY) makeSubDir(newCluster, parentCluster);
    delete[] gbuf;
    return 0;
}

void FatDirectory::getRoot(FileEntry *out) {
    //Fase 2.5l: scratch local, ya no hay alloc->buf.
    char buf[512];
    vol->readSector(vol->info.dataStart, buf);
    DirFat32 *d = (DirFat32*) buf;
    if (d[0].attrib == ATTR_VOLUME_ID)
        string.strCopy(out->name, (char*) d[0].name, sizeof(d[0].name));
    out->handle   = vol->info.dataStart;
    out->typeFile = ATTR_VOLUME_ID;
}

// ─── Private helpers ──────────────────────────────────────────────────────────

int FatDirectory::findEntry(u32 *cluster, char *name, bool create, int mode,
                             FileEntry *outInfo, FileOpen **outFile, DirOpen **outDir)
{
    char *gbuf = new char[FAT_CLUSTER_BUF_SIZE];
    char ename[256];
    int  maxEPD  = (int)(vol->info.bytesPerSector * vol->info.sectorsPerCluster) / 32;
    int  idx = 0;
    u32  chain   = *cluster;
    u32  entry   = table->clusterToSector(chain);

    for (int i = 0; i < 255; i++) ename[i] = 0;

    vol->readCluster(entry, gbuf);

    DirFat32    *dirFat = (DirFat32*)    gbuf;
    DirLFNFat32 *dirLFN = (DirLFNFat32*) gbuf;

    if (idx == 0 && dirFat[0].attrib == ATTR_VOLUME_ID) idx = 1;

    while (1) {
        if (idx == maxEPD) {
            entry = table->nextChainDir(&chain);
            if (!entry) { delete[] gbuf; return FS_FILE_NOT_FOUND; }
            vol->readCluster(entry, gbuf);
            idx = 0;
        }

        if (dirFat[idx].name[0] == 0x00) { delete[] gbuf; return FS_FILE_NOT_FOUND; }
        if (dirFat[idx].name[0] == 0xE5) { idx++; continue; }

        if (dirFat[idx].attrib == ATTR_DIRECTORY || dirFat[idx].attrib == ATTR_ARCHIVE) {
            readSFN(&dirFat[idx], ename);
        } else if (dirFat[idx].attrib == ATTR_LONG_FILE_NAME) {
            int sizeLFN = dirFat[idx].name[0] - 0x40;
            if (sizeLFN < 1 || sizeLFN > 20) { delete[] gbuf; return FAT_LFN_ENTRY_INVALID; }
            if (idx + sizeLFN >= maxEPD) {
                int part = maxEPD - idx;
                extractLFN(idx, part, sizeLFN, dirLFN, ename);
                entry = table->nextChainDir(&chain);
                if (!entry) { delete[] gbuf; return FAT_LFN_ENTRY_INVALID; }
                vol->readCluster(entry, gbuf);
                idx = sizeLFN - part;
                extractLFN(0, idx, 0, dirLFN, ename);
            } else {
                extractLFN(idx, sizeLFN, 0, dirLFN, ename);
                idx += sizeLFN;
            }
        } else {
            idx++;
            continue;
        }

        if (string.strCmp(name, ename, string.strLenght(ename) + 1) == 0) {
            u32 cl = (u32)dirFat[idx].fstClusLO | ((u32)dirFat[idx].fstClusHI << 16);
            if (cl == 0) cl = vol->info.rootCluster;
            buildHandle(&dirFat[idx], name, create, mode, outInfo, outFile, outDir);
            if (create && mode == FD_FILE && *outFile) {
                (*outFile)->fileHead.index            = idx;      // global dentro del cluster
                (*outFile)->fileHead.phisicalEntryFat = entry;    // primer sector del cluster
                (*outFile)->fileHead.sectorCount      = 0;        // obsoleto
            }
            *cluster = cl;
            delete[] gbuf;
            return 0;
        }
        idx++;
    }
}

u32 FatDirectory::buildHandle(DirFat32 *e, const char *name, bool create, int mode,
                               FileEntry *out, FileOpen **outFile, DirOpen **outDir)
{
    u32 cl = (u32)e->fstClusLO | ((u32)e->fstClusHI << 16);
    if (cl == 0) cl = 2;
    u32 phys = table->clusterToSector(cl);

    if (!create) return phys;

    if (out) {
        string.strCopy(out->name, name, string.strLenght(name));
        out->handle   = phys;
        out->typeFile = (e->attrib & ATTR_DIRECTORY) ? ATTRK_DIRECTORY : ATTRK_ARCHIVE;
        out->fileSize = e->fileSize;
    }

    if (mode == FD_FILE && outFile) {
        FileOpen *f = new FileOpen;
        f->fileBody.entryFat         = cl;
        f->fileBody.phisicalEntryFat = phys;
        f->fileBody.clusterChain     = cl;
        f->fileBody.ptrCurFile       = 0;
        f->fileBody.sectorCount      = 0;
        f->fileBody.indexFile        = 0;
        f->fileSize                  = e->fileSize;
        f->fileHead.index            = 0;
        f->fileHead.phisicalEntryFat = 0;
        f->fileHead.sectorCount      = 0;
        *outFile = f;
        if (outDir) *outDir = 0;
    } else if (mode == FD_DIR && outDir) {
        DirOpen *d = new DirOpen;
        d->entryFat          = cl;
        d->phisicalEntryFat  = phys;
        d->indexFile         = 0;
        d->entryNextFile     = 0;
        d->sectorCount       = 0;
        d->clusterChain      = cl;
        d->flags             = 0;
        *outDir = d;
        if (outFile) *outFile = 0;
    }
    return phys;
}

int FatDirectory::getFreeSlots(int parts, u32 dirCluster,
                                u32 *beforeEntry, int *indexEntry, u32 *entryDir)
{
    char *gbuf = new char[FAT_CLUSTER_BUF_SIZE];
    vol->readCluster(*entryDir, gbuf);
    DirFat32 *df = (DirFat32*) gbuf;
    int maxEPD   = (int)(vol->info.bytesPerSector * vol->info.sectorsPerCluster) / 32;
    int free     = 0, idx = 0;
    u32 chain    = dirCluster;

    while (1) {
        if (df[idx].name[0] == 0x00 || df[idx].name[0] == 0xE5)
            free++;
        else {
            free = 0;
            *beforeEntry = 0;
        }
        if (free > parts) {
            *indexEntry = idx;
            delete[] gbuf;
            return 0;
        }
        idx++;
        if (idx == maxEPD) {
            idx = 0;
            //Cluster consumido: si no hay siguiente en la chain, extend crea uno.
            *beforeEntry = *entryDir;
            *entryDir    = alloc->extend(&chain);
            if (!*entryDir) { delete[] gbuf; return FAT_FAT_ENTRY_FULL; }
            vol->readCluster(*entryDir, gbuf);
        }
    }
}

int FatDirectory::extractLFN(int idx, int size, int off, DirLFNFat32 *d, char *out) {
    int offset = (off == 0) ? size : off;
    for (int j = 0; j < size; j++) {
        int base = (offset - j - 1) * 13;
        int k = 0, pos = base;
        while (k < 31) {
            out[pos] = d[idx + j].ldirName1[k];
            pos++;
            if (k == 8)  k = 11;
            if (k == 23) k = 25;
            k += 2;
        }
    }
    return 0;
}

void FatDirectory::readSFN(DirFat32 *e, char *out) {
    char *sfn = (char*) e->name;
    int p = 0;
    for (int k = 0; k < 8 && sfn[k] != ' '; k++) {
        char c = sfn[k];
        if (c >= 'A' && c <= 'Z') c += 32;
        out[p++] = c;
    }
    if (sfn[8] != ' ') {
        out[p++] = '.';
        for (int k = 8; k < 11 && sfn[k] != ' '; k++) {
            char c = sfn[k];
            if (c >= 'A' && c <= 'Z') c += 32;
            out[p++] = c;
        }
    }
    out[p] = 0;
}

int FatDirectory::toShort(char *large, char *out11) {
    int sz = string.strLenght(large);
    int mx;
    if (sz > 8) {
        mx = 6;
        out11[6] = '~'; out11[7] = '0';
        out11[8] = ' '; out11[9] = ' '; out11[10] = ' ';
    } else {
        mx = sz;
        for (int i = mx; i < 11; i++) out11[i] = ' ';
    }
    for (int i = 0; i < mx; i++) {
        if (large[i] >= 'a' && large[i] <= 'z')     out11[i] = large[i] - 0x20;
        else if (large[i] == ' ')                    out11[i] = '_';
        else                                         out11[i] = large[i];
    }
    return 0;
}

int FatDirectory::toLarge(char *name, DirLFNFat32 *ent, int offset) {
    int sz = string.strLenght(name);
    int k  = 0;
    for (int i = 0; i < 13; i++) {
        int pos = i + offset * 13;
        u8 lo, hi;
        if      (pos < sz)  { lo = (u8)name[pos]; hi = 0x00; }
        else if (pos == sz) { lo = 0x00;           hi = 0x00; }
        else                { lo = 0xFF;           hi = 0xFF; }
        ent->ldirName1[k]   = lo;
        ent->ldirName1[k+1] = hi;
        if (k == 8)  k = 11;
        if (k == 23) k = 25;
        k += 2;
    }
    return 0;
}

u8 FatDirectory::checkSum(char *n11) {
    u8 s = 0;
    for (int i = 0; i < 11; i++) s = (s >> 1) + (s << 7) + n11[i];
    return s;
}

int FatDirectory::isValidChar(char c) {
    char ok[18] = {'!','#','$','%','&','\'','(',')' ,'-','@','^','_','`','{','}','~',' ','.'};
    for (int j = 0; j < 18; j++) if (c == ok[j]) return 1;
    return 0;
}

int FatDirectory::isValidName(char *name) {
    int sz = string.strLenght(name);
    if (sz > 255) return FS_NAME_TOO_LONG;
    for (int i = 0; i < sz; i++) {
        char c = name[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || isValidChar(c)) continue;
        return FS_INVALID_NAME;
    }
    return 0;
}

u16 FatDirectory::getTime() {
    if (!timeProvider) return 0;
    FileTimestamp ts = timeProvider->now();
    return (ts.second / 2) | (ts.minute << 5) | (ts.hour << 11);
}

u16 FatDirectory::getDate() {
    if (!timeProvider) return 0;
    FileTimestamp ts = timeProvider->now();
    return ts.day | (ts.month << 5) | ((ts.year - 1980) << 9);
}

void FatDirectory::setAttrib(DirFat32 *e, u32 cluster, int type) {
    e->fileSize     = 0;
    e->attrib       = type;
    e->fstClusLO    = cluster;
    e->fstClusHI    = cluster >> 16;
    e->wrtDate      = getDate();
    e->wrtTime      = getTime();
    e->crtDate      = e->wrtDate;
    e->crtTime      = e->wrtTime;
    e->crtTimeTenth = 1;
    e->lstAccDate   = getDate();
}

void FatDirectory::setAttribLFN(DirLFNFat32 *e, int ord, u8 sum) {
    e->ldirOrd           = ord;
    e->ldirFirstClusterL = 0;
    e->ldirType          = 0;
    e->ldirAttrib        = ATTR_LONG_FILE_NAME;
    e->ldirCheckSum      = sum;
}

void FatDirectory::makeSubDir(u32 newCl, u32 parentCl) {
    //Fase 2.5l: FatAllocator ya no expone buf compartido. clearCluster deja
    //el cluster con ceros en disco; nosotros armamos aparte el sector con
    //las entradas `.` y `..` y lo escribimos encima.
    u32 sec = alloc->clearCluster(newCl);
    char buf[512] = {0};
    DirFat32 *df = (DirFat32*) buf;

    df[0].name[0] = '.';
    for (int i = 1; i < 11; i++) df[0].name[i] = ' ';

    df[1].name[0] = '.'; df[1].name[1] = '.';
    for (int i = 2; i < 11; i++) df[1].name[i] = ' ';

    setAttrib(&df[0], newCl,    ATTR_DIRECTORY);
    setAttrib(&df[1], parentCl, ATTR_DIRECTORY);
    vol->writeSector(sec, buf);
}

void FatDirectory::initRoot(DirOpen *d) {
    d->entryFat         = vol->info.rootCluster;
    d->phisicalEntryFat = vol->info.dataStart;
    d->indexFile        = 0;
    d->entryNextFile    = 0;
    d->sectorCount      = 0;
    d->clusterChain     = vol->info.rootCluster;
    d->flags            = 0;
}
