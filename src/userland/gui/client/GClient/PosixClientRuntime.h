#ifndef POSIXCLIENTRUNTIME_H
#define POSIXCLIENTRUNTIME_H
#include <interface/IClientRuntime.h>
#include <ClientObjects/ClientDispatcher.h>
#include <pthread.h>
#include <unistd.h>

class PosixClientRuntime : public IClientRuntime {
public:
    PosixClientRuntime() : _wakeFn(0), _wakeCtx(0) {}

    void spawnDetached(void* (*fn)(void*), void* arg) override {
        pthread_t t;
        pthread_create(&t, 0, fn, arg);
        pthread_detach(t);
    }
    int32_t pid() const override { return (int32_t) getpid(); }
    int32_t tid() const override { return (int32_t) pthread_self(); }

    //---- UI-thread protocol ---------------------------------------------
    void post(void (*fn)(void*), void* arg) override {
        _dispatcher.post(fn, arg);
        //Dispara wake si esta configurado — asi el main sale del
        //recvServerMsg y llega a drainTasks pronto. Sin wake, la tarea
        //queda encolada hasta el proximo evento del server.
        if (_wakeFn) _wakeFn(_wakeCtx);
    }

    int drainTasks() override {
        return _dispatcher.drain();
    }

    void setWakeCallback(WakeFn fn, void* ctx) override {
        _wakeFn = fn;
        _wakeCtx = ctx;
    }

private:
    ClientDispatcher _dispatcher;
    WakeFn           _wakeFn;
    void*            _wakeCtx;
};

#endif
