#include "CDebug.h"
#include <basics/idebugclienttransport.h>
#include <stdarg.h>
#include <stdio.h>   //vsnprintf
#include <string.h>  //strlen

namespace Debug {

//Transporte global — nulo por defecto. Se asigna via Debug::attach(t).
//Sin transporte todas las funciones son no-op — permite dejar Debug::log()
//sembrados en libraries sin obligar al app a suscribirse.
static IDebugClientTransport* _transport = 0;

void attach(IDebugClientTransport* t) { _transport = t; }
void detach()                          { _transport = 0; }

//Formatter comun — buffer stack de 1KB (subset practico de MAX_DEBUG_TEXT
//de 4KB; los eventos ricos usan emitBinary con struct binaria).
static void emitFormatted(eDebugChannel channel, eDebugSeverity sev,
                          const char* fmt, va_list ap) {
    if (!_transport || !fmt) return;
    char buf[1024];
    vsnprintf(buf, sizeof(buf), fmt, ap);
    buf[sizeof(buf) - 1] = 0;
    int len = (int) strlen(buf);
    //flags = 0 → texto UTF-8. wid = -1 → no asociado a ventana especifica.
    _transport->emit(channel, sev, -1, 0, buf, len);
}

//log/warn/error/trace — canal dchLog, severidad segun funcion.
void log(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchLog, dsvInfo,  fmt, ap); va_end(ap);
}
void warn(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchLog, dsvWarn,  fmt, ap); va_end(ap);
}
void error(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchLog, dsvError, fmt, ap); va_end(ap);
}
void trace(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchLog, dsvTrace, fmt, ap); va_end(ap);
}

//API por canal — todos con severidad default dsvTrace.
void paint(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchPaint,  dsvTrace, fmt, ap); va_end(ap);
}
void damage(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchDamage, dsvTrace, fmt, ap); va_end(ap);
}
void layout(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchLayout, dsvTrace, fmt, ap); va_end(ap);
}
void ipc(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchIPC,    dsvTrace, fmt, ap); va_end(ap);
}
void perf(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchPerf,   dsvTrace, fmt, ap); va_end(ap);
}
void input(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchInput,  dsvTrace, fmt, ap); va_end(ap);
}
void window(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt); emitFormatted(dchWindow, dsvTrace, fmt, ap); va_end(ap);
}

void emit(eDebugChannel channel, eDebugSeverity severity,
          int windowId, const char* text) {
    if (!_transport) return;
    int len = text ? (int) strlen(text) : 0;
    _transport->emit(channel, severity, windowId, 0, text, len);
}

void emitBinary(eDebugChannel channel, eDebugSeverity severity,
                int windowId, const void* payload, int payloadLen) {
    if (!_transport) return;
    _transport->emit(channel, severity, windowId, defBinary, payload, payloadLen);
}

}   //namespace Debug
