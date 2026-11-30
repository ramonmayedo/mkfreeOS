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

#ifndef X86CPUINFO_H
#define X86CPUINFO_H
#include "../../defines/types.h"
#include "includes/CpuTypes.h"
#include "Smp.h"
#include "X86CpuDevice.h"

class X86CpuInfo {
public:
    X86CpuInfo();
    void initialized();
    u8* getcpuVendor();
    void readMSR(u32 &low, u32 &high, u32 msr);
    void writeMSR(u32 low, u32 high, u32 msr);
    FeaturesEDX getcpuFeaturesEDX();
    FeaturesECX getcpuFeaturesECX();
    Cpus * operator[](int index);
    Cpus * getCpu(int lapicId);
    void initializedCpus();
    Smp         smp;
    u32          countCpus;
    X86CpuDevice cpuDevice;
private:
    u8* cpuVendor[13];           //Nombre del fabricante del procesador
    FeaturesEDX cpuFeaturesEDX; //Características de la CPU
    FeaturesECX cpuFeaturesECX; //Características de la CPU solo CPU modernas
    Cpus cpus[10];              //Registros unicos en cada CPU. TSS,GDT,...
protected:
    void getCPUId();
};

#endif

