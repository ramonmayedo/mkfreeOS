#ifndef FSDIRECTORYOBJECT_H
#define FSDIRECTORYOBJECT_H

#include "../../contracts/object/IProcessHandleObject.h"
#include "../../contracts/filesystem/IFileSystem.h"
#include "../object/handleids.h"
#include "IDirectoryObject.h"

//Handle per-proceso de un directorio abierto contra un IFileSystem montado
//(FAT, ISO9660). Contrapartida de File (que solo maneja archivos regulares)
//tras la separacion del path de directorio. Contiene su dirHandle privado
//del driver; el destructor lo cierra.
//
//queryInterface(IID_HANDLE_DIRECTORY) devuelve IDirectoryObject* para que
//el dispatcher despache cmfGetEntDir/cmfRewindDir sin acoplar el base a
//semantica de directorio.
class FsDirectoryObject : public IProcessHandleObject,
                          public IDirectoryObject {
public:
    FsDirectoryObject(const char *path, u32 flags);
    ~FsDirectoryObject() override;

    //IDirectoryObject
    bool readDir(FileEntry* out) override;
    bool rewind()                override;

    //IProcessHandleObject
    void* queryInterface(u32 iid) override {
        if (iid == IID_HANDLE_DIRECTORY)
            return static_cast<IDirectoryObject*>(this);
        return nullptr;
    }
    const char* typeName() const override { return "directory"; }

    int getError() { return error; }

private:
    IFileSystem *fs;
    void        *dirHandle;
    FileEntry    info;
    int          error;
};

#endif
