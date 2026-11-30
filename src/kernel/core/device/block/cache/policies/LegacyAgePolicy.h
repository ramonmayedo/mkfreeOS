#pragma once

#include "../ICachePolicy.h"

namespace Kernel::Cache
{

struct AgeData
{
    u32 old;
};


class LegacyAgePolicy : public ICachePolicy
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
};

} // namespace Kernel::Cache
