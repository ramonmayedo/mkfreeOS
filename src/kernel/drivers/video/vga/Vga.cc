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

#include "Vga.h"
#include "../../../device/system/video/VideoDeviceObject.h"
#include "../../../graphics/renderer/CpuRenderer.h"

extern u8 lucidaConsoleFont;
extern u8 systemByteFont;
extern u32 difault_vga_palette;

void* Vga::queryInterface(u32 iid) {
    if (iid == IID_VIDEO)           return static_cast<IVideoDevice*>(this);
    if (iid == IID_DEVICE_EXPORT)     return static_cast<IDeviceExport*>(this);
    if (iid == IID_HANDLE_PROVIDER) return static_cast<IProcessHandleProvider*>(this);
    return 0;
}

IProcessHandleObject* Vga::createHandle() {
    return new VideoDeviceObject(this);
}

IRenderer* Vga::createRenderer() {
    return new CpuRenderer(this);
}

Vga::Vga() {
    mode = 0;
    populateEntry();
}

void Vga::populateEntry() {
    //Poblado inicial — VGA text 80x25. setMode(...) actualiza estos campos
    //cuando se cambia a un modo grafico.
    entry.kind        = VIDEO_TEXT;
    entry.width       = 80;
    entry.height      = 25;
    entry.bpp         = 4;
    entry.framebuffer = (void*) RAM_SCREEN;     //0xB8000
    entry.pitch       = 80 * 2;                 //2 bytes por celda
}

void Vga::setConfiguration(ModeVideo *aconfiguration) {
    configuration = aconfiguration;
    registerVGA.writeMiscellaneousOutput(configuration->MiscellaneousOutput);
    writeRegisterSequency(aconfiguration);
    registerVGA.writeCRTRegister(VerticalRetraceEndRegisterIndex, aconfiguration->VerticalRetraceEnd);
    WriteCRTCRegisters(aconfiguration);
    WriteGraphicsRegisters(aconfiguration);
    WriteAttributeRegisters(aconfiguration);
    clearDisplay();
    UnblankAndLock();
}

void Vga::clearDisplay() {
    u8 *dir = (u8*) frameBuffer;
    int maxPixel = configuration->width * configuration->height;
    for (int i = 0; i < maxPixel; i++)
         dir[i] = 0x00;
}

void Vga::writeRegisterSequency(ModeVideo *aconfiguration) {
    registerVGA.writeRegisterSequency(ResetRegisterIndex, aconfiguration->Reset);
    registerVGA.writeRegisterSequency(ClockingModeRegisterIndex, aconfiguration->ClockingMode);
    registerVGA.writeRegisterSequency(MapMaskRegisterIndex, aconfiguration->MapMask);
    registerVGA.writeRegisterSequency(CharacterMapSelectRegisterIndex, aconfiguration->CharacterMapSelect);
    registerVGA.writeRegisterSequency(SequencerMemoryModeRegisterIndex, aconfiguration->SequencerMemoryMode);
}

void Vga::WriteCRTCRegisters(ModeVideo *aconfiguration) {
    registerVGA.writeCRTRegister(HorizontalTotalRegisterIndex, aconfiguration->HorizontalTotal);
    registerVGA.writeCRTRegister(EndHorizontalDisplayRegisterIndex, aconfiguration->EndHorizontalDisplay);
    registerVGA.writeCRTRegister(StartHorizontalBlankingRegisterIndex, aconfiguration->StartHorizontalBlanking);
    registerVGA.writeCRTRegister(EndHorizontalBlankingRegisterIndex, aconfiguration->EndHorizontalBlanking);
    registerVGA.writeCRTRegister(StartHorizontalRetraceRegisterIndex, aconfiguration->StartHorizontalRetrace);
    registerVGA.writeCRTRegister(EndHorizontalRetraceRegisterIndex, aconfiguration->EndHorizontalRetrace);
    registerVGA.writeCRTRegister(VerticalTotalRegisterIndex, aconfiguration->VerticalTotal);
    registerVGA.writeCRTRegister(OverflowRegisterIndex, aconfiguration->Overflow);
    registerVGA.writeCRTRegister(PresetRowScanRegisterIndex, aconfiguration->PresetRowScan);
    registerVGA.writeCRTRegister(MaximumScanLineRegisterIndex, aconfiguration->MaximumScanLine);
    registerVGA.writeCRTRegister(CursorStartRegisterIndex, aconfiguration->CursorStart);
    registerVGA.writeCRTRegister(CursorEndRegisterIndex, aconfiguration->CursorEnd);
    registerVGA.writeCRTRegister(StartAddressHighRegisterIndex, aconfiguration->StartAddressHigh);
    registerVGA.writeCRTRegister(StartAddressLowRegisterIndex, aconfiguration->StartAddressLow);
    registerVGA.writeCRTRegister(CursorLocationHighRegisterIndex, aconfiguration->CursorLocationHigh);
    registerVGA.writeCRTRegister(CursorLocationLowRegisterIndex, aconfiguration->CursorLocationLow);
    registerVGA.writeCRTRegister(VerticalRetraceStartRegisterIndex, aconfiguration->VerticalRetraceStart);
    //registerVGA.writeCRTRegister(VerticalRetraceEndRegisterIndex, averticalRetraceEndValue);
    registerVGA.writeCRTRegister(VerticalDisplayEndRegisterIndex, aconfiguration->VerticalDisplayEnd);
    registerVGA.writeCRTRegister(OffsetRegisterIndex, aconfiguration->Offset);
    registerVGA.writeCRTRegister(UnderlineLocationRegisterIndex, aconfiguration->UnderlineLocation);
    registerVGA.writeCRTRegister(StartVerticalBlankingRegisterIndex, aconfiguration->StartVerticalBlanking);
    registerVGA.writeCRTRegister(EndVerticalBlankingRegisterIndex, aconfiguration->EndVerticalBlanking);
    registerVGA.writeCRTRegister(CRTCModeControlRegisterIndex, aconfiguration->CRTCModeControl);
    registerVGA.writeCRTRegister(LineCompareRegisterIndex, aconfiguration->LineCompare);
}

