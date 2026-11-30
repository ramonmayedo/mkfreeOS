#ifndef HANDLETABLE_H
#define HANDLETABLE_H
#include <basics/list.h>

class IServerObject;

//Tabla local de handles de un cliente. Analoga a Process::handles del
//kernel (ProcessHandleTable) — cada entry es un IServerObject que se
//libera con closeAll() cuando el cliente se desconecta.
//
//Fase 1: el `externalId` que se registra COINCIDE con el wid/timerId del
//wire actual — asi el wire no cambia. Fase 2/3 el server podra asignar
//handles locales secuenciales independientes.
//
//Solo se toca bajo g_stateMutex — sin sync propio.
class HandleTable {
public:
    HandleTable();
    ~HandleTable();

    //Registra un objeto con el id externo dado. El HandleTable pasa a ser
    //dueño del `obj` — closeAll/close llamaran obj->release() que hace
    //destroy() cuando refcount llega a 0.
    void add(int externalId, IServerObject* obj);

    //Registra sin id natural — asigna handle secuencial interno en el
    //rango AUTO_START+ (fuera de wids/tids tipicos). Retorna el handle
    //asignado. Uso: ClipboardObject y otros recursos sin id natural.
    int  addAuto(IServerObject* obj);

    //Lookup. Retorna null si no existe.
    IServerObject* get(int externalId) const;

    //Cierra un handle: obj->destroy() + remove del table. No-op si no existe.
    void close(int externalId);

    //Cierra TODOS los handles. Llamado al disconnect — libera automaticamente
    //ventanas + timers del cliente sin leaks.
    void closeAll();

private:
    struct Entry { int id; IServerObject* obj; };
    Clist<Entry*> _entries;
    //Contador para addAuto — empieza en 0x10000 (65536) para no colisionar
    //con wids/tids tipicos (asignados globalmente en rangos pequeños).
    static const int AUTO_START = 0x10000;
    int _nextAuto;
};

#endif
