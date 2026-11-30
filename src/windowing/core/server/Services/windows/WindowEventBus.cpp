#include "WindowEventBus.h"

WindowEventBus::WindowEventBus() {
    _listeners = new Clist<IWindowEventListener*>();
}

WindowEventBus::~WindowEventBus() {
    delete _listeners;
}

void WindowEventBus::subscribe(IWindowEventListener* listener) {
    _listeners->add(listener);
}

void WindowEventBus::publish(WindowEvent& ev) {
    for (int i = 0; i < _listeners->count(); i++)
        _listeners->getItem(i)->onWindowEvent(ev);
}
