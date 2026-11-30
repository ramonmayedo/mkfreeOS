#include "BlockCache.h"
#include "../IBlockRaw.h"
#include "policies/LegacyAgePolicy.h"
#include "../../../../core/score.h"

// Instrumentacion temporal — verificar flujo de la cache tras el refactor a
// pagina 4 KB. Bajar a 0 (o retirar) cuando el flujo este confirmado.
#define BLOCKCACHE_LOG_DEV 0 // ligero: registerDevice + errores
#define BLOCKCACHE_LOG_IO 0  // verboso: cada read/write y cada hit/miss

extern KernelCore core;

namespace Kernel::Cache
{

    // Solo usado por registerDevice — fuera del hot path.
    static inline u32 log2Pow2(u32 v)
    {
        u32 s = 0;
        while (v > 1)
        {
            v >>= 1;
            s++;
        }
        return s;
    }

    void BlockCache::initialize(IBlockRaw *araw, IBlockBufferAllocator *aalloc)
    {
        raw = araw;
        allocator = aalloc;
        entryCount = MAX_BLOCK_CACHE;
        entries = new CacheEntry[MAX_BLOCK_CACHE]{};

        for (u32 i = 0; i < MAX_CACHE_DEVICES; i++)
            infos[i].valid = false;

        LegacyAgePolicy *p = new LegacyAgePolicy{};
        p->Initialize();
        p->Rebuild(entries, MAX_BLOCK_CACHE);
        policy = p;
    }

    BlockCache::~BlockCache()
    {
        delete[] entries;
        delete policy;
    }

    void BlockCache::registerDevice(u32 deviceId)
    {
        if (deviceId >= MAX_CACHE_DEVICES)
        {
            core.log.printf("BlockCache: deviceId=%i excede MAX_CACHE_DEVICES /n", (int)deviceId);
            return;
        }
        DeviceCacheInfo &i = infos[deviceId];
        i.diskBlockSize = raw->getBlockSize(deviceId);
        if (i.diskBlockSize == 0)
        {
            i.valid = false;
#if BLOCKCACHE_LOG_DEV
            core.log.printf("[cache] regDev id=%i FAIL: blockSize=0 /n", (int)deviceId);
#endif
            return;
        }
        i.pageSize = (i.diskBlockSize > CACHE_PAGE_SIZE) ? i.diskBlockSize : CACHE_PAGE_SIZE;
        i.secPerPage = i.pageSize / i.diskBlockSize;
        i.secShift = log2Pow2(i.secPerPage);
        i.secMask = (u64)i.secPerPage - 1;
        i.valid = true;
#if BLOCKCACHE_LOG_DEV
        core.log.printf("[cache] regDev id=%i secSize=%i pageSize=%i secPerPage=%i /n",
                        (int)deviceId, (int)i.diskBlockSize, (int)i.pageSize, (int)i.secPerPage);
#endif
    }

    CacheObjectId BlockCache::makeId(u32 device, u64 pageNumber)
    {
        return {device, pageNumber};
    }

    CacheEntry *BlockCache::findEntry(CacheEntry *table, u32 count, CacheObjectId id)
    {
        for (u32 i = 0; i < count; i++)
        {
            if ((table[i].flags & CacheFlag_Used) && table[i].id == id)
                return &table[i];
        }
        return nullptr;
    }

    void BlockCache::writeBack(CacheEntry &entry)
    {
        if (!entry.bufferId)
            return;
        if (entry.id.device >= MAX_CACHE_DEVICES)
            return;

        const DeviceCacheInfo &info = infos[entry.id.device];
        if (!info.valid)
        {
#if BLOCKCACHE_LOG_DEV
            core.log.printf("[cache] writeBack SKIP dev=%i (info invalid) /n", (int)entry.id.device);
#endif
            return;
        }

        void *ptr = allocator->get(entry.bufferId);
        if (!ptr)
            return;

        u64 firstLba = entry.id.pageNumber << info.secShift;
        raw->writeRaw(entry.id.device, firstLba, info.secPerPage, (char *)ptr);
        entry.flags &= ~CacheFlag_Dirty;
    }

