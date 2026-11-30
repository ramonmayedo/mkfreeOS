#ifndef ISEMAPHORE_H
#define ISEMAPHORE_H

class ISemaphore {
public:
    virtual ~ISemaphore() {}
    virtual void wait() = 0;   //bloqueante — decrementa o espera
    virtual void post() = 0;   //senala / incrementa
};

#endif
