#include "ProcessListObjectInfo.h"
#include "../../libs/json/JsonWriter.h"
#include "../../libs/string/kconversion.h"
#include "../../libs/math/KMath.h"
#include "../../libs/collections/List.h"
#include "../../core/memory/UserMemoryPool.h"
#include "../memory/ProcessAddressSpace.h"
#include "../score.h"

extern KernelCore core;

u32 ProcessListObjectInfo::calculateCpu(Process* p) {
    u64 total = core.adminProcess.totalTicks();
    if (total == 0) return 0;
    return (u32) KMath::div64(p->getCpuTicks() * 100, total);
}

ProcessListObjectInfo::ProcessListObjectInfo(ProcessManager* table)
    : table_(table), json_(nullptr), offset_(0), length_(0), generated_(false) {}

ProcessListObjectInfo::~ProcessListObjectInfo() {
    delete[] json_;
}

//Fix SMP (Fase 4c): snapshot bajo el batch lock del processList. Antes
//iteraba con `table_->count()` + `table_->getItem(i)` — cada llamada
//toma/suelta el lock. Entre iteraciones, otro CPU podia matar un
//proceso (deleteProcess -> unregisterProcess -> processList.remove +
//`delete process`), dejando `Process*` colgado -> UAF -> crash de
//`cat /proc/info`. Ahora tomamos el lock UNA vez, snapshoteamos todos
//los datos escalares en un array local, y soltamos el lock antes de
//generar JSON. Con el lock tomado, `unregisterProcess` no puede correr
//(spinlock coordinado), asi que `delete process` tampoco.
void ProcessListObjectInfo::generate() {
    struct ProcSnap {
        int pid;
        int priority;
        u32 memPages;
        u32 memTotal;
        u32 cpu;
    };
    static const int MAX_SNAP = 128;
    ProcSnap snap[MAX_SNAP];
    int n = 0;

    table_->lockList();
    List<Process*>& raw = table_->rawList();
    int total = raw.count();
    if (total > MAX_SNAP) total = MAX_SNAP;
    for (int i = 0; i < total; i++) {
        Process* p = raw.getItem(i);
        if (!p) continue;
        snap[n].pid      = p->getpid();
        snap[n].priority = p->getPriority();
        UserMemoryPool* pool = p->addressSpace ? p->addressSpace->getPool() : 0;
        snap[n].memPages = pool ? (u32) pool->usedPages() : 0;
        snap[n].memTotal = pool ? (u32) pool->totalPages() : 0;
        snap[n].cpu      = calculateCpu(p);
        n++;
    }
    table_->unlockList();

    //Generar JSON con la copia. No toca Process* vivos.
    u32 capacity = (u32) n * 96 + 16;
    json_ = new char[capacity];
    JsonWriter w(json_, capacity);
    KConversion conv;
    char val[12];
    w.beginArray();
    for (int i = 0; i < n; i++) {
        w.beginObject();
        conv.IntToStrChar(snap[i].pid, val);
        w.string("pid", val);
        conv.IntToStrChar(snap[i].priority, val);
        w.string("priority", val);
        conv.IntToStrChar((int) snap[i].memPages, val);
        w.string("memPages", val);
        conv.IntToStrChar((int) snap[i].memTotal, val);
        w.string("memTotal", val);
        conv.IntToStrChar((int) snap[i].cpu, val);
        w.string("cpu", val);
        w.endObject();
    }
    w.endArray();
    length_    = w.length();
    generated_ = true;
}

int ProcessListObjectInfo::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int ProcessListObjectInfo::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
