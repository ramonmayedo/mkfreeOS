
#include <stdio.h>
#include <Composer/Composer.h>
#include <Services/WindowServer.h>
#include <WindowSubsystem/WindowSubsystem.h>
#include "EventServer.h"                                  //composition root: reader mkfreeOS input devices
#include <Services/events/EventDispatcher.h>
#include <Services/events/TimerServer.h>
#include <Services/windows/WindowService.h>               //para subsystem->service()
#include "LocalSocketTransport.h"                //composition root: elige transport (impl mkfreeOS)
#include "PrimaryVideoOutput.h"                  //composition root: elige video (impl mkfreeOS)
#include "SystemVSharedMemory.h"                 //composition root: elige SHM (impl mkfreeOS)
#include "PosixSynchronization.h"               //composition root: elige sync (impl POSIX)
#include "PosixApplicationLauncher.h"           //composition root: elige lanzador de apps (impl POSIX)
#include <Services/themes/ClassicDecorationTheme.h>       //composition root: elige decoracion
#include <Services/themes/ClassicCursorTheme.h>           //composition root: elige cursor
#include <Services/input/KeyboardLayout.h>                //composition root: carga layout
#include <Services/windows/LegacyWindowProtocol.h>        //composition root: elige protocolo
#include <thread.h>
#include <conio.h>
#include <basics/grect.h>
#include <fcntl.h>
#include <unistd.h>
#include <input.h>

WindowServer * windowServer;
EventServer   * eventServer;    //global — los threads mouseThread/keyboardThread lo acceden directo
void* renderThread(void*) ;

int main(int argc, char** argv) {
    //Soltar stdin/stdout heredados de init — apuntan a la consola del kernel.
    //El server maneja su I/O via socket + video ioctl + input devices propios;
    //no necesita stdin/stdout POSIX. Sin este close, algun path puede acabar
    //leyendo/escribiendo la consola del kernel. fd 2 (stderr) se mantiene abierto
    //para preservar prints de error hacia el kernel log durante debug.
    close(0);
    close(1);

    //=== Composition root =================================================
    //Aqui viven las decisiones de plataforma. Cambiar transport, layout,
    //video, temas, devices o protocolo NO requiere tocar WindowServer.

    //1) Transport concreto — AF_LOCAL hoy. Manana virtio/SHM/remote entrarian
    //   como otras impls de IWindowTransport sin cambiar el server.
    IWindowTransport* transport = new LocalSocketTransport();

    //2) KeyboardLayout — carga es.klm con fallback a us.klm. Prefijo "a/"
    //   el VFS del kernel resuelve por mount name (a/, dev/, ...); sin
    //   prefijo, findMount("system") no encuentra nada y fopen falla.
    KeyboardLayout* layout = new KeyboardLayout();
    if (!layout->load("a/system/keyboard/layouts/es.klm")) {
        layout->load("a/system/keyboard/layouts/us.klm");   //fallback
    }

    //3) Video output — backend concreto (primary → bxvga o vga segun HW).
    IVideoOutput* video = new PrimaryVideoOutput();

    //4) Temas visuales — decoracion (titulos, botones) + cursor (sprites PNG).
    IDecorationTheme* deco   = new ClassicDecorationTheme();
    ICursorTheme*     cursor = new ClassicCursorTheme();

    //5) Memoria compartida — System V hoy. Manana POSIX shm_open u otro
    //   mecanismo IPC entran como otra impl de ISharedMemoryService sin
    //   tocar el core del server.
    ISharedMemoryService* shmSvc = new SystemVSharedMemoryService();

    //6) Sincronizacion — mutexes y semaforos POSIX. Manana spinlocks u otra
    //   impl entran como otra impl de ISynchronization sin tocar el core.
    ISynchronization* sync = new PosixSynchronization();

    //7) Subsystem — bundle que construye la cascada interna del server
    //   (bus, WM, composer, queue, timers, clients, clip, dbus, service).
    //   Main no ve esos detalles — solo el bundle.
    WindowSubsystem* subsystem = new WindowSubsystem(transport, video, deco, cursor, shmSvc, sync, getpid());

    //8) Protocol concreto — LegacyWindowProtocol hoy. Recibe el service
    //   del subsystem. Sin two-step ni setProtocol.
    IWindowProtocol* protocol = new LegacyWindowProtocol(subsystem->service(), transport);

    //9) Lanzador de procesos — ejecuta las apps del escritorio via execv.
    //   Implementacion POSIX; otra plataforma aportaria otra impl.
    IApplicationLauncher* launcher = new PosixApplicationLauncher();

    //10) Server con todas las dependencias listas. El layout de teclado
    //   entra por ctor — lo usa dentro de deliver() para traducir keycode
    //   → codepoint cuando llegan KeyEvent normalizados desde el reader.
    windowServer = new WindowServer(transport, layout, subsystem, protocol, sync, launcher);

    //11) Input reader — vive aca (fuera del core). Los threads mouseThread
    //   y keyboardThread acceden al global `eventServer` (mismo patron que
    //   el renderThread accede a `windowServer`). Normalizan los paquetes
    //   crudos (SmouseMap / InputEvent) a IEvent* tipados y los empujan a
    //   windowServer->eventQueue. Layout no llega aca — vive dentro del server.
    eventServer = new EventServer();
    eventServer->mouseFd    = open("dev/input/mouse0",    O_RDONLY);
    eventServer->keyboardFd = open("dev/input/keyboard0", O_RDONLY);
    eventServer->eventQueue = windowServer->eventQueue;
    //======================================================================

    //Composition root: bind del socket al path convenido con las apps.
    //GClient hace connect al mismo path (ver windowing/core/client/GClient/).
    //La direccion no cruza el nucleo del server.
    transport->listenAt("/svc/windowserver");
    windowServer->setupListener();     //arranca el accept thread

    sync->spawnDetached(EventDispatcher::dispatchThreadEntry, windowServer->eventDispatcher);
    sync->spawnDetached(TimerServer::timerThreadEntry, windowServer->timerServer);

    //Threads de input — analogos al renderThread: firma void*(void*), ignoran
    //el arg, acceden al global eventServer. Arrancados con cthread (misma API
    //que renderThread) para consistencia.
    cthread(mouseThread);
    cthread(keyboardThread);

    cthread(renderThread);
    windowServer->onActivate();

    return 0;
}

void* renderThread(void*) {
    do {
        //Cadencia de render (16ms ≈ 60fps) — policy del composition root.
        //La sincronizacion con reader/input/dispatch threads vive dentro de
        //present() (interina hasta publish/snapshot). Main.cpp no toca mutex.
        windowServer->composer->present();
        msleep(16);
    } while (1);
}
