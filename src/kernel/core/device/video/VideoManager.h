/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#ifndef VIDEOMANAGER_H
#define VIDEOMANAGER_H
#include "../../../defines/types.h"
#include "../../../libs/collections/List.h"
#include "../../../contracts/managers/IDeviceSubscriber.h"
#include "../../../contracts/managers/IVideoManagerPublic.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/deviceids.h"
#include "../../../contracts/devices/IVideoDevice.h"

class IProcessHandleObject;
class IDeviceManagerPublic;

//Record del MANAGER — id global + puntero al device. La geometria/framebuffer
//del device vive en su VideoEntry, accesible via `device->getEntry()`. Split
//intencional: el driver no conoce su id global, el manager no duplica geometria.
struct VideoDeviceInfo {
    int           id;         //global — asignado por el manager en onDevice()
    IVideoDevice* device;     //puntero al device concreto
};

//Manager arch-neutral de dispositivos de video. Analogo a BlockManager.
class VideoManager : public IDeviceSubscriber, public IVideoManagerPublic {
public:
    VideoManager();
    void initialize();
    bool onDevice(IDevice* device, IDeviceManagerPublic* dm) override;
    //Consultas — dispatch al device
    bool setMode  (int id, const VideoMode &mode);
    void listModes(int id, List<VideoMode*> &out);
    VideoDeviceInfo *getInfo (int id);   //record del manager (id + device*)
    VideoEntry      *getEntry(int id);   //shortcut: getInfo(id)->device->getEntry()
    //IVideoManagerPublic
    IVideoDevice*    getPrimary() override;
    IDevice*         getPrimaryAsDevice();//variante para callers que necesitan el IDevice raw
    int  getPrimaryId();                 //id global del primario
    void setPrimaryId(int id);
    int  getCountDevice();
private:
    List<VideoDeviceInfo*> devices;
    List<IVideoDevice*>    vdevs;       //paralela a devices; index alineado por orden de registro
    List<IDevice*>         idevs;       //paralela a vdevs — el mismo objeto visto como IDevice*
    int   primaryId;
};

#endif
