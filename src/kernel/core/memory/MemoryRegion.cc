#include "MemoryRegion.h"

MemoryRegion::MemoryRegion(u32 virtualStart, u32 sizePages, eMemoryRegionType type)
    : vAddressStart(virtualStart), sizePages(sizePages), type(type), regionId(0) {}
