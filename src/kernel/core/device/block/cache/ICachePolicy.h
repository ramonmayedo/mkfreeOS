#pragma once

#include "../../../../defines/types.h"

namespace Kernel::Cache
{

struct CacheObjectId {
    u32 device;
    u64 pageNumber;
    bool operator==(const CacheObjectId& o) const {
        return device == o.device && pageNumber == o.pageNumber;
    }
};

using Tick = u64;


// Quién solicita la página
enum class CacheOwner : u8
{
    Unknown = 0,
    Kernel,
    FileSystem,
    Driver,
    User,
    Temporary
};


// Prioridad externa
enum class CachePriority : u8
{
    Lowest = 0,
    Low,
    Normal,
    High,
    Critical
};


// Presión de memoria del sistema
enum class CachePressure : u8
{
    Normal = 0,
    LowMemory,
    Critical
};


// Características de la página
enum CacheFlags : u32
{
    CacheFlag_None      = 0,
    CacheFlag_Dirty     = 1 << 0,
    CacheFlag_Metadata  = 1 << 1,
    CacheFlag_Pinned    = 1 << 2,
    CacheFlag_Prefetch  = 1 << 3,
    CacheFlag_Used      = 1 << 4,
    //Slot reclamado por un thread pero aun no publicado como Used. Puesto por
    //SelectVictim via CAS atomico, limpiado por getOrLoadPage al asignar
    //flags=Used (materializacion completa). Invisible para findEntry
    //(chequea Used). Cierra la race donde dos threads recibian el mismo slot.
    CacheFlag_Reserved  = 1 << 5
};


// Información entregada por el subsistema superior
struct CacheHint
{
    CacheOwner    owner;
    CachePriority priority;
    s32           initialWeight;
    u32           recoveryCost;
    u32           flags;
};


// Entrada común de la tabla de cache
// Ningún algoritmo debe modificar su significado
struct CacheEntry
{
    CacheObjectId id;
    u32           bufferId;    // handle al IBlockBufferAllocator (0 = sin buffer)
    u32           blockSize;
    Tick          lastAccess;
    u32           accessCount;
    u32           flags;
    void*         policyData;
};


inline bool IsDirty(const CacheEntry& entry)
{
    return entry.flags & CacheFlag_Dirty;
}


// Resultado de inserción
enum class CacheInsertResult : u8
{
    Accepted,
    Rejected,
    AlreadyExists
};


// Resultado de selección
struct CacheVictimResult
{
    CacheEntry* entry;
    bool        valid;
};



class ICachePolicy
{
public:

    virtual ~ICachePolicy() = default;


    /*
        Inicialización del algoritmo
    */
    virtual void Initialize() = 0;



    /*
        Reserva memoria interna de la política para una entrada
        Llamado antes de Insert
    */
    virtual void AllocatePolicyData(
        CacheEntry& entry
    ) = 0;



    /*
        Libera memoria interna de la política para una entrada
        Llamado dentro de OnRemove
    */
    virtual void FreePolicyData(
        CacheEntry& entry
    ) = 0;



    /*
        Entrada de una página nueva
    */
    virtual CacheInsertResult Insert(
        CacheEntry&      entry,
        const CacheHint& hint
    ) = 0;



    /*
        Acceso normal a una página
    */
    virtual void OnAccess(
        CacheEntry& entry,
        Tick        currentTick
    ) = 0;



    /*
        Página eliminada definitivamente
    */
    virtual void OnRemove(
        CacheEntry& entry
    ) = 0;



    /*
        Devuelve candidato para expulsión
    */
    virtual CacheVictimResult SelectVictim(
        Tick currentTick
    ) = 0;



    /*
        Notificación de presión de memoria
        el algoritmo puede ajustar agresividad de expulsión
    */
    virtual void OnPressure(
        CachePressure pressure
    ) = 0;



    /*
        Mantenimiento periódico
        envejecimiento, generaciones, colas...
    */
    virtual void Maintenance(
        Tick currentTick
    ) = 0;



    /*
        Reconstrucción de estructuras internas
        cuando se cambia de algoritmo en caliente
    */
    virtual void Rebuild(
        CacheEntry* entries,
        u64         count
    ) = 0;

};

} // namespace Kernel::Cache
