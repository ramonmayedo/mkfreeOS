#ifndef IDEATAPICDDRIVER_H
#define IDEATAPICDDRIVER_H
#include "../../../contracts/managers/IDeviceSubscriber.h"

class IDevice;
class IDeviceManagerPublic;
class IdeAtapiProtocol;

//Driver ATAPI — subscriber puro. Matchea IIdeDevice de type Atapi y publica
//una instancia de IdeAtapiCdDevice por cada CD-ROM descubierto. Recibe el
//protocolo ATAPI por ctor y lo inyecta en cada device — dependencia explícita.
class IdeAtapiCdDriver : public IDeviceSubscriber {
public:
    IdeAtapiCdDriver(IdeAtapiProtocol* protocol);
    bool onDevice(IDevice* dev, IDeviceManagerPublic* dm) override;
private:
    IdeAtapiProtocol* protocol;
};

#endif
