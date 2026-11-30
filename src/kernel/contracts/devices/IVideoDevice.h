#ifndef IVIDEODEVICE_H
#define IVIDEODEVICE_H
#include "../../defines/types.h"
#include "../../libs/collections/List.h"

class IRenderer;

//Modo de video solicitado / soportado. refreshHz=0 si desconocido.
struct VideoMode {
    u32 width;
    u32 height;
    u32 bpp;
    u32 refreshHz;
};

enum eVideoKind { VIDEO_TEXT, VIDEO_GRAPHIC };

//Descriptor operacional del dispositivo desde el punto de vista del DRIVER.
//Es el "entry" que expone el driver via IVideoDevice::getEntry(). El driver lo
//puebla y actualiza (en setMode, etc). Solo estado del MODO — identidad del
//hardware se expone via IDeviceExport (name) / IDeviceInfo (vendor/model...).
struct VideoEntry {
    eVideoKind  kind;        //TEXT / GRAPHIC
    u32         width;       //modo actual
    u32         height;
    u32         bpp;
    void       *framebuffer; //cast segun bpp (u8*, u16*, u32*)
    u32         pitch;       //bytes por linea (puede != width*bpp/8)
};

//Contrato del hardware de video ya inicializado. Cada instancia representa UN
//dispositivo fisico. Los drivers (Vga, BxVga) implementan esta interfaz
//directamente (1:1 device-per-driver). Multi-cabeza futura: N instancias
//separadas, cada una con su propio VideoEntry.
class IVideoDevice {
public:
    virtual ~IVideoDevice() {}
    virtual VideoEntry* getEntry()                     = 0;
    virtual bool  setMode  (const VideoMode& mode)     = 0;
    virtual void  listModes(List<VideoMode*>& out)    = 0;
    virtual void* mapFramebuffer()                     = 0;
    //Fabrica el renderer que corresponde al device (CPU/GPU/...). El caller
    //recibe ownership — hace delete cuando lo suelte.
    virtual IRenderer* createRenderer()                = 0;
};

#endif
