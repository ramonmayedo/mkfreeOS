#ifndef DAMAGEREGION_H
#define DAMAGEREGION_H
#include "grect.h"

//Acumulador de rectangulos danados. add() une con existentes intersectados
//para no re-componer ni enviar dos veces la misma zona. Al pasar MAX_RECTS
//el caller (composer) colapsa a fullscreen — barato y evita fragmentacion.
//
//Storage por array fijo (no Clist<Grect*>) para cero alocaciones por rect.
class DamageRegion {
public:
    static const int MAX_RECTS = 32;
    DamageRegion();
    void  add(const Grect& r);
    void  collapseTo(const Grect& r);
    bool  empty() const;
    int   count() const;
    Grect get(int i) const;
    void  clear();
    //Intercambia contenido con otro DamageRegion en O(max(a,b)) — evita
    //copiar slots vacios cuando uno de los dos esta vacio (caso normal en buildFrame).
    void  swap(DamageRegion& other);
    //Union geometrica de todos los rects acumulados. Empty si count==0.
    //Util para decidir bbox-vs-multi en el heuristico de repaint.
    Grect boundingBox() const;
    //Suma de areas de todos los rects (sin descontar overlaps — el merge
    //en add() ya evita rects intersectados, asi que en practica es exacto).
    int   totalArea() const;
private:
    Grect _rects[MAX_RECTS];
    int   _count;
};

#endif
