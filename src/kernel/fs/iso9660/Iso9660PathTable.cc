#include "Iso9660PathTable.h"

Iso9660PathTable::Iso9660PathTable(Iso9660Volume *v) : vol(v) {}

int Iso9660PathTable::find(const char *path, int openMode,
                           DirOpenIso9660 **outDir, FileOpenIso9660 **outFile,
                           FileEntry *fi) {
    int len = string.strLenght(path);

    if (len == 0) {
        if (openMode == ISO_OPEN_DIR) {
            if (outDir) {
                *outDir = new DirOpenIso9660;
                (*outDir)->currentLBA        = vol->descriptor.rootDirectory.locationExtentLBAL;
                (*outDir)->flags             = ATTRK_DIRECTORY;
                (*outDir)->currentIndexEntry = 0;
                (*outDir)->indexByteNextFile = 0;
                (*outDir)->indexNextFile     = 1;
                (*outDir)->dataLenght        = 0;
            }
            fi->typeFile = ATTRK_DIRECTORY;
            fi->fileSize = 0;
            return 0;
        }
        return FS_FILE_NOT_FOUND;
    }

    int acceptHandle = 0, error = 0, ptrIndex = 0;
    CahePathSearch cache;
    cache.currentPathTLBA          = 0;
    cache.currentBytePathT         = 0;
    cache.currentIndexEntryPath    = 1;
    cache.currentIndexEntryPathSel = 1;
    cache.locationExtentLBA        = vol->descriptor.rootDirectory.locationExtentLBAL;
    vol->readBlock(vol->descriptor.locationPathTableL, buf, 1);

    for (int i = 0; i <= len; i++) {
        if (path[i] != '/' && i != len) {
            name[ptrIndex] = path[i];
            if (isValidChar(&name[ptrIndex])) return FS_INVALID_NAME;
            ptrIndex++;
            if (ptrIndex == 255) return FS_NAME_TOO_LONG;
        } else {
            name[ptrIndex] = 0x0;
            if (i == len) acceptHandle = 1;
            if ((error = dirExist(name, ptrIndex, &cache, acceptHandle, outDir, outFile, fi)))
                return error;
            ptrIndex = 0;
        }
    }

    if (openMode == ISO_OPEN_FILE && fi->typeFile != ATTRK_ARCHIVE)   return FS_FILE_NOT_FOUND;
    if (openMode == ISO_OPEN_DIR  && fi->typeFile != ATTRK_DIRECTORY) return FS_FILE_NOT_FOUND;
    return 0;
}

int Iso9660PathTable::dirExist(char *filename, u8 size, CahePathSearch *cache,
                                int endFound,
                                DirOpenIso9660 **outDir, FileOpenIso9660 **outFile,
                                FileEntry *fi) {
    while (1) {
        if (buf[cache->currentBytePathT] != 0) {
            cache->sizeName = buf[cache->currentBytePathT];
            u16 parentIdx   = *(u16*) ((u8*) buf + cache->currentBytePathT + 6);
            string.strCopy(fi->name, (char*) (buf + cache->currentBytePathT + 8), cache->sizeName);
            if (cache->sizeName == size && cache->currentIndexEntryPath == parentIdx) {
                if (string.strCmp(fi->name, filename, cache->sizeName) == 0) {
                    cache->locationExtentLBA     = *(u32*) ((u8*) buf + cache->currentBytePathT + 2);
                    cache->currentBytePathT      = cache->currentBytePathT + 8 + cache->sizeName;
                    cache->currentIndexEntryPath = cache->currentIndexEntryPathSel;

                    if (endFound) {
                        if (outDir) {
                            *outDir = new DirOpenIso9660;
                            (*outDir)->currentIndexEntry = 0;
                            (*outDir)->currentLBA        = cache->locationExtentLBA;
                            (*outDir)->indexByteNextFile = 0;
                            (*outDir)->indexNextFile     = 0;
                            (*outDir)->dataLenght        = 0;
                            (*outDir)->flags             = ATTRK_DIRECTORY;
                        }
                        fi->typeFile = ATTRK_DIRECTORY;
                    }
                    return 0;
                }
            }
            cache->currentIndexEntryPathSel++;
            cache->currentBytePathT += 8 + cache->sizeName;
        } else cache->currentBytePathT++;

        if (cache->currentBytePathT >= vol->descriptor.logicBlockSizeL) {
            cache->currentPathTLBA++;
            if (cache->currentPathTLBA >= vol->descriptor.pathTableSizeSector) break;
            cache->currentBytePathT = 0;
            vol->readBlock(vol->descriptor.locationPathTableL + cache->currentPathTLBA, buf, 1);
        }
    }
    return fileExist(filename, size, cache, outFile, fi);
}

