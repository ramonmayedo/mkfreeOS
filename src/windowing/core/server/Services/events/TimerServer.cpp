#include "TimerServer.h"
#include "Event.h"
#include <unistd.h>

TimerServer::TimerServer(EventQueue* q, ISynchronization* sync)
    : _count(0), _nextId(1), _queue(q) {
    _mutex = sync->createMutex();
    for (int i = 0; i < MAX_TIMERS; i++)
        _timers[i] = { 0, -1, 0, 0, false, false };
}

TimerId TimerServer::createTimer(int targetWindow, int intervalMs, bool periodic) {
    _mutex->lock();
    int slot = -1;
    for (int i = 0; i < _count; i++)
        if (!_timers[i].active) { slot = i; break; }
    if (slot < 0 && _count < MAX_TIMERS) slot = _count++;
    TimerId id = 0;
    if (slot >= 0) {
        id = _nextId++;
        _timers[slot] = { id, targetWindow, intervalMs, 0, periodic, true };
    }
    _mutex->unlock();
    return id;
}

void TimerServer::destroyTimer(TimerId id) {
    _mutex->lock();
    for (int i = 0; i < _count; i++)
        if (_timers[i].id == id) { _timers[i].active = false; break; }
    _mutex->unlock();
}

void* TimerServer::timerThreadEntry(void* arg) {
    ((TimerServer*) arg)->run();
    return 0;
}

void TimerServer::run() {
    const int TICK_MS = 16;
    do {
        msleep(TICK_MS);
        _mutex->lock();
        for (int i = 0; i < _count; i++) {
            if (!_timers[i].active) continue;
            _timers[i].elapsedMs += TICK_MS;
            if (_timers[i].elapsedMs >= _timers[i].intervalMs) {
                _timers[i].elapsedMs = 0;
                _queue->push(new TimerEvent(_timers[i].id, _timers[i].targetWindow));
                if (!_timers[i].periodic) _timers[i].active = false;
            }
        }
        _mutex->unlock();
    } while (1);
}
