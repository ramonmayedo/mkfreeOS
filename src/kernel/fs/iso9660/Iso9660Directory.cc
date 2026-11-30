#include "Iso9660Directory.h"

Iso9660Directory::Iso9660Directory(Iso9660Volume *v) : vol(v) {}

void Iso9660Directory::initRoot(DirOpenIso9660 *dir) {
    dir->currentLBA        = vol->descriptor.rootDirectory.locationExtentLBAL;
    dir->flags             = ATTRK_DIRECTORY;
    dir->currentIndexEntry = 0;
    dir->indexByteNextFile = 0;
    dir->indexNextFile     = 1;
    dir->dataLenght        = 0;
}

int Iso9660Directory::readNext(DirOpenIso9660 *dir, FileEntry *fi) {
    vol->readBlock(dir->currentLBA, buf, 1);

    if (dir->indexNextFile == 0) {
        if (buf[dir->indexByteNextFile + 33] == 0)
            dir->dataLenght = dir->currentLBA + *(u32*) ((u8*) buf + 10) / vol->blockSize();
        else return ISO_ENTRY_ERROR_DIR0;
    }

    while (1) {
        if (buf[dir->indexByteNextFile] != 0) {
            u32 recLen  = (u8) buf[dir->indexByteNextFile];
            dir->flags  = *(u8*) ((u8*) buf + dir->indexByteNextFile + 25);
            u8 sizeName = *(u8*) ((u8*) buf + dir->indexByteNextFile + 32);
            if ((dir->flags & 0x4) || dir->flags == 0) {
                if (dir->flags & 0x4) sizeName -= 2;
                fi->typeFile = ATTRK_ARCHIVE;
                fi->fileSize = *(u32*) ((u8*) buf + dir->indexByteNextFile + 10);
            } else fi->typeFile = ATTRK_DIRECTORY;
            if      (buf[dir->indexByteNextFile + 33] == 0) { fi->name[0] = '.'; fi->name[1] = 0x0; }
            else if (buf[dir->indexByteNextFile + 33] == 1) { fi->name[0] = '.'; fi->name[1] = '.'; fi->name[2] = 0x0; }
            else string.strCopy(fi->name, (char*) ((u8*) buf + dir->indexByteNextFile + 33), sizeName);
            dir->indexByteNextFile += recLen;
            dir->indexNextFile++;
            return 0;
        } else return 2;

        if (dir->indexByteNextFile >= vol->blockSize()) {
            dir->currentLBA++;
            if (dir->currentLBA >= dir->dataLenght) return 1;
            dir->indexByteNextFile = 0;
            vol->readBlock(dir->currentLBA, buf, 1);
        }
    }
}
