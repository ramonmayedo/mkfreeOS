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

#ifndef BOCHSVGADEVICE_H
#define BOCHSVGADEVICE_H
#include "../../../defines/types.h"
#include "../../../contracts/devices/IVideoDevice.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IProcessHandleProvider.h"
#include "../../../contracts/devices/deviceids.h"

class IPciDevice;
class IMemoryManagerPublic;

#define BOCHS_VBE_VENDOR  0x1234
#define BOCHS_VBE_DEVICE  0x1111

#define VBE_DISPI_IOPORT_INDEX  0x1CE
#define VBE_DISPI_IOPORT_DATA   0x1CF

#define VBE_DISPI_INDEX_XRES        1
#define VBE_DISPI_INDEX_YRES        2
#define VBE_DISPI_INDEX_BPP         3
#define VBE_DISPI_INDEX_ENABLE      4
#define VBE_DISPI_INDEX_BANK        5
#define VBE_DISPI_INDEX_VIRT_WIDTH  6
#define VBE_DISPI_INDEX_VIRT_HEIGHT 7
#define VBE_DISPI_INDEX_Y_OFFSET    9
#define VBE_DISPI_DISABLED          0x00
#define VBE_DISPI_ENABLED           0x01
#define VBE_DISPI_LFB_ENABLED       0x40
#define VBE_DISPI_NOCLEARMEM        0x80

//Device funcional para Bochs VBE. Ctor recibe el PciDevice matcheado (por
//BxVgaDriver) y hace todo el setup en el ctor: mapea framebuffer, fija
//resolucion inicial, puebla entry. Si el BAR es invalido, present=false y el
//driver puede rechazar publicarlo (delete + return false).
class BochsVgaDevice : public IDevice, public IVideoDevice,
                        public IDeviceExport, public IProcessHandleProvider {
public:
    BochsVgaDevice(IPciDevice* pci, IMemoryManagerPublic* mem);
    //IDevice
    void* queryInterface(u32 iid) override;
    //IDeviceExport
    const char* getClassName() override { return "video"; }
    const char* getName()      override { return "pci-bxvga"; }
    //IProcessHandleProvider
    IProcessHandleObject* createHandle() override;
    //IVideoDevice
    VideoEntry* getEntry()                          override { return &entry; }
    bool  setMode  (const VideoMode &mode)          override;
    void  listModes(List<VideoMode*> &out)         override;
    void* mapFramebuffer()                          override { return (void*) frameBuffer; }
    IRenderer* createRenderer()                     override;
    //Escape para el driver — false si setupHardware fallo (BAR invalido).
    bool  isPresent() const { return present; }
    //Helpers de hardware
    void boshWrite(u16 index, u16 data);
    u16  boshRead(u16 index);
    void boshEnabled();
    void boshDisabled();
    void setResolution(u16 width, u16 height);
    u8*  getFrameBuffer();
private:
    u8 *frameBuffer;
    u32 width, height;
    VideoEntry entry;
    bool present;
};

#endif
