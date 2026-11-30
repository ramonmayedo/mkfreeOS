#ifndef EVENT_H
#define EVENT_H

#include "../windows/Window.h"
#include <basics/grect.h>

typedef int WindowId;

enum EventType {
    evMouseDown,
    evMouseUp,
    evMouseMove,        //placeholder: es lo que type() de MouseEvent (raw) retorna
    evKeyDown,
    evPaint,
    evTimer,
    evMouseWheel,       //no se usa mas (scroll viaja dentro de MouseEvent.dz)
    evKeyUp,
    evCommand           //wire command desde un cliente reader — via EventQueue
};

class IEvent {
public:
    virtual ~IEvent() {}
    virtual EventType type()   const = 0;
    virtual WindowId  target() const { return targetWindow; }
    WindowId targetWindow;
protected:
    IEvent() : targetWindow(-1) {}
};

//Evento crudo del mouse — lleva los campos del paquete de hardware.
//El thread lo empuja directo desde SmouseMap. dispatch() dentro del server
//pide al composer que mueva el cursor, obtiene pos absoluto, detecta click
//transitions contra su propio state y despacha sub-eventos a la ventana.
class MouseEvent : public IEvent {
public:
    MouseEvent(int adx, int ady, int adz, eMauseButton ab)
        : dx(adx), dy(ady), dz(adz), button(ab) {}
    virtual EventType type() const { return evMouseMove; }   //marker para dispatch
    int dx, dy, dz;
    eMauseButton button;
};

//Evento crudo de teclado — el reader lo empuja con keycode + modifiers +
//press. La traduccion keycode → codepoint Unicode la hace el server en
//deliver() usando KeyboardLayout (dep inyectada al WindowServer).
class KeyEvent : public IEvent {
public:
    KeyEvent(unsigned int akc, unsigned int amods, bool ap)
        : keycode(akc), modifiers(amods), pressed(ap) {}
    virtual EventType type() const { return pressed ? evKeyDown : evKeyUp; }
    unsigned int keycode;
    unsigned int modifiers;
    bool         pressed;
};

class PaintEvent : public IEvent {
public:
    PaintEvent(Grect d) : dirty(d) {}
    virtual EventType type() const { return evPaint; }
    Grect dirty;
};

class TimerEvent : public IEvent {
public:
    TimerEvent(int id, WindowId wid) : timerId(id) { targetWindow = wid; }
    virtual EventType type() const { return evTimer; }
    int timerId;
};

//Evento wire desde un cliente reader — encapsula la mkfree_msg recibida
//MAS el payload extra (Grect, CreateTimerPayload, etc.) leido por el
//mismo reader. Esto evita la carrera de recv() sobre el fd: un solo thread
//(el reader) hace TODAS las lecturas del socket; el dispatcher ejecuta con
//el buffer ya leido, sin tocar transport->recv.
class CommandEvent : public IEvent {
public:
    CommandEvent(int afd, int amtype, int ap1, int ap2,
                 char* apayload, int apayloadLen)
        : fd(afd), mtype(amtype), p1(ap1), p2(ap2),
          payload(apayload), payloadLen(apayloadLen) {}
    ~CommandEvent() { if (payload) delete[] payload; }
    virtual EventType type() const { return evCommand; }
    int   fd;
    int   mtype;
    int   p1;
    int   p2;
    char* payload;      //owned — heap; 0 si el comando no lleva extra
    int   payloadLen;
};

#endif
