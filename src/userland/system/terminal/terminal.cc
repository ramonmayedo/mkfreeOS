//Terminal standalone: arranca el motor de terminal directamente sobre el framebuffer.
//Para modo windowed (dentro del windowserver) ver gui/applications/terminal/main.cc.

#include "terminal.h"
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <graphics.h>
#include <conio.h>
#include <pthread.h>
#include <sys/socket.h>

//---- UserTimerManager ------------------------------------------------------
//Implementacion userland: un pthread detached que hace msleep(tickMs) y
//dispara los callbacks vencidos. start() se invoca desde main() tras
//registrar los timers iniciales.

class UserTimerManager : public ITimerService {
public:
    UserTimerManager() : count(0), tickMs(16) {
        for (int i = 0; i < MAX_TASKS; i++)
            tasks[i] = { 0, 0, 0, 0, false, false };
    }

    int addTimer(int intervalMs, TimerCallback cb, void* arg, bool periodic) override {
        if (count >= MAX_TASKS) return -1;
        int id = count;
        tasks[count++] = { intervalMs, 0, cb, arg, periodic, true };
        return id;
    }

    void cancelTimer(int id) override {
        if (id >= 0 && id < count) tasks[id].active = false;
    }

    void start() {
        pthread_t tid;
        pthread_create(&tid, 0, threadFn, this);
        pthread_detach(tid);
    }

private:
    struct Task {
        int           intervalMs;
        int           elapsedMs;
        TimerCallback callback;
        void*         arg;
        bool          periodic;
        bool          active;
    };
    static const int MAX_TASKS = 8;
    Task tasks[MAX_TASKS];
    int  count;
    int  tickMs;

    static void* threadFn(void* arg) { ((UserTimerManager*) arg)->loop(); return 0; }
    void loop() {
        while (true) {
            msleep(tickMs);
            for (int i = 0; i < count; i++) {
                if (!tasks[i].active) continue;
                tasks[i].elapsedMs += tickMs;
                if (tasks[i].elapsedMs >= tasks[i].intervalMs) {
                    tasks[i].elapsedMs = 0;
                    if (tasks[i].callback) tasks[i].callback(tasks[i].arg);
                    if (!tasks[i].periodic) tasks[i].active = false;
                }
            }
        }
    }
};

//---- FramebufferRenderer ---------------------------------------------------

class FramebufferRenderer : public ITerminalRenderer {
public:
    FramebufferRenderer() : buffer(0), videoFd(-1), width(0), height(0) {}
    ~FramebufferRenderer() override {
        if (buffer) delete[] buffer;
        if (videoFd >= 0) close(videoFd);
    }

    int* initialize(int w, int h) override {
        width = w; height = h;
        videoFd = open("dev/video/primary0", 0);
        VideoMode mode = { (unsigned) w, (unsigned) h, 32, 0 };
        ioctl(videoFd, VIDEO_SET_MODE, &mode);
        buffer = new int[w * h];
        return buffer;
    }

    void flush(int x, int y, int w, int h) override {
        SvideoArea area = { buffer, x, y, h, w, x, y, height, width };
        ioctl(videoFd, VIDEO_PAINT_AREA, &area);
    }

private:
    int* buffer;
    int  videoFd;
    int  width, height;
};

//---- KeyboardDeviceInput ---------------------------------------------------

class KeyboardDeviceInput : public ITerminalInput {
public:
    KeyboardDeviceInput() : fd(-1) {}
    ~KeyboardDeviceInput() override { if (fd >= 0) close(fd); }

    bool pollEvent(TerminalEvent* ev) override {
        if (fd < 0) fd = open("dev/input/keyboard0", O_RDONLY);
        if (fd < 0) return false;
        char key = 0;
        int n;
        do {
            n = read(fd, &key, 1);
        } while (n == 0);
        if (n < 0) return false;
        ev->type = TERM_EVENT_KEY_DOWN;
        ev->keyboard.key       = (int) (unsigned char) key;
        ev->keyboard.modifiers = 0;
        return true;
    }

private:
    int fd;
};

//---- main ------------------------------------------------------------------

int main(int argc, char** argv) {
    (void) argc; (void) argv;

    UserTimerManager* timerMgr = new UserTimerManager();
    FramebufferRenderer* renderer = new FramebufferRenderer();
    KeyboardDeviceInput* input    = new KeyboardDeviceInput();

    Terminal terminal;
    terminal.initialize(renderer, input, timerMgr);
    terminal.init(800, 600);
    if (terminal.loadFont("a/system/fonts/terminus.fnt") != 0)
        terminal.loadFont("a/system/fonts/lucida.fnt");
    terminal.backgroundColor(0x00101828);
    terminal.setColor(0x00E0E0E0, 0x00101828);

    //Timer local arranca DESPUES de que Terminal registro sus blink/flush.
    timerMgr->start();

    terminal.print("MKFREE TERMINAL v0.8\n");
    terminal.print("Launching shell...\n\n");

    int sv[2];
    if (socketpair(AF_LOCAL, SOCK_STREAM, 0, sv) < 0) {
        terminal.print("ERROR: socketpair fallo\n");
        while (1) msleep(1000);
    }
    g_shellFd = sv[0];

    char* args[] = { (char*) "console", 0 };
    int shellPid = execv_io("a/system/bin/shell.elf", args, sv[1], sv[1]);
    if (shellPid <= 0) {
        terminal.print("ERROR: execv_io fallo\n");
        while (1) msleep(1000);
    }

    terminal.beginLineEditor(0);

    pthread_t shellTid;
    pthread_create(&shellTid, 0, shellReaderThreadFn, &terminal);
    pthread_detach(shellTid);

    TerminalEvent ev;
    while (terminal.getInput()->pollEvent(&ev)) {
        switch (ev.type) {
            case TERM_EVENT_KEY_DOWN:
                terminal.feedChar(ev.keyboard.key);
                break;
            case TERM_EVENT_SPECIAL:
                terminal.feedSpecial((SpecialKey) ev.special.keyId);
                break;
            case TERM_EVENT_CLOSE:
                return 0;
            case TERM_EVENT_KEY_UP:
            case TERM_EVENT_RESIZE:
            case TERM_EVENT_FOCUS:
            case TERM_EVENT_TIMER:
                break;
        }
    }
    return 0;
}
