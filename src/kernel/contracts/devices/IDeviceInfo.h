#pragma once

//Propiedades descriptivas opcionales de un device. Consumido por herramientas
//del sistema (no por el kernel en tiempo de ejecucion).
//Se expone en dev/<class>/<name><idx>/info como JSON anidado.
class IDeviceInfo {
public:
    virtual u32  propertyCount()                                    = 0;
    virtual bool property(u32 index, const char*& key,
                                     const char*& value)            = 0;
    virtual ~IDeviceInfo() {}
};
