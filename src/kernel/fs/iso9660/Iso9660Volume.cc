#include "Iso9660Volume.h"

Iso9660Volume::Iso9660Volume(IPartitionBlock *p) : partition(p) {
    char pvdBuf[SIZE_BUFFER];
    KString string;
    partition->readBlock(16, 1, pvdBuf);
    PrimaryVolumeDescriptor *pvd = (PrimaryVolumeDescriptor*) pvdBuf;

    string.strCopy(descriptor.volumeStandarId, pvd->volumeStandarId, 5);
    string.strCopy(descriptor.systemId,        pvd->systemId,        32);
    string.strCopy(descriptor.volumeId,        pvd->volumeId,        32);

    string.strCopy(infoMedia.labelOem,    descriptor.volumeStandarId, sizeof(descriptor.volumeStandarId));
    string.strCopy(infoMedia.labelType,   descriptor.systemId,        8);
    string.strCopy(infoMedia.labelVolume, descriptor.volumeId,        8);

    descriptor.volumeSpaceSizeL           = pvd->volumeSpaceSizeL;
    descriptor.volumeSetSizeL             = pvd->volumeSetSizeL;
    descriptor.volumeSequencyNumbreL      = pvd->volumeSequencyNumbreL;
    descriptor.logicBlockSizeL            = pvd->logicBlockSizeL;
    descriptor.pathTableSizeL             = pvd->pathTableSizeL;
    descriptor.locationPathTableL         = pvd->locationPathTableL;
    descriptor.locationOptionalPathTableL = pvd->locationOptionalPathTableL;

    RootDirectoryRecordDescriptor &rd  = descriptor.rootDirectory;
    DirectoryRecord               &src = pvd->dirEntryForRootDir;
    rd.lengthDirectoryRecord         = src.lengthDirectoryRecord;
    rd.extendedAttributeRecordLength = src.extendedAttributeRecordLength;
    rd.locationExtentLBAL            = src.locationExtentLBAL;
    rd.dataLengthL                   = src.dataLengthB;
    string.strCopy(rd.recordDateTime,    src.recordDateTime, 7);
    rd.fileFlags                     = src.fileFlags;
    rd.fileUnitSize                  = src.fileUnitSize;
    rd.interleaveGapSizeFiles        = src.interleaveGapSizeFiles;
    rd.volumeSequenceNumberL         = src.volumeSequenceNumberL;
    rd.lengthFileIdentifier          = src.lengthFileIdentifier;

    descriptor.pathTableSizeSector = descriptor.pathTableSizeL / descriptor.logicBlockSizeL + 1;
    infoMedia.size = descriptor.volumeSpaceSizeL * descriptor.logicBlockSizeL;
}

int Iso9660Volume::readBlock(u32 lba, char *buf, int n) {
    return partition->readBlock(lba, n, buf);
}

u32 Iso9660Volume::blockSize() const {
    return descriptor.logicBlockSizeL;
}
