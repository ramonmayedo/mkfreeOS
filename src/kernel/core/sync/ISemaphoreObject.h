#ifndef ISEMAPHOREOBJECT_H
#define ISEMAPHOREOBJECT_H

//Contrato de la vista per-proceso de un semaforo. Mismo shape que ISemaphore;
//el object delega en el Semaphore que envuelve. Existe como tipo separado
//para poder hacer downcast desde IProcessHandleObject sin RTTI, via
//IProcessHandleObject::queryInterface(IID_HANDLE_SEMAPHORE).
class ISemaphoreObject {
public:
    virtual ~ISemaphoreObject() {}
    virtual void wait()    = 0;
    virtual bool tryWait() = 0;
    virtual void signal()  = 0;
    virtual int  getValue() = 0;
};

#endif
