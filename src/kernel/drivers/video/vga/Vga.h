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

#ifndef VGA_H
#define VGA_H
#include "../../../defines/types.h"
#include "../../../core/device/video/VideoManager.h"
#include "../../../contracts/devices/IDevice.h"
#include "../../../contracts/devices/IDeviceExport.h"
#include "../../../contracts/devices/IProcessHandleProvider.h"
#include "../../../contracts/devices/deviceids.h"
#include "videomode/ModeVideo.h"
#include "RegisterVga.h"
#include "videomode/Mode320x200x256.h"
#include "videomode/ModeText80x25x16.h"
#include "videomode/Mode720x480x4.h"

#define	RAM_SCREEN     0xB8000        //Direccion de la RAM de Video
#define SCREEN_SIZE    0xFA0
#define SCREEN_LIMIT   0xB8FA0
#define SIZE_LINE      0x4f


class Vga : public IDevice, public IVideoDevice, public IDeviceExport,
             public IProcessHandleProvider {
public:
    Vga();
    void* queryInterface(u32 iid) override;
    //IDeviceExport
    const char* getClassName() override { return "video"; }
    const char* getName()      override { return "legacy-vga"; }
    //IProcessHandleProvider — fabrica VideoDeviceObject cuando VFS abre dev/video/legacy-vga0.
    IProcessHandleObject* createHandle() override;
    //IVideoDevice — device 1:1. entry se puebla en el constructor (populateEntry).
    //Las operaciones de pixel/paint/clear van via CpuRenderer (createRenderer).
    VideoEntry*  getEntry()                         override { return &entry; }
    bool  setMode  (const VideoMode &mode)          override;
    void  listModes(List<VideoMode*> &out)         override;
    void* mapFramebuffer()                          override { return (void*) getFrameBuffer(); }
    IRenderer* createRenderer()                     override;
protected:
    void setConfiguration(ModeVideo *aconfiguration);
    void writeRegisterSequency(ModeVideo *aconfiguration);
    void WriteCRTCRegisters(ModeVideo *aconfiguration);
    void WriteGraphicsRegisters(ModeVideo *aconfiguration);
    void WriteAttributeRegisters(ModeVideo *aconfiguration);
    void UnblankAndLock();
    void setFont(ModeVideo *aconfiguration,u8 *afont);
private:
    int  setMode(int amode);
    void setFont(int afont);
    void clearDisplay();
    void setdefaultVGApalette(u32 *avga256_24bit);
    u8*  getFrameBuffer();
    void populateEntry();

    ModeVideo *configuration;
    u32 *vgaPalette;
    volatile u8 *frameBuffer;
    RegisterVga registerVGA;
    ModeText80x25x16 modeText80x25x16;
    Mode320x200x256 mode320x200x256;
    Mode720x480x4  mode720x480x4;
    int mode;
    VideoEntry entry;       //Publicado via IVideoDevice::getEntry(); poblado en el constructor
};

#endif
