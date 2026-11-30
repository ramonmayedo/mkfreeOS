#ifndef IPROCESSHANDLETABLE_H
#define IPROCESSHANDLETABLE_H
#include "../../defines/types.h"

class IProcessHandleObject;

//IDs reservados por convencion — evita el "3" magico del old countFiles.
//Los 3 primeros pueden mapear stdin/stdout/stderr cuando existan streams
//estandar. Todo handle asignado a usuario arranca desde HANDLE_FIRST_USER.
enum {
    HANDLE_STDIN      = 0,
    HANDLE_STDOUT     = 1,
    HANDLE_STDERR     = 2,
    HANDLE_FIRST_USER = 3,
};

//Tabla per-process de handles. Asigna IDs monotonos, guarda (id, object,
//rights, flags). close() invoca object->release() (refcount, patron Unix
//struct file f_count) y limpia la entry.
class IProcessHandleTable {
public:
    virtual ~IProcessHandleTable() {}
    virtual void initialize() = 0;
    //Registra object y retorna id asignado. rights/flags placeholder para futuro.
    virtual int  add(IProcessHandleObject* object, u32 rights = 0, u32 flags = 0) = 0;
    //Registra object en un id fijo (para slots reservados: HANDLE_STDIN/OUT/ERR).
    //Falla (retorna -1) si el id ya esta ocupado. Ajusta nextId si el id fijado
    //es >= nextId para que add() posterior nunca colisione.
    virtual int  addAt(int id, IProcessHandleObject* object, u32 rights = 0, u32 flags = 0) = 0;
    //Devuelve el objeto por id, o 0 si no existe.
    virtual IProcessHandleObject* get(int id) = 0;
    //Cierra el handle (object->release() + elimina entry). true si existia.
    virtual bool close(int id) = 0;
    //Cierra todos los handles — usado en dtor de Process.
    virtual void closeAll() = 0;
    //Retorna el siguiente id que asignaria add() — cota superior para
    //iterar handles de 0..nextHandleId()-1.
    virtual int nextHandleId() = 0;
};

#endif
