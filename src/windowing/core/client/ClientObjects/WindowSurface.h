#ifndef WINDOWSURFACE_H
#define WINDOWSURFACE_H
#include <basics/isurface.h>
#include <basics/damageregion.h>

class CClient;

//Superficie ligada a una ventana del windowserver. Los pixeles son un slice
//del SHM de la ventana (doble slot). `data()` retorna el slot activo (front)
//dinamicamente — permite que el compositor y el cliente siempre accedan al
//mismo slot sin coordinacion extra fuera del protocolo SWAP.
//Toolkit-agnostic: guarda solo `wid` (int) — nunca conoce CWindow ni widgets.
class WindowSurface : public ISurface {
public:
    //shmBase = direccion base del SHM (incluye ShmWindowHeader).
    //slotBytes = bytes por slot = screenW * screenH * 4.
    //pixels = puntero a slot[0] (= shmBase + sizeof(ShmWindowHeader)) — usado
    //como fallback si shmBase es null y como referencia para el pre-fill.
    WindowSurface(CClient* client, int wid,
                  int* pixels, int width, int height, int stride,
                  char* shmBase = 0, int slotBytes = 0);
    void*       data()          override;   //dinamico: retorna slot[hdr->front]
    int         width()  const  override { return _width; }
    int         height() const  override { return _height; }
    int         stride() const  override { return _stride; }
    PixelFormat format() const  override { return PF_ARGB8888; }
    void invalidate(Grect& rect) override;
    void present() override;
    //Protocolo SWAP: copia src al back slot y envia WINDOW_SWAP_BUFFER al server.
    void swapToBack(const int* src, int w, int h) override;
private:
    CClient* _client;
    int      _wid;
    int*     _pixels;   //slot[0]; fallback cuando shmBase==0
    int      _width;
    int      _height;
    int      _stride;
    char*    _shmBase;  //base del SHM incluyendo ShmWindowHeader; 0 si sin doble slot
    int      _slotBytes;//bytes por slot
    DamageRegion _dirty;
};

#endif
