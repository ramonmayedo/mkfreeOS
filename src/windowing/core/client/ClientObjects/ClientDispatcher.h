#ifndef CLIENTDISPATCHER_H
#define CLIENTDISPATCHER_H
#include <pthread.h>

//Cola de tareas thread-safe drenada desde el main/UI thread. Base del
//protocolo "todas las mutaciones del arbol de widgets corren en un solo
//thread" — los workers (timers, shell reader, IO) no tocan estado UI
//directamente, sino que postean tareas aca y el main las ejecuta en
//su proxima iteracion del event loop.
//
//Producer: cualquier thread llama post(fn, arg). El fn se ejecutara en
//el main thread eventualmente.
//Consumer: el main llama drain() en cada iteracion de su event loop.
//Los fn corren fuera del lock — post durante drain no bloquea.
//
//El wake del main (para que salga del recvServerMsg) NO es responsabilidad
//de esta clase. El caller de post() debe encargarse (via PosixClientRuntime
//que dispara el CClient::wake).
class ClientDispatcher {
public:
    typedef void (*TaskFn)(void*);

    ClientDispatcher();
    ~ClientDispatcher();

    //Enqueue desde cualquier thread. Thread-safe. Copia solo el par (fn, arg)
    //— no owna el arg; el caller o el propio fn se encargan del lifetime.
    void post(TaskFn fn, void* arg);

    //Drena TODAS las tareas pendientes (swap-and-run pattern). Los fn corren
    //fuera del lock, asi que un fn puede postear mas tareas sin deadlock;
    //las nuevas quedan para el proximo drain(). Retorna cuantas ejecuto.
    int  drain();

    //Snapshot sin lock — solo heuristica ("hay algo pendiente?").
    bool hasPending() const { return _count > 0; }

private:
    struct Task { TaskFn fn; void* arg; Task* next; };
    Task*           _head;
    Task*           _tail;
    volatile int    _count;   //volatile: leido sin lock desde hasPending
    pthread_mutex_t _mutex;
};

#endif
