#include "LocalTimerService.h"
#include <interface/IClientRuntime.h>
#include <unistd.h>   //msleep — mkfreeOS libc

LocalTimerService::LocalTimerService(IClientRuntime* runtime) : _next(0), _runtime(runtime) {
    for (int i = 0; i < MAX; i++) _entries[i].active = false;
}

LocalTimerService::~LocalTimerService() {
    //Marcar todos como inactive para que los threads salgan al proximo despertar.
    //No esperamos join — el proceso muere y arrastra los pthreads detached.
    for (int i = 0; i < MAX; i++) _entries[i].active = false;
}

int LocalTimerService::addTimer(int intervalMs, TimerFn cb, void* arg, bool periodic) {
    if (_next >= MAX) return -1;
    int id = _next++;
    _entries[id].callback   = cb;
    _entries[id].arg        = arg;
    _entries[id].intervalMs = intervalMs;
    _entries[id].periodic   = periodic;
    _entries[id].active     = true;
    _runtime->spawnDetached(threadEntry, &_entries[id]);
    return id;
}

void LocalTimerService::cancelTimer(int id) {
    if (id >= 0 && id < MAX) _entries[id].active = false;
}

void* LocalTimerService::threadEntry(void* p) {
    Entry* e = (Entry*) p;
    do {
        msleep(e->intervalMs);
        if (!e->active) return 0;
        if (e->callback) e->callback(e->arg);
    } while (e->periodic);
    return 0;
}
