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

#include "RegisterVga.h"
#include "../../../architecture/arch.h"
//#include "../../../architecture/x86/x86.h"

extern Arch arch;
//extern X86Components x86;

RegisterVga::RegisterVga() {
    
}

void RegisterVga::writeMiscellaneousOutput(u8 amiscellaneousOutput) {
    ioWriteByte(WriteMiscellaneousOutput, amiscellaneousOutput);
}

u8 RegisterVga::readMiscellaneousOutput() {
    return ioReadByte(ReadMiscellaneousOutput);
}

void RegisterVga::writeCRTRegister(u8 aregisterIndex,u8 avalue){
    ioWriteByte(CRTControllerIndexColor, aregisterIndex);
    ioWriteByte(CRTControllerDataColor, avalue);
}

u8 RegisterVga::readCRTRegister(u8 aregisterIndex){
   ioWriteByte(CRTControllerIndexColor, aregisterIndex);
   return ioReadByte(CRTControllerDataColor);   
}

void RegisterVga::writeRegisterSequency(u8 aregisterIndex,u8 avalue){
    ioWriteByte(SequencerIndex, aregisterIndex);
    ioWriteByte(SequencerData, avalue); 
}

u8 RegisterVga::readRegisterSequency(u8 aregisterIndex) {
    ioWriteByte(SequencerIndex, aregisterIndex);
    return ioReadByte(SequencerData);
}

void RegisterVga::writeGraphicsControllerData(u8 aregisterIndex, u8 avalue) {
    ioWriteByte(GraphicsControllerIndex, aregisterIndex);
    ioWriteByte(GraphicsControllerData, avalue);
}

u8 RegisterVga::readGraphicsControllerData(u8 aregisterIndex) {
    ioWriteByte(GraphicsControllerIndex, aregisterIndex);
    return ioReadByte(GraphicsControllerData);
}

void RegisterVga::writePalette(u8 aregisterIndex, u8 avalue) {
     ioReadByte(FeatureControlWriteColour);
     ioWriteByte(AttributeControllerWriteIndexData, aregisterIndex);
     ioWriteByte(AttributeControllerWriteIndexData, avalue);
}

u8 RegisterVga::readPalette(u8 aregisterIndex) {
    ioReadByte(FeatureControlWriteColour);
    ioWriteByte(AttributeControllerWriteIndexData, aregisterIndex);
    return ioReadByte(AttributeControllerReadData);
}

void RegisterVga::setDACMask(u8 aDACMask) {
    ioWriteByte(DACMask, aDACMask);
}

u8 RegisterVga::getDACMask() {
    return ioReadByte(DACMask);
}

void RegisterVga::vgaSetPalette(int index, int r, int g, int b) {
    ioWriteByte(0x3C8, index);
    ioWriteByte(0x3C9, r);
    ioWriteByte(0x3C9, g);
    ioWriteByte(0x3C9, b);
}


u8 RegisterVga::ioReadByte(u32 aport) {
    return arch.io->read8(aport);
    //return x86.port.inb(aport);
}

void RegisterVga::ioWriteByte(u32 aport, u8 abyte) {
    arch.io->write8(aport, abyte);
    //x86.port.outb(aport, abyte);
}

