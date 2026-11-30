# mkfreeOS — Kernel Lock Hierarchy

Este documento define el **orden global de adquisición de locks** del kernel. Prevenir deadlocks requiere que TODOS los sitios que adquieran varios locks los tomen en el mismo orden — el orden aquí definido, de MENOR a MAYOR nivel.

## Regla básica

> Los locks se adquieren en orden **ascendente** de nivel.
> Se liberan en orden **descendente** (LIFO natural con `LockGuard`).

Si necesitás locks de nivel A y B con A<B: `lock(A); lock(B); … unlock(B); unlock(A);`.

Nunca lockear en orden inverso o mezclado entre threads. Excepción única documentada: `tryLock()` puede intentar cualquier nivel sin bloquear (retornar false si falla).

## Jerarquía (nivel = número, menor primero)

| Nivel | Lock | Tipo | Descripción |
|---|---|---|---|
| 10 | `heap.lock` | `SpinlockIrq` | `Malloc::malloc/free`. IRQ handlers pueden `new/delete`. |
| 20 | `pagePool.lock` | `SpinlockIrq` | `MemoryPool` (kernel-heap + DMA + MMIO pools). IRQs pueden allocar páginas. |
| 30 | `virtualMemory.lock` | `SpinlockIrq` | Physical page allocator, kernel page tables. |
| 40 | `processAddressSpace.lock` | `Spinlock` | Per-AS: mapPage/unmapPage. Cada AS tiene su lock; se toma sólo el del AS activo. |
| 50 | `processMgr.lock` | `Spinlock` | Tabla global de procesos (register/unregister/lookup). |
| 51 | `threadMgr.lock` | `Spinlock` | Tabla global de threads. |
| 60 | `waitMgr.lock` | `SpinlockIrq` | Lista de waiters. IRQs pueden `notify` (timer). |
| 61 | `sleepMgr.lock` | `SpinlockIrq` | Lista de sleepers. Timer IRQ despierta expired. |
| 70 | `scheduler.lock` | `SpinlockIrq` | Runqueue global. Timer IRQ preempta. |
| 80 | `ipc.lock` | `Spinlock` | Message queues del IPC service. |
| 81 | `socket.lock` (per-socket) | `Spinlock` | Cada socket AF_LOCAL su propio lock. |
| 90 | `handleTable.lock` (per-process) | `Spinlock` | Cada `IProcessHandleTable` su lock. |
| 100 | `filesystem.lock` | `Mutex` | FAT + VFS. Sleeping — I/O de disco bloqueante. |
| 200 | `log.lock` | `Spinlock` | `core.log.printf` (cosmético; evita mezcla). |

## Estado actual (2025)

**Nada de esto está implementado todavía**. El kernel es non-preemptible durante syscalls (`cli` en `asm_syscall`) → hay big-lock implícito.

Este documento es la referencia PARA CUANDO se agreguen los locks (Fase 2 del plan de migración SMP-first).

## Reglas de estilo

1. **Un solo lock por default**: no adquirir dos locks si no es estrictamente necesario.
2. **LockGuard siempre**: usar `LockGuard<T>` en vez de `lock()/unlock()` manual — cubre early-returns.
3. **Sleeping mutex sólo para I/O**: `Mutex` (bloquea via SyncService) sólo si la operación puede tardar >100μs. Para todo lo demás, `Spinlock`.
4. **SpinlockIrq cuando IRQ toca el dato**: si el mismo dato lo accede un IRQ handler, usar `SpinlockIrq` (deshabilita IRQs).
5. **No lockear sobre datos ya kill-protegidos**: p.ej. si el dato es per-CPU (`PerCpu<T>`), no necesita lock.

## Debug futuro

Cuando `KASSERT` esté ampliamente usado, agregar un chequeo opcional que valide el orden en tiempo real:
- Cada `LockGuard` push su nivel a un stack per-thread.
- Al lockear, `KASSERT(niveActual > tope-del-stack)`.
- Detecta violaciones de orden en dev builds.

Fuera de scope de Fase 1.
