#ifndef IDEDISKDRIVER_H
#define IDEDISKDRIVER_H
#include "../../../contracts/managers/IDeviceSubscriber.h"

class IDevice;
class IDeviceManagerPublic;
class IdeAtaProtocol;

//Driver ATA — subscriber puro. Matchea IIdeDevice de type Ata y publica una
//instancia de IdeDiskDevice por cada disco descubierto. Recibe el protocolo
//ATA por ctor y lo inyecta en cada device creado — dependencia explícita.
class IdeDiskDriver : public IDeviceSubscriber {
public:
    IdeDiskDriver(IdeAtaProtocol* protocol);
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
private:
    IdeAtaProtocol* protocol;
};

#endif
