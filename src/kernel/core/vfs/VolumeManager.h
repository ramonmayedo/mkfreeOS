#ifndef VOLUMEMANAGER_H
#define VOLUMEMANAGER_H
#include "../../contracts/filesystem/IFileSystem.h"
#include "VolumeMount.h"

class IProcessHandleObject;

#define MAX_UNI       24
#define MEDIA_BUSY    0x1
#define MEDIA_FAT32   0xC

//Entrada en la tabla de volumenes montados. `fs` es el driver polimorfico
//(vive detras de IFileSystem); es el UNICO campo que se necesita para
//despachar operaciones.
struct Media {
    char         letter;
    char         flags;
    int          type;
    IFileSystem *fs;
    int          idDisk;
    int          offsetSectorPartition;
};

//Manager de volumenes montados. Mount/resolve/Create/Mkdir/Delete/Rename/
//selectVolume/getInfoVolume + tabla media[MAX_UNI]. NO habla directo con el
//VFS — los mounts VolumeMount (uno por letra) le consultan
//como backend.
class VolumeManager {
public:
    VolumeManager();
    void initialize();

    //Registra un driver de FS ya construido. Quien construye es FsManager.
    int mount(IFileSystem* fs);

    //Path "L/rest" -> (IFileSystem*, "rest"). *subPath queda apuntando a
    //fullPath+2. Retorna 0 si el volumen no existe.
    IFileSystem* resolve(const char* fullPath, const char** subPath);

    //Ops por path — thin forwarders al FS del volumen resuelto.
    bool Create(const char* path);
    bool Mkdir (const char* path);
    bool Delete(const char* path);
    bool Rename(const char* from, const char* to);

    //Volumen
    int          selectVolume (char letter);
    VolumeInfo* getInfoVolume(char letter);

private:
    Media       media [MAX_UNI];
    VolumeMount mounts[MAX_UNI];   //IVirtualMount por letra — auto-registrado en mount()
    int    mediaOcuped;
    int    mediaFree;
    int    indexFree;
    int    getIndexMedia(char letter);
};

#endif
