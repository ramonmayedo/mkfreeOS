#ifndef CDEBUG_H
#define CDEBUG_H
#include <basics/debugevent.h>

class IDebugClientTransport;

//API de logging para apps windowed. Reemplaza printf (que no funciona
//post-attach porque CClient cierra fd 0/1/2). Envia eventos estructurados
//al DebugViewer via el bus (transportado por IDebugClientTransport).
//
//Uso tipico en main:
//    CClient client;
//    Debug::attach(&client);    //CClient IS-A IDebugClientTransport
//    Debug::log("Notepad started, argc=%d", argc);
//
//Testable: `Debug::attach(new FakeDebugClientTransport())` captura eventos
//sin socket real. Standalone: LoopbackDebugClientTransport embebe su bus.
//
//Si `attach` no se llama, todas las funciones son no-op (permite tener
//codigo con Debug::log() en librerias sin obligar al app a usar el bus).
namespace Debug {
    //Setter del transporte global usado por todas las funciones. Cualquier
    //impl de IDebugClientTransport sirve (CClient real, fake, loopback).
    //Pasar 0 para desconectar (Debug::detach() equivalente).
    void attach(IDebugClientTransport* transport);
    void detach();

    //Emit con formato printf-style. Trunca text a MAX_DEBUG_TEXT bytes.
    //Canal dchLog (proposito general). Severidad segun funcion.
    void log  (const char* fmt, ...);   //dsvInfo
    void warn (const char* fmt, ...);   //dsvWarn
    void error(const char* fmt, ...);   //dsvError
    void trace(const char* fmt, ...);   //dsvTrace

    //API por canal — severidad default dsvTrace. Uso:
    //    Debug::paint("wid=%d rects=%d", wid, n);
    //    Debug::damage("bbox=(%d,%d,%d,%d)", r.x, r.y, r.w, r.h);
    //Los subscribers pueden filtrar por canal (channelMask en subscribe).
    void paint (const char* fmt, ...);   //dchPaint
    void damage(const char* fmt, ...);   //dchDamage
    void layout(const char* fmt, ...);   //dchLayout
    void ipc   (const char* fmt, ...);   //dchIPC
    void perf  (const char* fmt, ...);   //dchPerf
    void input (const char* fmt, ...);   //dchInput
    void window(const char* fmt, ...);   //dchWindow

    //API base — canal/severidad/wid explicitos, texto ya formateado.
    void emit(eDebugChannel channel, eDebugSeverity severity,
              int windowId, const char* text);

    //Structured binary — payload arbitrario (no texto). Flag defBinary
    //en el evento. Uso: eventos ricos por canal (DebugPaintEvent,
    //DebugDamageEvent, ...) — el viewer los deserializa segun channel.
    //Fase H.3 definira los structs concretos.
    void emitBinary(eDebugChannel channel, eDebugSeverity severity,
                    int windowId, const void* payload, int payloadLen);
}

#endif
