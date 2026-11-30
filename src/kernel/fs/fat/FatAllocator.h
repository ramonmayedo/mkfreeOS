#pragma once
#include "FatVolume.h"
#include "FatTable.h"

//Sector scratch local en cada metodo (Fase 2.5l): el anterior `char buf[512]`
//compartido se pisaba entre threads concurrentes. Mismo patron que FatTable
//y FatVolume::ioBuf.
class FatAllocator {
public:
    FatAllocator(FatVolume *v, FatTable *t);
    u32 alloc       (u32 endValue);   // busca cluster libre y lo marca
    u32 extend      (u32 *chain);     // extiende cadena, retorna nuevo sector físico
    u32 clearCluster(u32 cluster);    // borra cluster, retorna su sector físico
private:
    FatVolume *vol;
    FatTable  *table;
};
