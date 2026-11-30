#include "ConsoleObject.h"
#include "IConsole.h"

ConsoleObject::ConsoleObject(IConsole* c) : console(c) {}

int ConsoleObject::read(void*, u32) { return -1; }   //console no es read-side

int ConsoleObject::write(void* buf, u32 size) {
    return console->write((const char*) buf, size);
}

int ConsoleObject::ioctl(u32 cmd, void* arg) {
    return console->command((int) cmd, (int) (u32) arg, 0);
}