    // Camino unico de carga. Hit → OnAccess. Miss → cuenta batch de misses
    // contiguos (limitado por prefetchPages hint y MAX_PREFETCH_PAGES),
    // lee 1 sola raw->readRaw al scratchBuf, y solo entonces evict + materializa.
    // Si readRaw falla → cero cambios en la cache. tick++ una unica vez.
    //Sin lock. Race benigna sobre entries/policy — SelectVictim puede darle
    //el mismo victim a dos threads (uno pisa al otro). Scratch local evita la
    //race gruesa que corrompia payload. Ver comentario en BlockCache.h.
    CacheEntry *BlockCache::getOrLoadPage(u32 device, u64 pageNumber,
                                          const DeviceCacheInfo &info,
                                          u32 prefetchPages)
    {
        tick++;

        // Hit
        CacheObjectId id = makeId(device, pageNumber);
        CacheEntry *found = findEntry(entries, entryCount, id);
        if (found)
        {
            policy->OnAccess(*found, tick);
            return found;
        }

        // Miss — contar cuantas paginas contiguas tambien son miss.
        u32 cap = 1 + prefetchPages;
        if (cap > MAX_PREFETCH_PAGES) cap = MAX_PREFETCH_PAGES;
        u32 batchCount = 1;
        for (u32 i = 1; i < cap; i++)
        {
            if (findEntry(entries, entryCount, makeId(device, pageNumber + i)))
                break;
            batchCount++;
        }

        u64 firstLba     = pageNumber << info.secShift;
        u32 totalSecs    = batchCount * info.secPerPage;
        u32 scratchBytes = batchCount * info.pageSize;

        // Scratch LOCAL (Fase 2.5e) — cada thread tiene su propio buffer, evita
        // la race del scratchBuf compartido del objeto.
        char *scratch = new char[scratchBytes];
        if (!scratch) return nullptr;
        if (!raw->readRaw(device, firstLba, totalSecs, scratch))
        {
            delete[] scratch;
            return nullptr;
        }

        // Materializar. Re-check findEntry por pagina — si otro thread ya
        // cargo la misma pagina, reusamos su entry (evita duplicados).
        CacheEntry *first = nullptr;
        for (u32 i = 0; i < batchCount; i++)
        {
            CacheObjectId thisId = makeId(device, pageNumber + i);
            CacheEntry *already = findEntry(entries, entryCount, thisId);
            if (already)
            {
                policy->OnAccess(*already, tick);
                if (!first) first = already;
                continue;
            }
            CacheVictimResult v = policy->SelectVictim(tick);
            if (!v.valid) break;
            CacheEntry *victim = v.entry;

            if (victim->bufferId)
            {
                if (victim->flags & CacheFlag_Dirty) writeBack(*victim);
                if (victim->flags & CacheFlag_Used)  policy->OnRemove(*victim);
                allocator->release(victim->bufferId);
                victim->bufferId = 0;
            }

            victim->bufferId = allocator->allocate(info.pageSize);
            if (!victim->bufferId)
            {
                victim->flags = 0;
                break;
            }

            core.memory.memcpy((char *)allocator->get(victim->bufferId),
                               scratch + i * info.pageSize,
                               info.pageSize);

            victim->id          = thisId;
            victim->blockSize   = info.pageSize;
            victim->flags       = CacheFlag_Used;
            victim->lastAccess  = tick;
            victim->accessCount = 0;

            if (victim->policyData == nullptr)
                policy->AllocatePolicyData(*victim);

            CacheHint hint{ CacheOwner::FileSystem, CachePriority::Normal, 0, 0, 0 };
            policy->Insert(*victim, hint);

            if (!first) first = victim;
        }

        delete[] scratch;
        return first;
    }

    // Recorrido por paginas. Cada iteracion resuelve la porcion de la peticion
    // que cae dentro de una unica pagina y copia el rango exacto (memcpy parcial
    // para bordes no alineados o requests menores que la pagina).
    int BlockCache::readBlock(u32 device, u64 block, u32 count, char *buf)
    {
        if (device >= MAX_CACHE_DEVICES) return 0;
        const DeviceCacheInfo &info = infos[device];
        if (!info.valid) return 0;

        char *out = buf;
        u64 lba = block;
        u32 remaining = count;

        while (remaining > 0)
        {
            u64 pageNumber = lba >> info.secShift;
            u32 offsetSec = (u32)(lba & info.secMask);
            u32 secsInPage = info.secPerPage - offsetSec;
            u32 secsToCopy = (remaining < secsInPage) ? remaining : secsInPage;

            u32 prefetch = 0;
            if (offsetSec == 0 && secsToCopy == info.secPerPage)
                prefetch = (remaining - secsToCopy) / info.secPerPage;

            CacheEntry *e = getOrLoadPage(device, pageNumber, info, prefetch);
            if (!e) return 0;

            if (out)
            {
                char *pageBuf = (char *)allocator->get(e->bufferId);
                core.memory.memcpy(out, pageBuf + offsetSec * info.diskBlockSize,
                                   secsToCopy * info.diskBlockSize);
                out += secsToCopy * info.diskBlockSize;
            }

            lba += secsToCopy;
            remaining -= secsToCopy;
        }
        return (int)count;
    }

    int BlockCache::writeBlock(u32 device, u64 block, u32 count, char *buf)
    {
        if (device >= MAX_CACHE_DEVICES) return 0;
        const DeviceCacheInfo &info = infos[device];
        if (!info.valid) return 0;

        char *in = buf;
        u64 lba = block;
        u32 remaining = count;

        while (remaining > 0)
        {
            u64 pageNumber = lba >> info.secShift;
            u32 offsetSec = (u32)(lba & info.secMask);
            u32 secsInPage = info.secPerPage - offsetSec;
            u32 secsToCopy = (remaining < secsInPage) ? remaining : secsInPage;

            CacheEntry *e = getOrLoadPage(device, pageNumber, info);
            if (!e) return 0;

            char *pageBuf = (char *)allocator->get(e->bufferId);
            core.memory.memcpy(pageBuf + offsetSec * info.diskBlockSize, in,
                               secsToCopy * info.diskBlockSize);
            e->flags |= CacheFlag_Dirty;

            in += secsToCopy * info.diskBlockSize;
            lba += secsToCopy;
            remaining -= secsToCopy;
        }
        return (int)count;
    }

    void BlockCache::flush()
    {
        for (u32 i = 0; i < entryCount; i++)
        {
            if ((entries[i].flags & CacheFlag_Used) &&
                (entries[i].flags & CacheFlag_Dirty))
            {
                writeBack(entries[i]);
            }
        }
    }

} // namespace Kernel::Cache
