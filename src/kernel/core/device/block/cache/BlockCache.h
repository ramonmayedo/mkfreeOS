#pragma once

#include "IBlockCache.h"
#include "ICachePolicy.h"
#include "IBlockBufferAllocator.h"
#include "../../../../defines/types.h"

class IBlockRaw;

#define MAX_BLOCK_CACHE    4096
#define MAX_CACHE_DEVICES  32
#define CACHE_PAGE_SIZE    4096
#define CACHE_ERROR_DEVICE -1
//Batch de MISS contiguos: hasta N paginas en una sola raw->readRaw.
//Alineado con el bounce buffer DMA (16 pags * 4 KB = 64 KB).
#define MAX_PREFETCH_PAGES 16

namespace Kernel::Cache
{

// Parametros por-device precomputados una vez en registerDevice.
// Evita recalcular log2/division en cada readBlock/writeBlock.
struct DeviceCacheInfo
{
    u32  diskBlockSize;
    u32  pageSize;      // max(CACHE_PAGE_SIZE, diskBlockSize)
    u32  secPerPage;    // pageSize / diskBlockSize
    u32  secShift;      // log2(secPerPage)
    u64  secMask;       // secPerPage - 1
    bool valid;
};


class BlockCache : public IBlockCache
{
public:
    ~BlockCache() override;
    void initialize(IBlockRaw* raw, IBlockBufferAllocator* alloc);

    // Llamado por BlockManager::onDevice una vez por device. Fija DeviceCacheInfo[id]
    // consultando raw->getBlockSize(id). Si el driver aun no reporta tamano, la entrada
    // queda !valid y los I/O sobre ese device devolveran 0.
    void registerDevice(u32 deviceId);

    int  readBlock  (u32 device, u64 block, u32 count, char* buf) override;
    int  writeBlock (u32 device, u64 block, u32 count, char* buf) override;
    void flush() override;

private:
    IBlockRaw*             raw;
    IBlockBufferAllocator* allocator;
    CacheEntry*            entries;
    ICachePolicy*          policy;
    Tick                   tick;
    u32                    entryCount;
    DeviceCacheInfo        infos[MAX_CACHE_DEVICES];

    CacheObjectId makeId        (u32 device, u64 pageNumber);
    CacheEntry*   findEntry     (CacheEntry* table, u32 count, CacheObjectId id);
    CacheEntry*   getOrLoadPage (u32 device, u64 pageNumber,
                                 const DeviceCacheInfo& info,
                                 u32 prefetchPages = 0);
    void          writeBack     (CacheEntry& entry);
    //Sin lock en el cache: cualquier variante intentada (Mutex global 2.5c,
    //SpinlockIrq corto 2.5f, SpinlockIrq abarcando memcpy 2.5f2) causo
    //deadlock (writeBack toma syncLock Mutex → sleeping-in-spinlock) o
    //estrangulo la UI (Mutex enterrando I/O larga). El scratch por-llamada
    //(Fase 2.5e) elimina la unica race que corrompia payload. Race sobre
    //entries/policy queda documentada como pendiente — plan explorar via
    //instrumentar BlockBufferAllocator o refcount de CacheEntry.
};

} // namespace Kernel::Cache
