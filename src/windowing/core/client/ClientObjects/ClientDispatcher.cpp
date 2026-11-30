#include "ClientDispatcher.h"

ClientDispatcher::ClientDispatcher()
    : _head(0), _tail(0), _count(0) {
    pthread_mutex_init(&_mutex, 0);
}

ClientDispatcher::~ClientDispatcher() {
    //Libera cualquier tarea residual — el owner del arg se pierde, pero al
    //dtor no queda nadie para ejecutarla asi que tirarla es lo correcto.
    Task* t = _head;
    while (t) { Task* n = t->next; delete t; t = n; }
    pthread_mutex_destroy(&_mutex);
}

void ClientDispatcher::post(TaskFn fn, void* arg) {
    if (!fn) return;
    Task* t = new Task{ fn, arg, 0 };
    pthread_mutex_lock(&_mutex);
    if (_tail) _tail->next = t;
    else       _head = t;
    _tail = t;
    _count++;
    pthread_mutex_unlock(&_mutex);
}

int ClientDispatcher::drain() {
    //Swap-and-run: mover toda la lista a locales bajo lock, procesar afuera.
    //Otros threads pueden post() durante el proceso sin bloquear; sus tareas
    //quedan para el proximo drain (evita starvation del producer y permite
    //re-entrancia — un fn que postea otra fn no deadlock-ea).
    pthread_mutex_lock(&_mutex);
    Task* head = _head;
    _head = 0;
    _tail = 0;
    int drained = _count;
    _count = 0;
    pthread_mutex_unlock(&_mutex);

    int n = 0;
    while (head) {
        Task* next = head->next;
        head->fn(head->arg);
        delete head;
        head = next;
        n++;
    }
    (void) drained;   //ya lo tenemos en n
    return n;
}
