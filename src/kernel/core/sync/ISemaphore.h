#ifndef ISEMAPHORE_H
#define ISEMAPHORE_H

//Contrato del recurso semaforo (lado kernel). Semantica clasica de counting
//semaphore: wait() decrementa y bloquea si <0; signal() incrementa y despierta
//un waiter si <=0.
class ISemaphore {
public:
    virtual ~ISemaphore() {}
    virtual void wait()    = 0;
    virtual bool tryWait() = 0;   //no bloquea: true si adquirio unidad
    virtual void signal()  = 0;
    virtual int  getValue() = 0;
};

#endif
