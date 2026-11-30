#ifndef LOCALTIMERSERVICE_H
#define LOCALTIMERSERVICE_H

class IClientRuntime;

//Servicio de timers ejecutados en threads del propio cliente. No pasa por el
//windowserver — cero round-trip por tick. Reusable por cualquier app cliente
//(terminal, notepad, fileExplorer, ...) via el CClient que la hospeda.
//
//Contrato:
// - Un thread por timer (barato en mkfree; el terminal usa 2).
// - Los callbacks corren en el thread del timer, NO en el main loop del
//   cliente. El caller es responsable de sincronizar acceso a estado
//   compartido — igual que cualquier callback background.
// - cancelTimer(id) marca inactive; el thread sale en el proximo despertar.
class LocalTimerService {
public:
    typedef void (*TimerFn)(void* arg);

    explicit LocalTimerService(IClientRuntime* runtime);
    ~LocalTimerService();

    //Retorna un id >= 0, o -1 si se llena la tabla.
    int  addTimer(int intervalMs, TimerFn cb, void* arg, bool periodic);
    void cancelTimer(int id);
    void cancelAll();   //cancela todos y espera que los callbacks en vuelo terminen

private:
    static const int MAX = 16;
    struct Entry {
        TimerFn callback;
        void*   arg;
        int     intervalMs;
        bool    periodic;
        bool    active;
    };
    Entry          _entries[MAX];
    int            _next;
    IClientRuntime* _runtime;

    static void* threadEntry(void* p);
};

#endif
