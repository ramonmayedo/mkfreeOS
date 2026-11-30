#include "OutputQueue.h"
#include <memory.h>

OutMessage::OutMessage(const void* src, int alen) : bytes(0), len(alen) {
    if (alen <= 0) { len = 0; return; }
    bytes = new char[alen];
    memcpy(bytes, src, alen);
}

OutMessage::~OutMessage() {
    if (bytes) delete[] bytes;
}

OutputQueue::OutputQueue(ISynchronization* sync) {
    _mutex = sync->createMutex();
    _sem   = sync->createSemaphore(0);
}

OutputQueue::~OutputQueue() {
    _mutex->lock();
    while (!_queue.isEmty())
        delete _queue.removeFirst();
    _mutex->unlock();
    delete _mutex;
    delete _sem;
}

void OutputQueue::push(const void* bytes, int len) {
    if (len <= 0) return;
    OutMessage* msg = new OutMessage(bytes, len);
    _mutex->lock();
    _queue.add(msg);
    _mutex->unlock();
    _sem->post();
}

OutMessage* OutputQueue::pop() {
    _mutex->lock();
    if (_queue.count() == 0) {
        _mutex->unlock();
        return 0;
    }
    OutMessage* msg = _queue.removeFirst();
    _mutex->unlock();
    return msg;
}

OutMessage* OutputQueue::popBlocking() {
    _sem->wait();
    return pop();
}

void OutputQueue::shutdown() {
    _sem->post();
}
