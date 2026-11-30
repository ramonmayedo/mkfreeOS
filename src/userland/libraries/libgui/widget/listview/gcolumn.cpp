#include "gcolumn.h"
#include <string.h>

GColumnModel::GColumnModel()
    : _sortAsc(true) {
}

GColumnModel::~GColumnModel() {
    for (int i = 0; i < _columns.count(); i++)
        delete _columns.getItem(i);
}

void GColumnModel::addColumn(const char* id, const char* title,
                             int width, int alignment) {
    GColumn* col  = new GColumn();
    col->id        = id;
    col->title     = title;
    col->width     = width;
    col->visible   = true;
    col->order     = _columns.count();  // orden = índice de inserción
    col->alignment = alignment;
    col->xOffset   = 0;
    _columns.add(col);
}

int GColumnModel::columnCount() const {
    return _columns.count();
}

GColumn* GColumnModel::column(int physIdx) const {
    if (physIdx < 0 || physIdx >= _columns.count()) return 0;
    return _columns.getItem(physIdx);
}

GColumn* GColumnModel::columnById(const char* id) const {
    for (int i = 0; i < _columns.count(); i++) {
        GColumn* c = _columns.getItem(i);
        if (c && strcmp(c->id.c_str(), id) == 0) return c;
    }
    return 0;
}

void GColumnModel::computeLayout() {
    // Acumula xOffset en orden ascendente de .order, solo columnas visibles.
    // Para MVP las columnas están en orden de inserción y todas son visibles,
    // así que basta un barrido lineal una vez ordenadas por .order.
    // Usamos bubble-sort sobre una copia de punteros (listas cortas).
    int n = _columns.count();
    Clist<GColumn*> sorted;
    for (int i = 0; i < n; i++) sorted.add(_columns.getItem(i));

    for (int i = 0; i < n - 1; i++)
        for (int j = 0; j < n - 1 - i; j++) {
            GColumn* a = sorted.getItem(j);
            GColumn* b = sorted.getItem(j + 1);
            if (a && b && a->order > b->order) {
                sorted.setItem(j,     b);
                sorted.setItem(j + 1, a);
            }
        }

    int x = 0;
    for (int i = 0; i < n; i++) {
        GColumn* c = sorted.getItem(i);
        if (!c || !c->visible) continue;
        c->xOffset = x;
        x += c->width;
    }
}

int GColumnModel::visibleCount() const {
    int cnt = 0;
    for (int i = 0; i < _columns.count(); i++) {
        GColumn* c = _columns.getItem(i);
        if (c && c->visible) cnt++;
    }
    return cnt;
}

GColumn* GColumnModel::visibleColumn(int displayIdx) const {
    // Busca la columna con .order == displayIdx entre las visibles.
    // Para MVP donde order == physIdx, esto es O(n) pero listas cortas.
    for (int i = 0; i < _columns.count(); i++) {
        GColumn* c = _columns.getItem(i);
        if (c && c->visible && c->order == displayIdx) return c;
    }
    return 0;
}

int GColumnModel::totalWidth() const {
    int w = 0;
    for (int i = 0; i < _columns.count(); i++) {
        GColumn* c = _columns.getItem(i);
        if (c && c->visible) w += c->width;
    }
    return w;
}

void GColumnModel::setSortColumn(const char* id, bool ascending) {
    _sortId  = id;
    _sortAsc = ascending;
}
