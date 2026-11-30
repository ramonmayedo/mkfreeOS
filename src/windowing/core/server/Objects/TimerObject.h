#ifndef TIMEROBJECT_H
#define TIMEROBJECT_H
#include "IServerObject.h"

class TimerServer;

//Handle per-cliente que envuelve un timer. Fase 1: solo lifecycle
//(destroy borra el timer via TimerServer). Fase 3 llenara command()
//con TIMER_SET_INTERVAL / TIMER_RESET / etc.
class TimerObject : public IServerObject {
public:
    TimerObject(int tid, TimerServer* ts);
    int  command(int opcode, const void* data, int size) override;
    const char* typeName() const override { return "timer"; }

    int timerId() const { return _tid; }

protected:
    void destroy() override;

private:
    int          _tid;
    TimerServer* _ts;   //NOT owned
};

#endif
