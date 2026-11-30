#include "filesystemmodel.h"
#include <dirent.h>
#include <string.h>
#include <stdlib.h>

static string formatSize(uint64_t bytes) {
    if (bytes == 0)             { return string("0 B"); }
    if (bytes < 1024)           { string r((int)bytes);            r += " B";  return r; }
    if (bytes < 1024*1024)      { string r((int)(bytes/1024));     r += " KB"; return r; }
    if (bytes < 1024*1024*1024) { string r((int)(bytes/1024/1024));r += " MB"; return r; }
    string r((int)(bytes/1024/1024/1024)); r += " GB"; return r;
}

FileSystemModel::FileSystemModel()
    : _folderIcon(0) {
    _folderIcon = new GIcon();
    _folderIcon->load("a/system/icons/folder.ico");
}

FileSystemModel::~FileSystemModel() {
    clear();
    delete _folderIcon;
}

bool FileSystemModel::setPath(const char* path) {
    if (!path) return false;
    clear();
    _path = path;
    load();
    return _items.count() >= 0;
}

const char* FileSystemModel::path() const {
    return const_cast<string&>(_path).c_str();
}

int FileSystemModel::count() const {
    return _items.count();
}

const FileItem* FileSystemModel::item(int index) const {
    if (index < 0 || index >= _items.count()) return 0;
    return _items.getItem(index);
}

void FileSystemModel::clear() {
    for (int i = 0; i < _items.count(); i++)
        delete _items.getItem(i);
    _items.clear();
}

// Comparador simple para ordenar: strcmp sobre el nombre
static int cmpItems(FileItem* a, FileItem* b) {
    if (a->isFolder && !b->isFolder) return -1;
    if (!a->isFolder && b->isFolder) return  1;
    return strcmp(a->name.c_str(), b->name.c_str());
}

void FileSystemModel::load() {
    const char* path = const_cast<string&>(_path).c_str();
    DIR* dir = opendir(path);
    if (!dir) return;

    // Listas temporales para ordenar: dirs primero, luego ficheros
    Clist<FileItem*> dirs;
    Clist<FileItem*> files;

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        const char* n = entry->d_name;
        if (n[0] == '.' && (n[1] == '\0' || (n[1] == '.' && n[2] == '\0')))
            continue;

        FileItem* fi = new FileItem();
        fi->name     = entry->d_name;
        fi->isFolder = (entry->d_type == DT_DIR);
        fi->icon     = fi->isFolder ? _folderIcon : 0;
        fi->size     = fi->isFolder ? 0 : (uint64_t)entry->fileSize;
        fi->date     = 0;

        if (fi->isFolder) dirs.add(fi);
        else              files.add(fi);
    }
    closedir(dir);

    // Ordenar dirs y files por nombre (burbuja simple — listas cortas)
    for (int i = 0; i < dirs.count() - 1; i++)
        for (int j = 0; j < dirs.count() - 1 - i; j++)
            if (strcmp(dirs.getItem(j)->name.c_str(),
                       dirs.getItem(j+1)->name.c_str()) > 0) {
                FileItem* tmp = dirs.getItem(j);
                dirs.setItem(j, dirs.getItem(j+1));
                dirs.setItem(j+1, tmp);
            }

    for (int i = 0; i < files.count() - 1; i++)
        for (int j = 0; j < files.count() - 1 - i; j++)
            if (strcmp(files.getItem(j)->name.c_str(),
                       files.getItem(j+1)->name.c_str()) > 0) {
                FileItem* tmp = files.getItem(j);
                files.setItem(j, files.getItem(j+1));
                files.setItem(j+1, tmp);
            }

    // Unir: dirs, luego files
    for (int i = 0; i < dirs.count();  i++) _items.add(dirs.getItem(i));
    for (int i = 0; i < files.count(); i++) _items.add(files.getItem(i));
}

string FileSystemModel::data(int row, const char* columnId) const {
    const FileItem* it = item(row);
    if (!it) return string("");
    if (strcmp(columnId, "name") == 0) return it->name;
    if (strcmp(columnId, "size") == 0) {
        if (it->isFolder) { string s; s = "\xe2\x80\x94"; return s; }  // —
        return formatSize(it->size);
    }
    if (strcmp(columnId, "date") == 0) {
        if (it->date == 0) { string s; s = "\xe2\x80\x94"; return s; }
        // Timestamp básico: yyyy-mm-dd hh:mm (sin libc completa)
        uint64_t t = it->date;
        // Convertir segundos epoch a componentes muy básicos no es viable sin libc.
        // Por ahora mostramos el número crudo hasta que haya una API de tiempo.
        return string((int)(t & 0x7FFFFFFF));
    }
    return string("");
}

void FileSystemModel::sort(const char* columnId, bool ascending) {
    int n = _items.count();
    if (n < 2) return;

    // Bubble-sort manteniendo dirs siempre antes que files.
    // Dentro de cada grupo, ordena según columnId.
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - 1 - i; j++) {
            FileItem* a = _items.getItem(j);
            FileItem* b = _items.getItem(j + 1);
            if (!a || !b) continue;

            bool swap = false;
            if (a->isFolder == b->isFolder) {
                // Mismo tipo: comparar por columna
                int cmp = 0;
                if (strcmp(columnId, "name") == 0) {
                    cmp = strcmp(a->name.c_str(), b->name.c_str());
                } else if (strcmp(columnId, "size") == 0) {
                    cmp = (a->size < b->size) ? -1 : (a->size > b->size) ? 1 : 0;
                } else if (strcmp(columnId, "date") == 0) {
                    cmp = (a->date < b->date) ? -1 : (a->date > b->date) ? 1 : 0;
                } else {
                    cmp = strcmp(a->name.c_str(), b->name.c_str());
                }
                swap = ascending ? (cmp > 0) : (cmp < 0);
            } else {
                // Directorios siempre primero
                swap = (!a->isFolder && b->isFolder);
            }

            if (swap) {
                _items.setItem(j,     b);
                _items.setItem(j + 1, a);
            }
        }
    }
}
