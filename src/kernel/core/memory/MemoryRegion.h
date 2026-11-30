#ifndef MEMORYREGION_H
#define MEMORYREGION_H

#include "../../defines/types.h"

enum eMemoryRegionType {
    RegionPrivate,
    RegionShared,
    RegionKernel
};

class MemoryRegion {
public:
    MemoryRegion(u32 virtualStart, u32 sizePages, eMemoryRegionType type);

    u32               getStart() const { return vAddressStart; }
    u32               getSize()  const { return sizePages; }
    eMemoryRegionType getType()  const { return type; }
    bool              isShared() const { return type == RegionShared; }

    u32  id()          const { return regionId; }
    void setId(u32 id)       { regionId = id; }

private:
    u32               vAddressStart;
    u32               sizePages;
    eMemoryRegionType type;
    u32               regionId;
};

#endif
