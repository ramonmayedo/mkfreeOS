#pragma once

#include "../ICachePolicy.h"

#define AWA_DECAY_INTERVAL 100
#define AWA_AGING_RATE     10
#define AWA_FREQ_WEIGHT    100
#define AWA_DECAY_NUM      95

namespace Kernel::Cache
{

struct AdaptiveData
{
    u32  age;
    u32  externalWeight;
    u32  recoveryCost;
    Tick lastDecay;
};


class AdaptiveWeightedAgingPolicy : public ICachePolicy
{
public:

    void Initialize()                                                   override;

    void AllocatePolicyData(CacheEntry& entry)                          override;

    void FreePolicyData(CacheEntry& entry)                              override;

    CacheInsertResult Insert(CacheEntry& entry, const CacheHint& hint)  override;

    void OnAccess(CacheEntry& entry, Tick currentTick)                  override;

    void OnRemove(CacheEntry& entry)                                    override;

    CacheVictimResult SelectVictim(Tick currentTick)                    override;

    void OnPressure(CachePressure pressure)                             override;

    void Maintenance(Tick currentTick)                                  override;

    void Rebuild(CacheEntry* entries, u64 count)                        override;

private:

    CacheEntry* table      = nullptr;
    u64         tableCount = 0;

    static u32 priorityToWeight(CachePriority priority);

    static u32 intLog(u32 n);
};

} // namespace Kernel::Cache
