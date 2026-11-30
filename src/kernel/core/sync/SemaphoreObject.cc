#include "SemaphoreObject.h"
#include "Semaphore.h"

SemaphoreObject::SemaphoreObject(int initialValue) {
    sem = new Semaphore(initialValue);
}

SemaphoreObject::~SemaphoreObject() { delete sem; }

void SemaphoreObject::wait()     { sem->wait(); }
bool SemaphoreObject::tryWait()  { return sem->tryWait(); }
void SemaphoreObject::signal()   { sem->signal(); }
int  SemaphoreObject::getValue() { return sem->getValue(); }

void* SemaphoreObject::queryInterface(u32 iid) {
    if (iid == IID_HANDLE_SEMAPHORE) return static_cast<ISemaphoreObject*>(this);
    return nullptr;
}
