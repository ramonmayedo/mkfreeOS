#ifndef IWINDOWSTACK_H
#define IWINDOWSTACK_H

class Frame;

//Vista de solo-lectura del zOrder para el compositor. Rompe el acoplamiento
//Composer → Clist<Frame*>. Implementado por WindowManager.
class IWindowStack {
public:
    virtual ~IWindowStack() {}
    virtual int     count() const           = 0;
    virtual Frame* getFrame(int index)     = 0;
    virtual int     indexOf(Frame* frame)  = 0;
};

#endif
