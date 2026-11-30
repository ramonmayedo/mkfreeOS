#ifndef FOCUSMANAGER_H
#define FOCUSMANAGER_H

class IWidget;

//Gestiona el foco de teclado dentro de un arbol de widgets. Un
//FocusManager por WidgetRoot. Responsabilidades hoy:
//  - mantener el widget con foco actual
//  - validar canFocus() al asignar (rechaza widgets pasivos)
//
//Futuro (no en esta iter):
//  - navegacion Tab / Shift+Tab
//  - disparar onFocus/onBlur en los widgets al cambiar
//  - focus history (last-focused para restore)
//
//OWNERSHIP: NO owna al widget con foco — solo guarda un puntero. Si
//el widget se destruye sin llamar clearFocus() antes, el puntero queda
//dangling. Convencion actual: el caller nulls el foco antes de destruir
//el widget. Se automatizara cuando el dtor de widget notifique al root.
class FocusManager {
public:
    FocusManager();

    IWidget* focused() const { return _focused; }
    //Retorna true si el foco realmente cambio (paso el guard canFocus
    //Y era distinto al actual). false en no-op. Dispara onBlur/onFocus.
    bool     setFocus(IWidget* w);
    void     clearFocus() { setFocus(0); }
    //Limpia el foco solo si el widget actual es exactamente w.
    //Llamar antes de destruir o quitar un widget del arbol.
    void     clearIf(IWidget* w) { if (_focused == w) setFocus(0); }

private:
    IWidget* _focused;
};

#endif
