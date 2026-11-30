# Scheduler

The scheduler is policy-driven and SMP-aware. Scheduling logic is decoupled from the runqueue via the `ISchedulerPolicy` contract.

**Files:** `src/kernel/core/scheduler/`

---

## ISchedulerPolicy — scheduling contract

```cpp
class ISchedulerPolicy {
    virtual void onCreate   (Thread*) = 0;  // thread registered — init accounting
    virtual void onActivate (Thread*) = 0;  // about to run — recompute quantum
    virtual void onDeactivate(Thread*) = 0; // preempted or blocked
    virtual bool onTick     (Thread*) = 0;  // timer IRQ — return true to preempt
};
```

---

## RoundRobinPolicy

**File:** `src/kernel/core/scheduler/RoundRobinPolicy.h`

Implements an adaptive quantum using an Exponential Moving Average (EMA).

**ControlTime struct (embedded in Thread):**
```cpp
struct ControlTime {
    u32 plannedTime;          // quantum for this activation (microseconds)
    u32 beforeConsumedTime;   // consumed time snapshot at activation start
    u32 timeConsumed;         // total CPU time used by this thread
    u32 filter;               // EMA filter coefficient (0–100)
};
```

**Quantum formula:**
```
plannedTime = (filter * recentConsumption + (100 - filter) * standardTime) / 100
```

- High `filter` → quantum follows recent behavior closely (CPU-bound threads).
- Low `filter` → quantum is closer to `standardTime` (I/O-bound threads get longer quanta, fewer context switches).

`onTick()` decrements remaining quantum; returns `true` when exhausted.

---

## Scheduler

**File:** `src/kernel/core/scheduler/Scheduler.h`

Manages per-CPU ready queues and a global blocked list.

```
Per-CPU:
  PerCpu<ReadyQueue>  ready          — runnable threads, one queue per CPU
  PerCpu<Thread*>     curr           — currently executing thread

Global:
  LockedIntrusiveList<Thread>  blocked  — sleeping/waiting threads
```

**Thread assignment:** New threads are assigned to a CPU via a round-robin `nextCpuAssign` counter serialized under `_addLock`. Once assigned, a thread stays on its birth CPU's queue.

**Intrusive lists:** Thread embeds its own list nodes (`schedNode`, `waitNode`, `sleepNode`). No heap allocation occurs during queue operations.

```cpp
void add(Thread*);              // assign CPU, register with policy
void activate(Thread*);         // move to ready[cpuId]
void deactivateCurrent();       // move current thread to blocked
Thread* pickNext();             // select next thread from ready[cpuId]
void wakeup(Thread*);           // move from blocked to ready
void tick(Thread* current);     // called per timer IRQ → policy->onTick()
```

**Preemption counter:** `_preemptCount > 0` disables preemption. Used during critical process operations (e.g., `killCurrentProcess`).

---

## Context switching

Context switching is done by `IArchCPU::switchContext()`.

**x86 flow:**
1. `switchContext(&oldStack, newStack)` — saves all callee-saved registers onto the old kernel stack, then loads `newStack` and pops the new thread's saved state.
2. `setKernelStack(newThread->kernelStackTop)` — updates `TSS.esp0` so the next ring-0 entry (syscall / IRQ) uses the correct kernel stack.
3. `arch.virtualMemory->activateAddressSpace(newThread->savedCr3)` — loads CR3 if the new thread belongs to a different address space.

**savedCr3:** Each thread snapshots the active CR3 on each context switch. This is necessary because a thread may temporarily activate a child address space during `fork()` — the saved value ensures the correct address space is restored when the thread is re-scheduled.

---

## SMP scheduling

- Each CPU runs its own `pickNext()` on its local `ready[cpuId]` queue.
- When a thread is woken on a remote CPU, `arch.cpu->sendReschedIpi(cpuId)` fires an IPI to trigger an immediate reschedule on that CPU.
- The global blocked list is shared across CPUs and protected by `LockedIntrusiveList` (intrusive + `SpinlockIrq`).

---

## Timer tick flow

```
10 ms hardware timer IRQ (PIT8253 / LAPIC timer)
  → IntHandler dispatches IRQ 0
    → AdminProcess_timer_irq()
      ├─ if (cpuId == 0): clock->onTick()       // advance wall clock on BSP only
      ├─ SleepManager::tick()                    // wake up expired sleepers
      └─ Scheduler::tick(currentThread)
           └─ policy->onTick(curr)              // returns true if quantum exhausted
                → deactivateCurrent()
                → pickNext()
                → activate(next)
                → (IPI to remote CPU if needed)
  → iret → resume selected thread
```

---

## WaitManager and SleepManager

**Files:** `src/kernel/core/process/WaitManager.h`, `SleepManager.h`

Both use intrusive lists embedded in `Thread` — no heap allocation per wait/sleep.

**WaitManager:** Tracks all threads blocked on a `(WaitReason, object)` pair. `SyncService::notify()` scans this list to find threads to wake.

**SleepManager:** Tracks time-based sleeps via per-thread `wakeupTick`. `tick()` is called every timer IRQ; expired threads are moved back to the ready queue.
