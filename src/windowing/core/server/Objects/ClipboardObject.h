#ifndef CLIPBOARDOBJECT_H
#define CLIPBOARDOBJECT_H
#include "IServerObject.h"

class ClipboardService;

//Handle per-cliente al clipboard singleton del server. Compone
//`ClipboardService` (no lo posee — el service vive en el WindowSubsystem).
//`command()` dispatch por eClipboardOpcode: CLIPBOARD_CLAIM/REQUEST/PROVIDE.
//`destroy()` invoca `svc->onClientDisconnect(_fd)` para limpiar owner/
//requester si el cliente los tenia — reemplaza el cleanup explicito del
//clientReaderThread.
class ClipboardObject : public IServerObject {
public:
    ClipboardObject(int fd, ClipboardService* svc);
    int  command(int opcode, const void* data, int size) override;
    const char* typeName() const override { return "clipboard"; }

protected:
    void destroy() override;

private:
    int               _fd;    //cliente propietario del handle
    ClipboardService* _svc;   //NOT owned (singleton compartido)
};

#endif
