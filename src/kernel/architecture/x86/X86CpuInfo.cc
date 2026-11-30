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

#include "X86CpuInfo.h"
#include "X86Components.h"

extern X86Components x86;
X86CpuInfo::X86CpuInfo() {
}
//CPU BP

void X86CpuInfo::initialized() {
    getCPUId();
    cpus[0].initialized = true;
    cpus[0].kstack = 0x9FFF0;
    cpuDevice.owner = this;
    cpuDevice.createBootstrapCore(&cpus[0], 0);   //BSP: LAPIC ID 0
    x86.modeProtected.initGdt(&cpus[0]);
    asm volatile("fninit");
    asm volatile("mov %%cr0, %%eax\n or $0x20, %%eax\n mov %%eax, %%cr0\n" : : : "eax");
    countCpus = 1;
}

void X86CpuInfo::getCPUId() {
//La  cadena de identificación del proveedor se devuelve en EBX, ECX, EDX 
//Ejemplo EBX = 'u' 'n' 'e' 'G', EDX = 'I' 'e' 'n' 'i', ECX = 'l' 'e' 't' 'n' 
//Es necesario informarle al compilador los cambios en los registros ebx,ecx,edx,eax y se hace leyendo todos
    asm volatile("cpuid"
                : "=a"((u32*)cpuVendor[0]), "=b"((u32*)cpuVendor[0]),
                "=d"((u32*)cpuVendor[1]), "=c"((u32*)cpuVendor[2])
                : "a"(0));
    cpuVendor[12]  = 0x0;
    int a,b;
    asm volatile("cpuid"
                :"=a"(a), "=b"(b),
                "=d"(cpuFeaturesEDX), "=c"(cpuFeaturesECX)
                : "a"(1));
}

u8* X86CpuInfo::getcpuVendor() {
    return (u8*)cpuVendor;
}

void X86CpuInfo::readMSR(u32 &low, u32 &high, u32 msr) {
    asm volatile("rdmsr"
                : "=a"(low), "=d"(high)
                : "c"(msr));
}

void X86CpuInfo::writeMSR(u32 low, u32 high, u32 msr) {
    asm volatile("wrmsr" : "=b"(low) : "a"(low), "d"(high), "c"(msr));
}

FeaturesECX X86CpuInfo::getcpuFeaturesECX() {
    return cpuFeaturesECX;
}

FeaturesEDX X86CpuInfo::getcpuFeaturesEDX() {
    return cpuFeaturesEDX;
}

Cpus* X86CpuInfo::operator[](int index) {
    if (index >= 10)
        return &cpus[9];
    return &cpus[index];
}

Cpus* X86CpuInfo::getCpu(int lapicId) {
    for (int i = 0; i < countCpus; i++)
        if (cpus[i].entryProcessor->localApicId == lapicId)
            return &cpus[i];
    return 0;
}

void X86CpuInfo::initializedCpus() {
    int countPro = smp.getcountProcessador();
    if (countPro > 1) {
        for (int i = 1; i < countPro; i++) {
            cpus[countCpus].entryProcessor = smp.getProcessador(i);
            x86.modeProtected.initGDTCpus(&cpus[countCpus]);
            if (x86.intHandler.initializedCPUs(&cpus[countCpus])) {
                cpus[countCpus].initialized = true;
                //cpus[countCpus].run = 0;   // campo eliminado de Cpus
                cpuDevice.addCore(&cpus[countCpus], cpus[countCpus].entryProcessor->localApicId);
                countCpus++;
            }
        }
    }
    cpuDevice.markTopologyComplete();
}