#ifndef SEMAPHOREOBJECT_H
#define SEMAPHOREOBJECT_H
#include "../../contracts/object/IProcessHandleObject.h"
#include "../object/handleids.h"
#include "ISemaphoreObject.h"

class Semaphore;

//Handle per-proceso. Contiene su Semaphore privado. Refcount heredado de
//IProcessHandleObject — cero estado extra aqui. Cuando el ultimo release()
//lleva refs a 0, el destroy() heredado hace delete this, que dispara el
//destructor y libera el Semaphore.
class SemaphoreObject : public IProcessHandleObject, public ISemaphoreObject {
public:
    explicit SemaphoreObject(int initialValue);
    ~SemaphoreObject() override;

    //ISemaphoreObject
    void wait()    override;
    bool tryWait() override;
    void signal()  override;
    int  getValue() override;

    //IProcessHandleObject
    void* queryInterface(u32 iid) override;
    const char* typeName() const override { return "semaphore"; }

private:
    Semaphore* sem;
};

#endif
