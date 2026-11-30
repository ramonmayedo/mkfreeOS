#pragma once
#include "ITimeProvider.h"

class IKernelServices {
public:
    virtual ITimeProvider* clock() = 0;
    virtual ~IKernelServices() = default;
};
