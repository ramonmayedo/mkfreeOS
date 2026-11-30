# Process and Thread Lifecycle

**Files:** `src/kernel/core/process/`

---

## Process state machine

```
RUNNING ──(kill / exit)──► DYING ──(aliveThreads == 0)──► ZOMBIE
```

The transition `RUNNING → DYING` is a CAS (Compare-And-Swap) operation (`Process::tryStartDying()`). This serializes concurrent kill attempts on multi-CPU systems — only one thread wins the CAS and executes the teardown.

A process becomes ZOMBIE when its last thread exits (`aliveThreads` reaches zero). Zombie processes are reaped by the parent via `waitpid`.

---

## Process

**File:** `src/kernel/core/process/Process.h`

**Core fields:**

| Field | Type | Purpose |
|---|---|---|
| `pid` | `u32` | unique process ID |
| `addressSpace` | `ProcessAddressSpace*` | CR3 handle + page directory |
| `handles` | `IProcessHandleTable*` | file descriptor table |
| `ipcBuffer` | `IProcessIPCBuffer*` | per-process message queue |
| `processChild` | `List<Process*>` | child process list |
| `aliveThreads` | `volatile u32` | decremented on thread exit |

**Key methods:**
```cpp
void  addThread(u64 eip, u64 arg0, u64 arg1);
void  threadTerminated(Thread*);    // decrement aliveThreads; zombie if last
void  destroy();                    // addressSpace->destroy(), handles->closeAll()
bool  tryStartDying();              // CAS RUNNING → DYING
```

---

## Thread

**File:** `src/kernel/core/process/Thread.h`

**Core fields:**

| Field | Purpose |
|---|---|
| `IArchThreadContext* context` | x86 CPU state (registers, IRET frame) |
| `u8* kernelStack` | 8 KB kernel stack |
| `u64 kernelStackTop` | top of kernel stack (loaded into TSS.esp0) |
| `void* savedCr3` | CR3 snapshot — restored on wakeup |
| `int state` | `THREAD_RUN / READY / BLOCK / ZOMBIE` |
| `ControlTime controlTime` | scheduler quantum accounting |

**Intrusive nodes (embedded, zero heap allocation):**

| Node | Used by |
|---|---|
| `schedNode` | `Scheduler::ready[cpuId]` or `blocked` |
| `waitNode` | `WaitManager::waiters` |
| `sleepNode` | `SleepManager::sleepers` |
| `mutexWaitNode` | per-`Mutex` wait queue |

**savedCr3 rationale:** If a thread temporarily activates a child address space during `fork()`, the saved CR3 snapshot ensures the original address space is restored when the thread is rescheduled — not the transient child one.

---

## ELF loading

**Files:** `src/kernel/core/process/ElfImageBuilder.h`, `ElfLoader.h`, `ElfProcessImage.h`

```
ElfImageBuilder::build()
  ├─ ElfLoader::validate()       — check ELF magic (\x7fELF), arch, type
  ├─ Parse Elf32Ehdr             — entry, phoff, phnum
  ├─ For each Elf32Phdr (PT_LOAD):
  │   ├─ addressSpace->mapPage() for each vaddr page
  │   ├─ copy segment from file (filesz bytes)
  │   └─ zero remaining bytes (memsz - filesz → BSS)
  ├─ Copy argv to kernel buffer
  └─ Return ElfProcessImage { addressSpace, entry, stackTop, heapBase }
```

`ElfProcessImage` owns the constructed address space. `ProcessManager::create()` takes ownership and builds the `Process` object.

---

## Process creation flow

```
syscall: sysAdminProcess / cmpExecV
  → AdminProcess::createProcess(builder, priority)
    ├─ builder->build()              — ELF load + address space setup
    ├─ ProcessManager::create(image, priority)
    │   ├─ allocate PID
    │   ├─ new Process(image, pid, priority)
    │   └─ add to process table
    ├─ Process::addThread(entry, arg0, arg1)
    │   ├─ arch.cpu->createUserContext(entry, userStack)
    │   ├─ new Thread(context, process)
    │   ├─ ThreadManager::add(thread)
    │   └─ Scheduler::activate(thread)
    └─ return pid
```

---

## Thread block and wake

**Blocking a thread:**
```
SyncService::wait(thread, WaitReason, object)
  1. Under _syncLock: WaitManager::addWaiter(thread, reason, object)
  2. Scheduler::blockCurrent(reason)
  3. schedule() → context switch away
```

**Waking a thread:**
```
SyncService::notify(WaitReason, object)
  1. Under _syncLock: WaitManager::findWaiters(reason, object)
  2. For each waiter: Scheduler::wakeup(thread) → move to ready queue
  3. If woken thread has higher priority: schedule() → preempt current
```

---

## Zombie reaping

Threads become `THREAD_ZOMBIE` on exit but are not freed immediately — their kernel stack may still be referenced in the CPU pipeline. The scheduler defers cleanup to the next safe context switch.

Processes become zombie after their last thread exits. The parent calls `waitpid()` (`cmpWaitPid`) which blocks until the child is zombie, then `ProcessManager::reapZombies()` frees the process entry and notifies the parent.

---

## Handle table

**File:** `src/kernel/core/object/ProcessHandleTable.h`

Each process owns a `ProcessHandleTable` — a file descriptor table mapping integer handles (fd) to `IProcessHandleObject*` instances.

- fd 0, 1, 2 are reserved for stdin / stdout / stderr.
- `add(handle)` → returns next available fd.
- `get(fd)` → returns the handle object.
- `closeAll()` → called on process exit — closes all open handles.

Handle objects implement `IProcessHandleObject` and can represent files, sockets, devices, directories, or other kernel objects.
