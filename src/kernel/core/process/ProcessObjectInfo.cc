#include "ProcessObjectInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../../libs/math/KMath.h"
#include "../../libs/collections/List.h"
#include "../../core/memory/UserMemoryPool.h"
#include "../memory/VmConstants.h"
#include "../memory/ProcessAddressSpace.h"
#include "../object/IProcessHandleTable.h"
#include "ProcessManager.h"
#include "AdminProcess.h"
#include "ThreadService.h"
#include "../score.h"

extern KernelCore core;

ProcessObjectInfo::ProcessObjectInfo(Process* p)
    : p_(p), json_(nullptr), offset_(0), length_(0), generated_(false) {}

ProcessObjectInfo::~ProcessObjectInfo() { delete[] json_; }

u32 ProcessObjectInfo::calculateCpu() {
    u64 total = core.adminProcess.totalTicks();
    if (total == 0) return 0;
    return (u32) KMath::div64(p_->getCpuTicks() * 100, total);
}

const char* ProcessObjectInfo::handleTypeName(int fd, IProcessHandleObject* h) {
    //fds bien-conocidos primero: mostrar el rol semantico ("stdin") en vez
    //del tipo backing ("stream-in") — mas util para humanos leyendo procinfo.
    if (fd == HANDLE_STDIN)  return "stdin";
    if (fd == HANDLE_STDOUT) return "stdout";
    if (fd == HANDLE_STDERR) return "stderr";
    return h ? h->typeName() : "handle";
}

//Fix SMP (Fase 4c): antes generate() accedia p_->addressSpace,
//p_->handles, p_->image, etc. sin verificar que el proceso siga vivo.
//Si `cat /proc/<pid>/info` corria y el proceso moria en otro CPU entre
//open y read, dereferenciabamos memoria liberada -> crash.
//Ahora: snapshoteamos todos los datos escalares bajo el processList
//lock (bloquea deleteProcess concurrente). Si p_ ya no esta en el
//process list, retornamos JSON de error. Fuera del lock, generamos
//JSON con la copia — sin tocar Process* vivos.
void ProcessObjectInfo::generate() {
    struct HandleSnap { int fd; const char* type; };
    struct Snap {
        bool alive;
        int pid, priority;
        u32 entryAddr, stackEnd;
        u32 memPages, memBytes;
        u32 brkStart, brkEnd;
        u32 cpuTicks, cpuUsage;
        int threadCount;
        int handleCount;
        HandleSnap handles[64];
    } s;
    s.alive = false;
    s.handleCount = 0;

    ProcessManager* pm = core.adminProcess.processTable();
    pm->lockList();
    List<Process*>& raw = pm->rawList();
    for (int i = 0; i < raw.count(); i++) {
        if (raw.getItem(i) == p_) { s.alive = true; break; }
    }
    if (s.alive) {
        s.pid       = p_->getpid();
        s.priority  = p_->getPriority();
        s.entryAddr = (u32) p_->image.exec.begin;
        s.stackEnd  = (u32) p_->image.stack.end;
        UserMemoryPool* pool = p_->addressSpace ? p_->addressSpace->getPool() : 0;
        s.memPages  = pool ? (u32) pool->usedPages() : 0;
        s.memBytes  = s.memPages * VM_PAGE_SIZE;
        s.brkStart  = p_->addressSpace ? (u32) p_->addressSpace->brkBase()    : 0;
        s.brkEnd    = p_->addressSpace ? (u32) p_->addressSpace->brkAddress() : 0;
        s.cpuTicks  = (u32) p_->getCpuTicks();
        u64 total   = core.adminProcess.totalTicks();
        s.cpuUsage  = total ? (u32) KMath::div64(p_->getCpuTicks() * 100, total) : 0;
        s.threadCount = core.threadService.threadCountFor(p_);
        int maxFd = p_->handles->nextHandleId();
        for (int fd = 0; fd < maxFd && s.handleCount < 64; fd++) {
            IProcessHandleObject* h = p_->handles->get(fd);
            if (!h) continue;
            s.handles[s.handleCount].fd   = fd;
            s.handles[s.handleCount].type = handleTypeName(fd, h);
            s.handleCount++;
        }
    }
    pm->unlockList();

    if (!s.alive) {
        //Proceso desaparecio entre open y read — JSON minimal de error.
        const char* msg = "{\"error\":\"process-gone\"}";
        int mlen = 0; while (msg[mlen]) mlen++;
        json_ = new char[mlen + 1];
        for (int i = 0; i <= mlen; i++) json_[i] = msg[i];
        length_    = (u32) mlen;
        generated_ = true;
        return;
    }

    //Generar JSON con la copia; fuera del lock, sin tocar Process* vivos.
    u32 capacity = 512 + (u32) s.handleCount * 64;
    json_ = new char[capacity];
    JsonWriter w(json_, capacity);
    KConversion conv;
    char val[16];

    w.beginObject();

    conv.IntToStrChar(s.pid, val);
    w.string("pid", val);
    conv.IntToStrChar(s.priority, val);
    w.string("priority", val);

    conv.IntToHexChar((int) s.entryAddr, val, 0);
    w.string("entry", val);
    conv.IntToHexChar((int) s.stackEnd, val, 0);
    w.string("stack", val);

    //memory: { pages, bytes, heap: { start, end } }
    w.key("memory");
    w.beginObject();
    conv.IntToStrChar((int) s.memPages, val);
    w.string("pages", val);
    conv.IntToStrChar((int) s.memBytes, val);
    w.string("bytes", val);
    w.key("heap");
    w.beginObject();
    conv.IntToHexChar((int) s.brkStart, val, 0);
    w.string("start", val);
    conv.IntToHexChar((int) s.brkEnd, val, 0);
    w.string("end", val);
    w.endObject();
    w.endObject();

    //cpu: { ticks, usage }
    w.key("cpu");
    w.beginObject();
    conv.IntToStrChar((int) s.cpuTicks, val);
    w.string("ticks", val);
    conv.IntToStrChar((int) s.cpuUsage, val);
    w.string("usage", val);
    w.endObject();

    conv.IntToStrChar(s.threadCount, val);
    w.string("threads", val);

    //handles: [ { fd, type }, ... ]
    w.key("handles");
    w.beginArray();
    for (int i = 0; i < s.handleCount; i++) {
        w.beginObject();
        conv.IntToStrChar(s.handles[i].fd, val);
        w.string("fd", val);
        w.string("type", s.handles[i].type);
        w.endObject();
    }
    w.endArray();

    w.endObject();
    length_    = w.length();
    generated_ = true;
}

int ProcessObjectInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int ProcessObjectInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
