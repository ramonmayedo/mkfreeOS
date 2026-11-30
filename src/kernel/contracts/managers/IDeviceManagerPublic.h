#ifndef IDEVICEMANAGERPUBLIC_H
#define IDEVICEMANAGERPUBLIC_H

class IDevice;
class IDeviceSubscriber;

//API "hacia fuera" del DeviceManager — lo que un driver o instalador puede
//invocar. El manager concreto (DeviceManager) implementa esta interfaz. El
//sufijo Public evita confusion al leer `class DeviceManager : public
//IDeviceManagerPublic` — separa la cara publica de los metodos internos del
//kernel core.
class IDeviceManagerPublic {
public:
    virtual void addDevice(IDevice* device)      = 0;
    virtual void subscribe(IDeviceSubscriber* s) = 0;
};

#endif