void Vga::WriteGraphicsRegisters(ModeVideo *aconfiguration) {
    registerVGA.writeGraphicsControllerData(SetResetRegisterIndex, aconfiguration->SetReset);
    registerVGA.writeGraphicsControllerData(EnableSetResetRegisterIndex, aconfiguration->EnableSetReset);
    registerVGA.writeGraphicsControllerData(ColourCompareRegisterIndex, aconfiguration->ColourCompare);
    registerVGA.writeGraphicsControllerData(DataRotateRegisterIndex, aconfiguration->DataRotate);
    registerVGA.writeGraphicsControllerData(ReadMapSelectRegisterIndex, aconfiguration->ReadMapSelect);
    registerVGA.writeGraphicsControllerData(GraphicsModeRegisterIndex, aconfiguration->GraphicsMode);
    registerVGA.writeGraphicsControllerData(MiscellaneousGraphicsRegisterIndex, aconfiguration->MiscellaneousGraphics);
    registerVGA.writeGraphicsControllerData(ColourDontCareRegisterIndex, aconfiguration->ColourDontCare);
    registerVGA.writeGraphicsControllerData(BitMaskRegisterIndex, aconfiguration->BitMask);
}

void Vga::WriteAttributeRegisters(ModeVideo *aconfiguration) {
    registerVGA.writePalette(Palette0RegisterIndex, aconfiguration->Palette0);
    registerVGA.writePalette(Palette1RegisterIndex, aconfiguration->Palette1);
    registerVGA.writePalette(Palette2RegisterIndex, aconfiguration->Palette2);
    registerVGA.writePalette(Palette3RegisterIndex, aconfiguration->Palette3);
    registerVGA.writePalette(Palette4RegisterIndex, aconfiguration->Palette4);
    registerVGA.writePalette(Palette5RegisterIndex, aconfiguration->Palette5);
    registerVGA.writePalette(Palette6RegisterIndex, aconfiguration->Palette6);
    registerVGA.writePalette(Palette7RegisterIndex, aconfiguration->Palette7);
    registerVGA.writePalette(Palette8RegisterIndex, aconfiguration->Palette8);
    registerVGA.writePalette(Palette9RegisterIndex, aconfiguration->Palette9);
    registerVGA.writePalette(Palette10RegisterIndex, aconfiguration->Palette10);
    registerVGA.writePalette(Palette11RegisterIndex, aconfiguration->Palette11);
    registerVGA.writePalette(Palette12RegisterIndex, aconfiguration->Palette12);
    registerVGA.writePalette(Palette13RegisterIndex, aconfiguration->Palette13);
    registerVGA.writePalette(Palette14RegisterIndex, aconfiguration->Palette14);
    registerVGA.writePalette(Palette15RegisterIndex, aconfiguration->Palette15);
    registerVGA.writePalette(AttributeModeControlRegisterIndex, aconfiguration->AttributeModeControl);
    registerVGA.writePalette(OverscanColourRegisterIndex, OverscanColourRegisterIndex);
    registerVGA.writePalette(ColourPlaneEnableRegisterIndex, aconfiguration->ColourPlaneEnable);
    registerVGA.writePalette(HorizontalPixelPanningRegisterIndex, aconfiguration->HorizontalPixelPanning);
    registerVGA.writePalette(ColourSelectRegisterIndex, aconfiguration->ColourSelect);
}

void Vga::UnblankAndLock() {
    registerVGA.ioReadByte(0x3C0 + 0x1A);
    registerVGA.ioWriteByte(0x3C0, 0x20);
}

void Vga::setdefaultVGApalette(u32 *avga256_24bit) {
    vgaPalette = avga256_24bit;
    for (int index = 0; index < 256; index++) {
        int value = vgaPalette[index];
        registerVGA.vgaSetPalette(index, (value >> 18)&0x3f, (value >> 10)&0x3f, (value >> 2)&0x3f);
    }
}

