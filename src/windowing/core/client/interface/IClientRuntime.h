#ifndef ICLIENTRUNTIME_H
#define ICLIENTRUNTIME_H
#include <stdint.h>

class IClientRuntime {
public:
    virtual ~IClientRuntime() {}
    virtual void    spawnDetached(void* (*fn)(void*), void* arg) = 0;
    virtual int32_t pid() const = 0;
    virtual int32_t tid() const = 0;  //TID del hilo llamante — varía por llamada

    //---- UI-thread protocol (Fase 1) ---------------------------------------
    //Postea una tarea que se ejecutará en el main/UI thread la próxima vez
    //que drene su cola (típicamente en el event loop de GWindowWidget::run).
    //Thread-safe: llamable desde workers (timer thread, shell reader, IO).
    //El post NO ejecuta el fn; solo lo encola. Si es urgente (necesita
    //despertar al main bloqueado en recvServerMsg), el impl dispara wake.
    virtual void    post(void (*fn)(void*), void* arg) = 0;
    //Drena todas las tareas pendientes en el thread llamante. Retorna
    //cuantas ejecuto. Llamado por el event loop del cliente.
    virtual int     drainTasks() = 0;

    //Wake callback: el runtime lo invoca tras post() para desbloquear el
    //main que esté en recvServerMsg. Owner del contexto es el caller
    //(típicamente CClient*). Setear a null desactiva el wake.
    typedef void (*WakeFn)(void* ctx);
    virtual void    setWakeCallback(WakeFn fn, void* ctx) = 0;
};

#endif
