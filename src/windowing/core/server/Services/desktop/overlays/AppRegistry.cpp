#include "AppRegistry.h"
#include <stdio.h>
#include <string.h>

//Trace del launch path — inactivo por default.
//#define MKF_TRACE_LAUNCH 1
#ifdef MKF_TRACE_LAUNCH
#include <conio.h>
#endif

AppRegistry &AppRegistry::instance() {
    //Heap-allocated singleton: evita `atexit` que no está disponible en el
    //entorno freestanding del server. Vida ligada al proceso — sin cleanup
    //explícito (el kernel libera al terminar).
    static AppRegistry *inst = 0;
    if (!inst) inst = new AppRegistry();
    return *inst;
}

AppRegistry::AppRegistry() {
    _loadManifest("a/system/apps.list");
    if (_entries.count() == 0) _addFallbackEntries();
#ifdef MKF_TRACE_LAUNCH
    klog("[LAUNCH] AppRegistry entries", _entries.count());
#endif
}

AppRegistry::~AppRegistry() {
    for (int i = 0; i < _entries.count(); i++) delete _entries.getItem(i);
    _entries.clear();
}

int AppRegistry::count() const {
    return _entries.count();
}

const AppEntry &AppRegistry::get(int i) const {
    return *_entries.getItem(i);
}

void AppRegistry::_loadManifest(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return;
    char buf[512];
    while (fgets(buf, sizeof(buf), f)) {
        _parseLine(buf);
    }
    fclose(f);
}

bool AppRegistry::_parseLine(char *line) {
    //Trim trailing newline / whitespace.
    int n = 0;
    while (line[n]) n++;
    while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r' ||
                     line[n - 1] == ' '  || line[n - 1] == '\t')) {
        line[--n] = '\0';
    }
    //Skip líneas vacías o comentarios.
    if (n == 0 || line[0] == '#') return false;

    //Split por '|' — buscamos exactamente 2 pipes = 3 campos.
    char *label   = line;
    char *elfPath = 0;
    char *iconPath = 0;
    for (int i = 0; i < n; i++) {
        if (line[i] == '|') {
            line[i] = '\0';
            if (!elfPath)      elfPath = &line[i + 1];
            else if (!iconPath) iconPath = &line[i + 1];
        }
    }
    if (!elfPath || !iconPath) return false;   //malformada

    AppEntry *e = new AppEntry();
    e->label    = label;
    e->elfPath  = elfPath;
    e->iconPath = iconPath;
    _entries.add(e);
    return true;
}

void AppRegistry::_addFallbackEntries() {
    //Espejo de las apps hardcoded en WindowServer::onActivate — el server
    //siempre arranca con estas 4 aunque el manifest falte.
    struct Fallback { const char *label; const char *elf; const char *icon; };
    static const Fallback kFallback[] = {
        { "Terminal",      "a/bin/term2.elf",         "a/icons/terminal.png" },
        { "File Explorer", "a/bin/fileExplorer.elf",  "a/icons/files.png"    },
        { "Debug Viewer",  "a/bin/debugviewer.elf",   "a/icons/debug.png"    },
        { "Notepad",       "a/bin/notepad.elf",       "a/icons/notepad.png"  },
    };
    for (unsigned i = 0; i < sizeof(kFallback) / sizeof(kFallback[0]); i++) {
        AppEntry *e = new AppEntry();
        e->label    = kFallback[i].label;
        e->elfPath  = kFallback[i].elf;
        e->iconPath = kFallback[i].icon;
        _entries.add(e);
    }
}
