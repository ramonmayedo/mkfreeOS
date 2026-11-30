#include "ProcessNamespace.h"
#include "ProcessListObjectInfo.h"
#include "ProcessObjectInfo.h"
#include "ProcGlobalInfo.h"
#include "../../libs/string/kpath.h"
#include "../../libs/string/kconversion.h"
#include "../score.h"
#include "../vfs/DirectoryObject.h"

extern KernelCore core;

void ProcessNamespace::initialize(VirtualFileSystem* fs) { fs->addMount(this); }

IProcessHandleObject* ProcessNamespace::open(const char* path, int flags) {
    (void) flags;
    KPath p(path);

    // ls proc/
    if (p.empty()) {
        DirectoryObject* dir = new DirectoryObject();
        dir->addEntry("list", ATTRK_ARCHIVE);
        dir->addEntry("info", ATTRK_ARCHIVE);
        return dir;
    }

    // proc/list → array JSON de procesos
    if (p.partIs(0, "list") && !p.hasPart(1))
        return new ProcessListObjectInfo(core.adminProcess.processTable());

    // proc/info → estadísticas globales
    if (p.partIs(0, "info") && !p.hasPart(1))
        return new ProcGlobalInfo();

    // proc/<pid>[/...]
    KConversion conv;
    Process* proc = core.adminProcess.getProcess(conv.StrToInt(p.part(0)));
    if (!proc) return nullptr;

    // ls proc/<pid>/
    if (!p.hasPart(1)) {
        DirectoryObject* dir = new DirectoryObject();
        dir->addEntry("info", ATTRK_ARCHIVE);
        return dir;
    }

    if (p.partIs(1, "info")) return new ProcessObjectInfo(proc);
    return nullptr;
}
