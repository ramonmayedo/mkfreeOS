#ifndef POSIXAPPLICATIONLAUNCHER_H
#define POSIXAPPLICATIONLAUNCHER_H

#include <Services/interface/IApplicationLauncher.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>   //strlen
#include <memory.h>   //memcpy

//TEMPORAL: trace del launch path.
#define MKF_TRACE_LAUNCH 1
#ifdef MKF_TRACE_LAUNCH
#include <conio.h>
#endif

//Async: `execv` (spawn semantics en mkfreeOS — crea proceso hijo, retorna
//pid al padre; NO reemplaza la imagen) en pthread detached. Evita bloquear
//al caller (típicamente el EventDispatcher bajo g_stateMutex) durante el
//spawn del kernel.
//
//OWNERSHIP: deep-copy de path Y argv antes de spawnear el thread. El caller
//puede pasar buffers stack-locals sin preocuparse por lifetime — los buffers
//del caller pueden liberarse en cuanto launch() retorna. El thread libera
//sus copias tras `execv` (el kernel copia argv al espacio del hijo antes de
//retornar, ver kernel/core/syscall/handlers/adminProcess.cc:51).
class PosixApplicationLauncher : public IApplicationLauncher {
public:
    void launch(const char* path, char** argv) override {
#ifdef MKF_TRACE_LAUNCH
        klog("[LAUNCH] Posix::launch entry", 0);
#endif
        LaunchArgs* la = new LaunchArgs();
        la->path = _copyString(path);
        la->argv = _copyArgv(argv);
        pthread_t tid;
        int rc = pthread_create(&tid, 0, &_thread, la);
#ifdef MKF_TRACE_LAUNCH
        klog("[LAUNCH] pthread_create rc", rc);
#endif
        pthread_detach(tid);
    }

private:
    struct LaunchArgs { char* path; char** argv; };

    static char* _copyString(const char* s) {
        int len = strlen(s);
        char* out = new char[len + 1];
        memcpy(out, s, len + 1);
        return out;
    }

    static char** _copyArgv(char** argv) {
        int argc = 0;
        if (argv) while (argv[argc]) argc++;
        char** out = new char*[argc + 1];
        for (int i = 0; i < argc; i++) out[i] = _copyString(argv[i]);
        out[argc] = 0;
        return out;
    }

    static void* _thread(void* arg) {
        LaunchArgs* la = (LaunchArgs*) arg;
#ifdef MKF_TRACE_LAUNCH
        klog("[LAUNCH] _thread pre-execv path[0]", (int) la->path[0]);
#endif
        int rc = execv(la->path, la->argv);
#ifdef MKF_TRACE_LAUNCH
        //mkfreeOS execv tiene spawn semantics: retorna SIEMPRE.
        //rc > 0 = pid del hijo (execv exitoso, proceso creado).
        //rc == -1 = fallo (path invalido / kernel resource error).
        klog("[LAUNCH] _thread execv rc", rc);
#endif
        //Cleanup de las copias del thread (siempre correr — el kernel copia
        //argv al espacio del hijo antes de retornar, ver kernel handler).
        for (int i = 0; la->argv[i]; i++) delete[] la->argv[i];
        delete[] la->argv;
        delete[] la->path;
        delete la;
        return 0;
    }
};

#endif
