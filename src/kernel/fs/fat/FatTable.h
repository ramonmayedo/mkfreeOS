#pragma once
#include "FatVolume.h"

//Sector scratch local en cada metodo (Fase 2.5l): el anterior `char buf[512]`
//compartido corrompia cluster chains bajo reads concurrentes. Mismo patron
//que vol.ioBuf de FatVolume (Fase 2.5h).
class FatTable {
public:
    FatTable(FatVolume *v);
    u32 clusterToSector (u32 cluster) const;
    u32 entryFatSector  (u32 *outIdx, u32 cluster);
    u32 nextCluster     (u32 cluster);
    u32 nextChainDir    (u32 *chain);
private:
    FatVolume *vol;
};
