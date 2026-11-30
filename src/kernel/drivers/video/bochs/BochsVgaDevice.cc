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

#include "BochsVgaDevice.h"
#include "../../../architecture/arch.h"
#include "../../../contracts/managers/IMemoryManagerPublic.h"
#include "../../../device/system/video/VideoDeviceObject.h"
#include "../../../graphics/renderer/CpuRenderer.h"
#include "../../../contracts/buses/IPciDevice.h"

extern Arch arch;

BochsVgaDevice::BochsVgaDevice(IPciDevice* pci, IMemoryManagerPublic* mem)
    : frameBuffer(0), width(0), height(0), present(false) {
    void* barBase  = pci->getResource(0);
    u32   barBytes = pci->getResourceSize(0);
    frameBuffer = (u8*) barBase;
    if ((u32) frameBuffer < 0x00100000 || !mem) { present = false; return; }
    setResolution(640, 480);
    if (barBytes == 0) barBytes = 4 * 1024 * 1024;
    frameBuffer = mem->mapDeviceMemory((u32) frameBuffer, barBytes, "pci-bxvga");
    if (!frameBuffer) { present = false; return; }
    present = true;

    entry.kind        = VIDEO_GRAPHIC;
    entry.width       = width;
    entry.height      = height;
    entry.bpp         = 32;
    entry.framebuffer = (void*) frameBuffer;
    entry.pitch       = width * 4;
}

void* BochsVgaDevice::queryInterface(u32 iid) {
    if (iid == IID_VIDEO)           return static_cast<IVideoDevice*>(this);
    if (iid == IID_DEVICE_EXPORT)   return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return 0;
}

IProcessHandleObject* BochsVgaDevice::createHandle() {
    return new VideoDeviceObject(this);
}

IRenderer* BochsVgaDevice::createRenderer() {
    return new CpuRenderer(this);
}

void BochsVgaDevice::boshWrite(u16 index, u16 data) {
    arch.io->write16(VBE_DISPI_IOPORT_INDEX, index);
    arch.io->write16(VBE_DISPI_IOPORT_DATA, data);
}

u16 BochsVgaDevice::boshRead(u16 index) {
    arch.io->write16(VBE_DISPI_IOPORT_INDEX, index);
    return arch.io->read8(VBE_DISPI_IOPORT_DATA);
}

void BochsVgaDevice::boshDisabled() {
    boshWrite(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_DISABLED);
}

void BochsVgaDevice::boshEnabled() {
    boshWrite(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_ENABLED | VBE_DISPI_LFB_ENABLED);
}

void BochsVgaDevice::setResolution(u16 nwidth, u16 nheight) {
    boshDisabled();
    boshWrite(VBE_DISPI_INDEX_XRES, nwidth);
    boshWrite(VBE_DISPI_INDEX_YRES, nheight);
    boshWrite(VBE_DISPI_INDEX_BPP, 32);
    boshEnabled();
    width  = nwidth;
    height = nheight;
}

u8 *BochsVgaDevice::getFrameBuffer() {
    return frameBuffer;
}

bool BochsVgaDevice::setMode(const VideoMode &m) {
    if (!present) return false;
    if (m.bpp != 32) return false;
    setResolution((u16) m.width, (u16) m.height);
    entry.width  = width;
    entry.height = height;
    entry.pitch  = width * 4;
    return true;
}

void BochsVgaDevice::listModes(List<VideoMode*> &out) {
    static VideoMode m1 = {  640,  480, 32, 60 };
    static VideoMode m2 = {  800,  600, 32, 60 };
    static VideoMode m3 = { 1024,  768, 32, 60 };
    out.add(&m1);
    out.add(&m2);
    out.add(&m3);
}
