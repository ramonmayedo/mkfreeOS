#ifndef WIREPAYLOADS_H
#define WIREPAYLOADS_H

class IWindowTransport;
class OutputQueue;

//Helpers puros de wire — leer/escribir bytes en el socket. Cero logica de
//negocio, cero dependencias del WindowService o de HandleTable. Cualquier
//protocolo (legacy o futuro) puede reusarlos.
namespace WirePayloads {

//Lee exactamente `bytes` bytes desde fd hacia buf, reintentando short reads
//que el kernel puede devolver bajo AF_LOCAL. Retorna false si el socket se
//cerro (recv <= 0) antes de completar. El caller decide si abortar o loguear.
bool recvExact(IWindowTransport* transport, int fd, void* buf, int bytes);

//Envia esObjectCreated { handle, payloadLen } + payload opcional trailing.
//Un solo push contiguo a la OutputQueue del cliente — el writer lo manda
//como 1 send atomico. Uso: replies de csCreateObject para OBJECT_WINDOW
//(con WindowCreatedPayload) y OBJECT_TIMER/CLIPBOARD/DEBUG_SUB (sin payload).
void sendObjectCreated(OutputQueue* out, int handle,
                       const void* payload, int payloadLen);

} //namespace WirePayloads

#endif
