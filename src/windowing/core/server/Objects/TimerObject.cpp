#include "TimerObject.h"
#include "../Services/events/TimerServer.h"

TimerObject::TimerObject(int tid, TimerServer* ts)
    : _tid(tid), _ts(ts) {}

int TimerObject::command(int /*opcode*/, const void* /*data*/, int /*size*/) {
    return -1;
}

void TimerObject::destroy() {
    if (_ts && _tid >= 0) {
        _ts->destroyTimer(_tid);
        _tid = -1;
    }
    delete this;
}
