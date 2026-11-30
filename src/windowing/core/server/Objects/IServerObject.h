#ifndef ISERVEROBJECT_H
#define ISERVEROBJECT_H

//Interfaz de un objeto poseido por un cliente en su HandleTable.
//Analogo al IProcessHandleObject del kernel (fds del proceso). Cada
//recurso del cliente (Window, Timer, SharedMemory, Clipboard, ...) se
//envuelve en un IServerObject concreto que sabe destruirse y ejecutar
//comandos (ioctl-style — Fase 3).
//
//Refcount kernel-style: los objetos pueden ser compartidos por multiples
//owners (ej. varios WindowObject referenciando el mismo SharedMemoryObject).
//`retain()` incrementa; `release()` decrementa; cuando el ultimo cae a 0,
//destroy() (concreto) libera el recurso subyacente.
//
//Ctor arranca con _references=1 — el creador tiene la primera referencia.
//HandleTable::add NO llama retain() (asume esa ref inicial).
class IServerObject {
public:
    IServerObject() : _references(1) {}
    virtual ~IServerObject() {}

    virtual int  command(int opcode, const void* data, int size) = 0;
    virtual const char* typeName() const = 0;

    void retain()  { _references++; }
    void release() { _references--; if (_references == 0) destroy(); }

protected:
    //Implementacion concreta de la liberacion (shmctl, delete Window, ...).
    //Solo se invoca desde release() cuando refcount llega a 0. La subclase
    //hace `delete this` al final.
    virtual void destroy() = 0;

private:
    unsigned int _references;
};

#endif
