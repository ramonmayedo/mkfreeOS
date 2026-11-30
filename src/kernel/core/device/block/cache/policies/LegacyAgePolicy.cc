#include "LegacyAgePolicy.h"
#include "../../../../../architecture/arch.h"

extern Arch arch;

namespace Kernel::Cache
{

void LegacyAgePolicy::Initialize() {}


void LegacyAgePolicy::AllocatePolicyData(CacheEntry& entry)
{
    if (entry.policyData == nullptr)
        entry.policyData = new AgeData{ 1 };
}


void LegacyAgePolicy::FreePolicyData(CacheEntry& entry)
{
    delete (AgeData*)entry.policyData;
    entry.policyData = nullptr;
}


CacheInsertResult LegacyAgePolicy::Insert(CacheEntry& entry, const CacheHint&)
{
    ((AgeData*)entry.policyData)->old = 1;
    return CacheInsertResult::Accepted;
}


void LegacyAgePolicy::OnAccess(CacheEntry& entry, Tick currentTick)
{
    ((AgeData*)entry.policyData)->old = 1;
    entry.lastAccess  = currentTick;
    entry.accessCount++;
}


void LegacyAgePolicy::OnRemove(CacheEntry& entry)
{
    entry.flags &= ~CacheFlag_Used;
    FreePolicyData(entry);
}


//Reclama un slot ATOMICAMENTE via CAS. Sin esto, dos threads en getOrLoadPage
//concurrente recibian el mismo &table[i] (primero libre) → cada uno le pisaba
//el bufferId al otro → memcpy leia el buffer del otro thread → ELF corrupto.
//
//Fast path: slot virgen (flags==0). CAS 0 → Reserved. Ganador se lleva el slot.
//Slow path: todos usados. Recolectamos el mas viejo y CAS Used → Reserved.
//
//Reserved es limpiado por BlockCache::getOrLoadPage al asignar flags=Used
//(asignacion directa, no OR). Otros SelectVictim ven Reserved != 0 → skip.
CacheVictimResult LegacyAgePolicy::SelectVictim(Tick)
{
    // Fast path: reclamar el primer slot virgen atomicamente.
    for (u64 i = 0; i < tableCount; i++)
    {
        u32 expected = 0;
        if (arch.atomic->cmpxchg((volatile u32*)&table[i].flags,
                                  &expected, (u32)CacheFlag_Reserved,
                                  moAcqRel, moRelaxed))
            return { &table[i], true };
    }

    // Slow path: buscar Used mas viejo, evitando Reserved y Pinned. age++ es
    // racy pero solo afecta metrica LRU (no correctness).
    CacheEntry* candidate = nullptr;
    u32         maxOld    = 0;
    for (u64 i = 0; i < tableCount; i++)
    {
        u32 f = table[i].flags;
        if (!(f & CacheFlag_Used) || (f & CacheFlag_Reserved) || (f & CacheFlag_Pinned))
            continue;
        AgeData* age = (AgeData*)table[i].policyData;
        if (age) age->old++;
        u32 old = age ? age->old : 0;
        if (old >= maxOld) { maxOld = old; candidate = &table[i]; }
    }
    if (!candidate) return { nullptr, false };

    // CAS Used → Reserved. Si perdemos, otro thread lo tomo — fallamos.
    u32 expected = CacheFlag_Used;
    if (arch.atomic->cmpxchg((volatile u32*)&candidate->flags,
                              &expected, (u32)CacheFlag_Reserved,
                              moAcqRel, moRelaxed))
        return { candidate, true };
    return { nullptr, false };
}


void LegacyAgePolicy::OnPressure(CachePressure) {}


void LegacyAgePolicy::Maintenance(Tick) {}


void LegacyAgePolicy::Rebuild(CacheEntry* entries, u64 count)
{
    table      = entries;
    tableCount = count;
}

} // namespace Kernel::Cache
