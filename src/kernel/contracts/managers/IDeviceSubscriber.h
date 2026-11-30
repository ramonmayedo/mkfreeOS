#pragma once

class IDevice;
class IDeviceManagerPublic;

class IDeviceSubscriber {
public:
    virtual ~IDeviceSubscriber() {}
    //dm se pasa en cada notificacion — el subscriber que republica lo usa,
    //el que solo consume lo ignora. Evita que cada subscriber tenga que
    //storage-ear dm por su cuenta.
    //Retorna true si el subscriber acepto el dispositivo, false si no le pertenece.
    virtual bool onDevice(IDevice* device, IDeviceManagerPublic* dm) = 0;
};
