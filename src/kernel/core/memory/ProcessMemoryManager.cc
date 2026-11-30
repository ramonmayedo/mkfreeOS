#include "ProcessMemoryManager.h"
#include "VirtualMemory.h"

static ProcessMemoryManager g_processMemory(nullptr);
ProcessMemoryManager* processMemory = &g_processMemory;

ProcessMemoryManager::ProcessMemoryManager(VirtualMemory* avm)
    : vm(avm), sharedMem(nullptr) {}

void ProcessMemoryManager::initialize() {
    vm = virtualMemory;
    sharedMem = new SharedMemoryManager(vm);
    sharedMem->initialize();
}
