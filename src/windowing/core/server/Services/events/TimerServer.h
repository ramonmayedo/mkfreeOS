#ifndef TIMERSERVER_H
#define TIMERSERVER_H
#include "EventQueue.h"
#include "../interface/ISynchronization.h"

typedef int TimerId;

//Productor de TimerEvent. Solo conoce: lista de timers → EventQueue.
//Sin conocimiento de ventanas — usa WindowId (int) para el routing.
class TimerServer {
public:
    TimerServer(EventQueue* q, ISynchronization* sync);
    TimerId createTimer(int targetWindow, int intervalMs, bool periodic);
    void    destroyTimer(TimerId id);
    static void* timerThreadEntry(void* arg);
private:
    struct TimerEntry {
        TimerId id;
        int     targetWindow;
        int     intervalMs;
        int     elapsedMs;
        bool    periodic;
        bool    active;
    };
    void run();
    static const int MAX_TIMERS = 64;
    TimerEntry      _timers[MAX_TIMERS];
    int             _count;
    int             _nextId;
    EventQueue*     _queue;
    IMutex*         _mutex;   //owned
};

#endif
