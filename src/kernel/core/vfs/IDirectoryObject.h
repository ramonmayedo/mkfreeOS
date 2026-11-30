#ifndef IDIRECTORYOBJECT_H
#define IDIRECTORYOBJECT_H

struct FileEntry;

//Contrato de un handle de directorio abierto. Se obtiene desde un
//IProcessHandleObject via queryInterface(IID_HANDLE_DIRECTORY). Se saca de
//IProcessHandleObject para no engordarlo con ops que solo aplican a dirs
//(paralelo a como ISemaphoreObject vive fuera del base).
class IDirectoryObject {
public:
    virtual ~IDirectoryObject() {}
    virtual bool readDir(FileEntry* out) = 0;   //siguiente entrada; false al final
    virtual bool rewind()                = 0;   //cursor al principio; false en error
};

#endif
