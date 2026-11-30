#ifndef IAPPLICATIONLAUNCHER_H
#define IAPPLICATIONLAUNCHER_H

//Lanza procesos externos (aplicaciones). La impl concreta (execv en POSIX,
//otro mecanismo en otro SO) vive en el composition root.
//
//Semántica async: launch() retorna inmediatamente. El caller NO puede asumir
//que la app arrancó al retornar; sólo que se solicitó. La impl debe hacer
//deep-copy de path Y argv — el caller puede liberar sus buffers en cuanto
//launch() retorna. Motivo: evitar que el syscall bloqueante `execv` en el
//kernel congele al caller (típicamente el EventDispatcher bajo g_stateMutex).
class IApplicationLauncher {
public:
    virtual ~IApplicationLauncher() {}
    virtual void launch(const char* path, char** argv) = 0;
};

#endif
