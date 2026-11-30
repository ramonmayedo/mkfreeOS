#ifndef SMP64_H
#define SMP64_H
#include "../intel/includes/SmpTypes.h"

class Smp {
public:
    Smp();
    void initialized();
    int getcountIoApic();
    int getcountProcessador();
    EntryIoApic    *getIoPic(int index);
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

    int  getmpFloatingPointStruct();
    int  enumProcessorAndIoApic();
    bool checksum(char *ptrTable, u32 size);

    bool initFromAcpi();
    AcpiRsdp* findRsdp();
    AcpiMadt* findMadt(AcpiSdtHeader* rsdt);
    void parseMadt(AcpiMadt* madt);
    bool acpiChecksum(void* ptr, u32 size);
};

#endif
