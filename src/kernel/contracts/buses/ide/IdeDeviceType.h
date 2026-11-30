#ifndef IDEDEVICETYPE_H
#define IDEDEVICETYPE_H

//Tipo de dispositivo en el bus IDE — determina el protocolo aplicable.
//Contrato puro: solo clasificación, sin interfaz. Consumido por drivers que
//matchean IIdeDevice por tipo (IdeDiskDriver → Ata, IdeAtapiCdDriver → Atapi).
enum class IdeDeviceType {
    Ata,     //ATA HDD/SSD  — usa IdeAtaProtocol
    Atapi    //ATAPI CDROM  — usa IdeAtapiProtocol
};

#endif
