#ifndef ILISTMODEL_H
#define ILISTMODEL_H
#include "fileitem.h"
#include "../../basics/cstring.h"

// Interfaz genérica de modelo para GListView.
// count() e item() son obligatorios. data() y sort() tienen implementación
// por defecto para que los modelos existentes sigan compilando sin cambios.
class IListModel {
public:
    virtual ~IListModel() {}
    virtual int             count()         const = 0;
    virtual const FileItem* item(int index) const = 0;

    // Valor de celda (row, columnId) como texto de presentación.
    // Usado por vmDetails cuando hay un GColumnModel asociado.
    virtual string data(int row, const char* columnId) const;

    // Reordena los items por la columna dada. El llamador invoca
    // GListView::refresh() después para propagar el cambio.
    virtual void sort(const char* columnId, bool ascending);
};

#endif
