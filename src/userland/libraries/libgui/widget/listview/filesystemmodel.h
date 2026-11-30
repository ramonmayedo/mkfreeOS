#ifndef FILESYSTEMMODEL_H
#define FILESYSTEMMODEL_H
#include "ilistmodel.h"
#include "../../basics/list.h"
#include "../../basics/cstring.h"

// Modelo de sistema de ficheros para GListView.
// Lee un directorio con opendir/readdir y expone cada entrada como FileItem.
// Ordena: directorios primero (A-Z), luego ficheros (A-Z).
// Owna todos los FileItem* de _items y el GIcon* _folderIcon.
class FileSystemModel : public IListModel {
public:
    FileSystemModel();
    ~FileSystemModel();

    // Carga el directorio indicado. Borra el contenido anterior.
    // Retorna false si el path no existe o no se puede abrir.
    bool        setPath(const char* path);
    const char* path()  const;

    // IListModel
    int             count()                              const override;
    const FileItem* item(int index)                      const override;
    string          data(int row, const char* columnId)  const override;
    void            sort(const char* columnId, bool ascending)  override;

private:
    string           _path;
    Clist<FileItem*> _items;       // owned
    GIcon*           _folderIcon;  // owned; compartido entre todos los dirs

    void clear();
    void load();
};

#endif
