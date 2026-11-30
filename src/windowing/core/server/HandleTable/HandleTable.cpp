#include "HandleTable.h"
#include "../Objects/IServerObject.h"

HandleTable::HandleTable() : _nextAuto(AUTO_START) {}

HandleTable::~HandleTable() {
    //Salvavidas — si el owner no llamo closeAll() antes de destruirnos,
    //liberamos aqui igual (los objetos pueden estar apuntando a recursos
    //compartidos y necesitan destroy() ordenado).
    closeAll();
}

void HandleTable::add(int externalId, IServerObject* obj) {
    if (!obj || externalId < 0) return;
    Entry* e = new Entry;
    e->id  = externalId;
    e->obj = obj;
    _entries.add(e);
}

int HandleTable::addAuto(IServerObject* obj) {
    if (!obj) return -1;
    int handle = _nextAuto++;
    Entry* e = new Entry;
    e->id  = handle;
    e->obj = obj;
    _entries.add(e);
    return handle;
}

IServerObject* HandleTable::get(int externalId) const {
    for (int i = 0; i < _entries.count(); i++) {
        Entry* e = _entries.getItem(i);
        if (e && e->id == externalId) return e->obj;
    }
    return 0;
}

void HandleTable::close(int externalId) {
    for (int i = 0; i < _entries.count(); i++) {
        Entry* e = _entries.getItem(i);
        if (e && e->id == externalId) {
            if (e->obj) e->obj->release();   //obj hace delete this internamente
            delete e;
            _entries.delet(i);
            return;
        }
    }
}

void HandleTable::closeAll() {
    while (_entries.count()) {
        Entry* e = _entries.removeFirst();
        if (e) {
            if (e->obj) e->obj->release();
            delete e;
        }
    }
}
