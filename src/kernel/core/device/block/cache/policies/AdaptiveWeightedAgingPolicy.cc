#include "AdaptiveWeightedAgingPolicy.h"

namespace Kernel::Cache
{

// ---- Helpers estáticos ----

u32 AdaptiveWeightedAgingPolicy::priorityToWeight(CachePriority priority)
{
    switch (priority)
    {
        case CachePriority::Critical: return 1000;
        case CachePriority::High:     return 700;
        case CachePriority::Normal:   return 300;
        case CachePriority::Low:      return 100;
        default:                      return 10;
    }
}

// floor(log2(n)) — aproxima log(1+n) sin <cmath>
u32 AdaptiveWeightedAgingPolicy::intLog(u32 n)
{
    u32 r = 0;
    while (n > 1) { n >>= 1; r++; }
    return r;
}


// ---- ICachePolicy ----

void AdaptiveWeightedAgingPolicy::Initialize() {}


void AdaptiveWeightedAgingPolicy::AllocatePolicyData(CacheEntry& entry)
{
    if (entry.policyData == nullptr)
        entry.policyData = new AdaptiveData{ 1, 0, 0, 0 };
}


void AdaptiveWeightedAgingPolicy::FreePolicyData(CacheEntry& entry)
{
    delete (AdaptiveData*)entry.policyData;
    entry.policyData = nullptr;
}


CacheInsertResult AdaptiveWeightedAgingPolicy::Insert(
    CacheEntry&      entry,
    const CacheHint& hint)
{
    auto* data = (AdaptiveData*)entry.policyData;

    data->age            = 1;
    data->externalWeight = priorityToWeight(hint.priority)
                         + (u32)hint.initialWeight;
    data->recoveryCost   = hint.recoveryCost;
    data->lastDecay      = 0;

    entry.lastAccess     = 0;

    return CacheInsertResult::Accepted;
}


void AdaptiveWeightedAgingPolicy::OnAccess(CacheEntry& entry, Tick currentTick)
{
    entry.lastAccess  = currentTick;
    entry.accessCount++;

    auto* data = (AdaptiveData*)entry.policyData;
    data->age            = 1;
    data->externalWeight += 10;
}


void AdaptiveWeightedAgingPolicy::OnRemove(CacheEntry& entry)
{
    entry.flags &= ~CacheFlag_Used;
    FreePolicyData(entry);
}


CacheVictimResult AdaptiveWeightedAgingPolicy::SelectVictim(Tick currentTick)
{
    CacheEntry* victim   = nullptr;
    u64         maxScore = 0;

    for (u64 i = 0; i < tableCount; i++)
    {
        if (!(table[i].flags & CacheFlag_Used))
            return { &table[i], true };

        auto* data = (AdaptiveData*)table[i].policyData;

        u64 age       = currentTick - table[i].lastAccess;
        u64 frequency = intLog(1 + table[i].accessCount);
        u64 protection = (u64)data->externalWeight
                       + (u64)data->recoveryCost
                       + frequency * AWA_FREQ_WEIGHT;
        u64 ageScore  = age * AWA_AGING_RATE;

        // saturating sub: page muy protegida nunca desborda a u64 max
        u64 score = (ageScore > protection) ? (ageScore - protection) : 0;

        if (score > maxScore)
        {
            maxScore = score;
            victim   = &table[i];
        }
    }

    return { victim, victim != nullptr };
}


void AdaptiveWeightedAgingPolicy::OnPressure(CachePressure) {}


void AdaptiveWeightedAgingPolicy::Maintenance(Tick currentTick)
{
    for (u64 i = 0; i < tableCount; i++)
    {
        if (!(table[i].flags & CacheFlag_Used)) continue;

        auto* data = (AdaptiveData*)table[i].policyData;

        if (currentTick - data->lastDecay > AWA_DECAY_INTERVAL)
        {
            data->externalWeight = data->externalWeight * AWA_DECAY_NUM / 100;
            data->lastDecay      = currentTick;
        }
    }
}


void AdaptiveWeightedAgingPolicy::Rebuild(CacheEntry* entries, u64 count)
{
    table      = entries;
    tableCount = count;
}

} // namespace Kernel::Cache
