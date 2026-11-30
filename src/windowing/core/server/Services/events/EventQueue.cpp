#include "EventQueue.h"

EventQueue::EventQueue(ISynchronization* sync) {
    _mutex = sync->createMutex();
    _sem   = sync->createSemaphore(0);
}

EventQueue::~EventQueue() {
    _mutex->lock();
    while (!_queue.isEmty())
        delete _queue.removeFirst();
    _mutex->unlock();
    delete _mutex;
    delete _sem;
}

void EventQueue::push(IEvent* ev) {
    _mutex->lock();
    _queue.add(ev);
    _mutex->unlock();
    _sem->post();
}

IEvent* EventQueue::pop() {
    _mutex->lock();
    if (_queue.count() == 0) {
        _mutex->unlock();
        return 0;
    }
    IEvent* ev = _queue.removeFirst();
    _mutex->unlock();
    return ev;
}

IEvent* EventQueue::popBlocking() {
    _sem->wait();
    return pop();
}
