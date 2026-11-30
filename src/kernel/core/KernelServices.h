#pragma once
#include "../contracts/filesystem/IKernelServices.h"

//Aggregator de servicios inyectados a los drivers de FS. Actualmente
//expone solo ITimeProvider (para timestamps de archivo). Clock (core/time/)
//implementa ITimeProvider directamente — se inyecta via init() sin wrapper.
class KernelServices : public IKernelServices {
public:
    void init(ITimeProvider* tp) { _time = tp; }
    ITimeProvider* clock() override { return _time; }

private:
    ITimeProvider* _time = 0;
};