void Vga::setFont(ModeVideo *aconfiguration, u8 *afont) {
    registerVGA.writeRegisterSequency(ResetRegisterIndex, 0x01); // seq reset
    registerVGA.writeRegisterSequency(MapMaskRegisterIndex, 0x04); // image plane 2
    registerVGA.writeRegisterSequency(SequencerMemoryModeRegisterIndex, 0x07); // disable odd/even in sequencer
    registerVGA.writeRegisterSequency(ResetRegisterIndex, 0x03); // seq reset 

    registerVGA.writeGraphicsControllerData(ReadMapSelectRegisterIndex, 0x02); // read select plane 2
    registerVGA.writeGraphicsControllerData(GraphicsModeRegisterIndex, 0x00); // odd/even disabled
    registerVGA.writeGraphicsControllerData(MiscellaneousGraphicsRegisterIndex, 0x00); // memory map select A0000h-BFFFFh

    for (int i = 0; i < aconfiguration->mapFontSize; i += 16)
        for (int j = 0; j < aconfiguration->fontSize; j++)
             ((volatile u8*) 0xA0000)[2 * i + j] = afont[i + j];

    registerVGA.writeRegisterSequency(ResetRegisterIndex, 0x01); // seq reset            
    registerVGA.writeRegisterSequency(MapMaskRegisterIndex, 0x03); // image planes 0 and 1
    registerVGA.writeRegisterSequency(CharacterMapSelectRegisterIndex, 0x00); // character sets 0
    registerVGA.writeRegisterSequency(SequencerMemoryModeRegisterIndex, 0x02); // plain 64 kb memory layout, with odd/even for text      
    registerVGA.writeRegisterSequency(ResetRegisterIndex, 0x03); // seq reset         

    registerVGA.writeGraphicsControllerData(ColourCompareRegisterIndex, 0x00); // no color compare
    registerVGA.writeGraphicsControllerData(DataRotateRegisterIndex, 0x00); // no rotate
    registerVGA.writeGraphicsControllerData(ReadMapSelectRegisterIndex, 0x00); // read select plane 0
    registerVGA.writeGraphicsControllerData(GraphicsModeRegisterIndex, 0x10); // odd/even enable
    registerVGA.writeGraphicsControllerData(MiscellaneousGraphicsRegisterIndex, 0x0E); // memory map select: 0xb8000   

}

void Vga::setFont(int afont) {
    EfontType font = (EfontType) afont;
    switch (font) {
        case systemByte:
        {
            setFont(configuration, &systemByteFont);
            break;
        }
        case lucidaConsole:
        {
            setFont(configuration, &lucidaConsoleFont);
            break;
        }
    }
}

int Vga::setMode(int amode) {
    if (amode ==  mode) return amode;
    EmodeVideo modeV = (EmodeVideo) amode;
    switch (modeV) {
        case t80x25x16:
        {
            configuration = (ModeVideo*) & modeText80x25x16;
            frameBuffer = (u8*)0xB8000;
            setConfiguration(configuration);
            setFont(systemByte);
            mode = amode;
            clearDisplay();
            break;
        }
        case g320x200x256:
        {
            frameBuffer = (u8*)0xA0000;
            configuration = (ModeVideo*) & mode320x200x256;
            setConfiguration(configuration);
            setdefaultVGApalette(&difault_vga_palette);
            mode = amode;
            break;
        }
        case g720x480x4:
        {
            configuration = (ModeVideo*) & mode720x480x4;
            setConfiguration(configuration);
            setdefaultVGApalette(&difault_vga_palette);
            mode = amode;
            break;
        }
    }
    return mode;
}

u8* Vga::getFrameBuffer() {
    return (u8*) 0xA0000;
}

//========== IVideoDevice overrides ==========
//Solo hardware: setMode/listModes (getEntry y mapFramebuffer son inline en el .h).
//El dibujo se hace en CpuRenderer via createRenderer(), no aqui.

bool Vga::setMode(const VideoMode &m) {
    if (m.width == 80  && m.height == 25  && m.bpp == 4) {
        setMode(t80x25x16);
        entry.kind = VIDEO_TEXT; entry.width = 80; entry.height = 25; entry.bpp = 4;
        entry.framebuffer = (void*) 0xB8000; entry.pitch = 80 * 2;
        return true;
    }
    if (m.width == 320 && m.height == 200 && m.bpp == 8) {
        setMode(g320x200x256);
        entry.kind = VIDEO_GRAPHIC; entry.width = 320; entry.height = 200; entry.bpp = 8;
        entry.framebuffer = (void*) 0xA0000; entry.pitch = 320;
        return true;
    }
    if (m.width == 720 && m.height == 480 && m.bpp == 4) {
        setMode(g720x480x4);
        entry.kind = VIDEO_GRAPHIC; entry.width = 720; entry.height = 480; entry.bpp = 4;
        entry.framebuffer = (void*) 0xA0000; entry.pitch = 720 / 2;
        return true;
    }
    return false;
}

void Vga::listModes(List<VideoMode*> &out) {
    static VideoMode m1 = {  80,  25, 4, 70 };
    static VideoMode m2 = { 320, 200, 8, 70 };
    static VideoMode m3 = { 720, 480, 4, 60 };
    out.add(&m1);
    out.add(&m2);
    out.add(&m3);
}
