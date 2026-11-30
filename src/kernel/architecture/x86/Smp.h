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
#ifndef SMP_H
#define SMP_H
#include "../intel/includes/SmpTypes.h"

class Smp {
public:
    Smp();
    void initialized();
    int getcountIoApic();
    int getcountProcessador();
    EntryIoApic * getIoPic(int index);
    EntryProcessor *getProcessador(int index);
    void initializedCpus();
private:
    int countProcessors;
    int countIoApic;
    char *ptrEntry;
    MpFloatingPointStruct mpFloatingPointStruct;
    MpConfigTable mpConfigTable;
    EntryProcessor entryProcessors[12];
    EntryIoApic entryIoApic[3];
    EntryProcessor *BSProcessor;

    int getmpFloatingPointStruct();
    int enumProcessorAndIoApic();
    bool checksum(char *ptrTable, u32 size);

    //Fallback ACPI MADT: si MP legacy no aparece (QEMU moderno / TCG),
    //enumera CPUs via RSDP → RSDT → MADT y rellena entryProcessors[] igual
    //que enumProcessorAndIoApic. Cero cambios en callers downstream.
    bool initFromAcpi();
    AcpiRsdp* findRsdp();
    AcpiMadt* findMadt(AcpiSdtHeader* rsdt);
    void parseMadt(AcpiMadt* madt);
    bool acpiChecksum(void* ptr, u32 size);
};

#endif

