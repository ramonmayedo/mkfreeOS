#ifndef IVIRTUALMOUNT_H
#define IVIRTUALMOUNT_H

class IProcessHandleObject;

//Punto de montaje del VFS. getName() actua como el "mount point" ("dev",
//"system", "a", ...). Las operaciones reciben la ruta YA SIN el prefijo
//del mount (p.ej. "video/primary" para el mount "system").
//
//Separacion importante:
//  - open/read/write/seek/ioctl → operan sobre objetos ABIERTOS (handles).
//  - create/mkdir/remove/rename → operan sobre el NAMESPACE del mount, no
//    sobre objetos abiertos.
//
//open() es obligatorio. Las ops de namespace son opcionales (default false
//= no soportado). Mounts read-only (dev/, system/) heredan defaults;
//mounts writable (a/, futuras b/) hacen override.
class IVirtualMount {
public:
    virtual ~IVirtualMount() {}
    virtual const char* getName() = 0;
    virtual IProcessHandleObject* open(const char* path, int flags) = 0;

    virtual bool create(const char* path)                 { (void) path; return false; }
    virtual bool mkdir (const char* path)                 { (void) path; return false; }
    virtual bool remove(const char* path)                 { (void) path; return false; }
    virtual bool rename(const char* from, const char* to) { (void) from; (void) to; return false; }
};

#endif
