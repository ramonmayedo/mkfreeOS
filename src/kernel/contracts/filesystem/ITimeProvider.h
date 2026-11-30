#pragma once
#include "../../defines/types.h"

struct FileTimestamp { u32 year, month, day, hour, minute, second; };

class ITimeProvider {
public:
    virtual FileTimestamp now() = 0;
    virtual ~ITimeProvider() = default;
};
