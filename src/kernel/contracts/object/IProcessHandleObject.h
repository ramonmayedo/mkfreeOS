#ifndef IPROCESSHANDLEOBJECT_H
#define IPROCESSHANDLEOBJECT_H
#include "../../defines/types.h"

#define DEV_WAIT (-2)   // kernel-interno: sin datos, cmfRead duerme el thread y reintenta

//Contrato base de cualquier objeto que un proceso pueda mantener como handle.
//Interfaz POSIX generica: los defaults retornan -1 (no soportado). Los
//objetos concretos sobreescriben solo los metodos que su dispositivo permite.
//
//Ops especificas de un tipo (readDir/rewind de directorios, wait/signal de
//semaforos, ...) NO viven aqui — se exponen via queryInterface(IID_XXX)
//devolviendo la interfaz correspondiente (IDirectoryObject, ISemaphoreObject).
//
//Ciclo de vida via refcount (patron Unix struct file f_count): todo handle
//nace con references=1. Cada duplicacion (fork/dup) llama retain(); cada
//close llama release(). Cuando references llega a 0 se invoca destroy()
//(default: delete this). Un handle con destruccion especial (pool, cache)
//sobreescribe destroy().
class IProcessHandleObject {
public:
    IProcessHandleObject() : references(1) {}
    virtual ~IProcessHandleObject() {}

    int openFlags = 0;
    virtual int  waitObject()                   { return -1; }

    virtual int  read (void* buffer, u32 size)  { return -1; }
    virtual int  write(void* buffer, u32 size)  { return -1; }
    virtual int  ioctl(u32 cmd,      void* arg) { return -1; }
    virtual int  seek (int offset,   int whence){ return -1; }
    //getSize: default -1 = "no aplica" / desconocido (stream, pipe, device
    //sin tamano fijo). Handles con tamano conocido (File) hacen override.
    virtual int  getSize()                      { return -1; }

    //Downcast COM-style sin RTTI (kernel compila con -fno-rtti). Default: nada.
    //Cada handle declara los IIDs que soporta en su override (ver handleids.h).
    virtual void* queryInterface(u32 iid) { return nullptr; }

    //Nombre corto del tipo de handle — para introspection (JSON de procinfo,
    //logs, debug). Default "handle" (generico); cada concreto sobreescribe con
    //su nombre ("socket", "file", "semaphore", ...). Sin allocation: los
    //returns son literales estaticos.
    virtual const char* typeName() const { return "handle"; }

    void retain()  { references++; }
    void release() { references--; if (references == 0) destroy(); }

    //Hook que la HandleTable invoca al procesar close(fd). Default = release()
    //(equivale al comportamiento previo — cerrar solo decrementa refcount).
    //Handles con lifecycle especial (flush de output buffer, notificar detach
    //al recurso subyacente, etc.) overridean para agregar logica antes del
    //release. La proteccion contra "usar el fd tras close" la garantiza la
    //HandleTable removiendo el entry — no hace falta flag interno.
    virtual void close() { release(); }

protected:
    virtual void destroy() { delete this; }

private:
    u32 references;
};

#endif
