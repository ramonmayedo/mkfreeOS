#ifndef FILEITEM_H
#define FILEITEM_H
#include "../../basics/cstring.h"
#include "../../basics/gicon.h"

typedef unsigned long long uint64_t;

// Ítem de dato para el ListView. Agnóstico al origen: fichero, contacto, canción, etc.
// GIcon* no owned — lo owna el modelo (IListModel) que creó este ítem.
struct FileItem {
    string   name;
    GIcon*   icon;      // no owned; null = sin icono
    bool     isFolder;
    uint64_t size;      // bytes; 0 para directorios
    uint64_t date;      // timestamp; 0 si desconocido
};

#endif
