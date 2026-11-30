#ifndef APPREGISTRY_H
#define APPREGISTRY_H
#include <basics/cstring.h>
#include <basics/list.h>

//Entrada de una app registrada. Sin ownership dinámico interno — se copia por
//valor en el manifest parser.
struct AppEntry {
    string label;
    string elfPath;
    string iconPath;
};

//Singleton — cargado la primera vez que se llama instance(). Intenta leer
//`a/system/apps.list` (formato pipe-separated); si falla, cae en un fallback
//hardcoded con las apps que hoy lanzamos en WindowServer::onActivate.
//
//Threading: instance() no es reentrante; el server la usa desde el thread del
//EventDispatcher (siempre bajo g_stateMutex). Suficiente para MVP.
class AppRegistry {
public:
    static AppRegistry &instance();

    int              count() const;
    const AppEntry  &get(int i) const;

private:
    AppRegistry();
    ~AppRegistry();

    void _loadManifest(const char *path);
    void _addFallbackEntries();
    //Parsea una línea del manifest. Retorna true si agregó una entry.
    //Modifica `line` in-place (inserta '\0' en los '|').
    bool _parseLine(char *line);

    Clist<AppEntry *> _entries;
};

#endif
