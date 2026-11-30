#ifndef DEBUGFLAGS_H
#define DEBUGFLAGS_H

//Flags de introspeccion visual del toolkit. Viven en WidgetRoot::_debug
//(uno por ventana). Activable via API (setDebugFlags) o atajos teclado
//(Ctrl+F8..F11). Todos default false — sin flag activo cost=0 en release.
struct GGuiDebugFlags {
    bool showDamage   = false;   //Ctrl+F11 — borde magenta de cada rect danado
    bool showBounds   = false;   //Ctrl+F10 — borde cyan de cada widget del arbol
    bool flashRepaint = false;   //Ctrl+F8  — tinte color aleatorio sobre cada rect
    bool logDamage    = false;   //Ctrl+F12 — klog de rects al debugcon del kernel
    //dumpTree se dispara puntualmente (Ctrl+F9) — no persiste como flag.
};

#endif