int Iso9660PathTable::fileExist(char *filename, u8 size, CahePathSearch *cache,
                                 FileOpenIso9660 **outFile, FileEntry *fi) {
    vol->readBlock(cache->locationExtentLBA, buf, 1);
    cache->currentByteDirRecord = 0;
    cache->currenLocationExtLBA = 0;
    u32 sizeLogicDirRecord      = cache->currenLocationExtLBA;

    if (buf[cache->currentByteDirRecord + 33] == 0) {
        sizeLogicDirRecord += *(u32*) ((u8*) buf + cache->currentByteDirRecord + 10) / vol->descriptor.logicBlockSizeL;
    } else return ISO_ENTRY_ERROR_DIR0;

    while (1) {
        if (buf[cache->currentByteDirRecord] != 0) {
            u32 recLen      = (u8) buf[cache->currentByteDirRecord];
            cache->flags    = *(u8*) ((u8*) buf + cache->currentByteDirRecord + 25);
            cache->sizeName = *(u8*) ((u8*) buf + cache->currentByteDirRecord + 32);
            if (cache->flags & 0x4) cache->sizeName -= 2;
            if (buf[cache->currentByteDirRecord + 33] != 0 && buf[cache->currentByteDirRecord + 33] != 1) {
                string.strCopy(fi->name, (char*) ((u8*) buf + cache->currentByteDirRecord + 33), cache->sizeName);
                if (cache->sizeName == size) {
                    if (string.strCmp(fi->name, filename, cache->sizeName) == 0) {
                        u32 fileLBA  = *(u32*) ((u8*) buf + cache->currentByteDirRecord + 2);
                        u32 fileSize = *(u32*) ((u8*) buf + cache->currentByteDirRecord + 10);
                        if (outFile) {
                            *outFile = new FileOpenIso9660;
                            (*outFile)->locationFileLBA = fileLBA;
                            (*outFile)->ptrCurFile      = 0;
                            (*outFile)->fileSize        = fileSize;
                            (*outFile)->currentByteLBA  = 0;
                            (*outFile)->currentLBA      = 0;
                        }
                        fi->fileSize = fileSize;
                        fi->typeFile = ATTRK_ARCHIVE;
                        return 0;
                    }
                }
            }
            cache->currentByteDirRecord += recLen;
        } else return 2;

        if (cache->currentByteDirRecord >= vol->descriptor.logicBlockSizeL) {
            cache->currenLocationExtLBA++;
            if (cache->currentByteDirRecord >= sizeLogicDirRecord) return 1;
            cache->currentByteDirRecord = 0;
            vol->readBlock(cache->locationExtentLBA, buf, 1);
        }
    }
}

int Iso9660PathTable::isValidChar(char *acar) {
    char format[20] = {'!', '"', '%', '&', '\'', '(', ')', '*', '+', ',', '-', '.', '/', ':', ';', ' ', '<', '>', '?', '_'};
    if (*acar >= 'a' && *acar <= 'z') { *acar -= 0x20; return 0; }
    if ((*acar >= 'A' && *acar <= 'Z') || (*acar >= '0' && *acar <= '9')) return 0;
    for (int j = 0; j < 20; j++)
        if (*acar == format[j]) return 0;
    return 1;
}
