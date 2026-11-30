#ifndef GCOLUMN_H
#define GCOLUMN_H
#include "../../basics/cstring.h"
#include "../../basics/list.h"

struct GColumn {
    string id;         // clave para IListModel::data()
    string title;      // texto que muestra GHeaderView
    int    width;      // ancho en px
    bool   visible;
    int    order;      // posición visual (0 = más a la izquierda)
    int    alignment;  // talignTopLeft / talignCenter / talignTopRight
    int    xOffset;    // calculado por GColumnModel::computeLayout()
};

// Gestiona la estructura de columnas de GListView en modo vmDetails.
// El modelo de datos (IListModel) no sabe nada de este modelo de columnas.
// GListView y GHeaderView comparten el mismo GColumnModel (not owned).
class GColumnModel {
public:
    GColumnModel();
    ~GColumnModel();

    void     addColumn(const char* id, const char* title, int width,
                       int alignment = 0);  // 0 = talignTopLeft
    int      columnCount()              const;
    GColumn* column(int physIdx)        const;   // por orden de adición
    GColumn* columnById(const char* id) const;

    // Recalcula xOffset de cada columna visible según su .order.
    // Llamar tras cualquier cambio de ancho, visibilidad u orden.
    void computeLayout();

    int      visibleCount()              const;
    GColumn* visibleColumn(int displayIdx) const; // ordenado por .order
    int      totalWidth()                const;

    // Estado de ordenación — GHeaderView lo usa para el indicador ▲/▼
    const char* sortColumnId()  const { return const_cast<string&>(_sortId).c_str(); }
    bool        sortAscending() const { return _sortAsc; }
    void        setSortColumn(const char* id, bool ascending);

private:
    Clist<GColumn*> _columns;   // owned, en orden de adición
    string          _sortId;
    bool            _sortAsc;
};

#endif
