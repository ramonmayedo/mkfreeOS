#ifndef DEVICENAMESPACE_H
#define DEVICENAMESPACE_H
#include "../../contracts/filesystem/IVirtualMount.h"
//#include "../../storage/filesystem/IVirtualMount.h"   // → contracts/filesystem/

class VirtualFileSystem;

//Mount "dev/" — envuelve DeviceManager para exponerlo al VFS. open(path)
//sirve cinco casos:
//  - path == ""                → directorio raiz (categorias)
//  - path == "<cat>/"          → directorio de categoria
//  - path == "<cat>/<dev>"     → handle del device
//  - path == "<cat>/<dev>/"    → directorio del device (sub-recursos)
//  - path == "<cat>/<dev>/sub" → sub-recurso (ej: "info")
class DeviceNamespace : public IVirtualMount {
public:
    void initialize(VirtualFileSystem* fs);
    const char* getName() override { return "dev"; }
    IProcessHandleObject* open(const char* path, int flags) override;
};

#endif
