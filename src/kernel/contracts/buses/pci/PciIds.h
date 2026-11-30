#ifndef PCIIDS_H
#define PCIIDS_H

//Codigos de clase estandar PCI (spec — https://wiki.osdev.org/PCI#Class_Codes).
//Contrato: solo datos del estandar. Consumido por drivers que matchean
//IPciDevice por class-code; independiente de la impl del bus PCI.
enum ePciClass {
    PCI_CLASS_UNCLASSIFIED = 0x00,
    PCI_CLASS_STORAGE      = 0x01,
    PCI_CLASS_NETWORK      = 0x02,
    PCI_CLASS_DISPLAY      = 0x03,
    PCI_CLASS_MULTIMEDIA   = 0x04,
    PCI_CLASS_MEMORY       = 0x05,
    PCI_CLASS_BRIDGE       = 0x06,
    PCI_CLASS_COMM         = 0x07,
    PCI_CLASS_SYSTEM       = 0x08,
    PCI_CLASS_INPUT        = 0x09,
    PCI_CLASS_DOCKING      = 0x0A,
    PCI_CLASS_PROCESSOR    = 0x0B,
    PCI_CLASS_SERIAL_BUS   = 0x0C,
    PCI_CLASS_WIRELESS     = 0x0D,
};

#endif
