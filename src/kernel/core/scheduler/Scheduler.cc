#include "Scheduler.h"
#include "../process/Thread.h"
#include "../process/AdminProcess.h"   //THREAD_* + ADP_PRIORITY_*
#include "../KernelState.h"
#include "../../architecture/arch.h"
#include "../../defines/assert.h"       //KASSERT — invariantes de scheduling
extern Arch arch;

//Ctor: `ready` es PerCpu<ReadyQueue> — cada slot se default-construye con el
//NodeMember apuntando a Thread::schedNode. `blocked` (global) inicializa con
//NodeMember explicito. curr (PerCpu<Thread*>) se auto-init a 0.
Scheduler::Scheduler(ISchedulerPolicy* apolicy)
    : blocked(&Thread::schedNode),
      policy(apolicy), _preemptCount(0), nextCpuAssign(0) {}

Scheduler::~Scheduler() {
    //Listas se destruyen inline con el objeto (no hay heap). policy: NON-OWNING.
}

void Scheduler::initialize() {
    //LockedIntrusiveList se auto-inicializa. Mantenido por compat con IScheduler.
}

//Fase 3a-2b v2: asigna cpuId al thread nuevo con round-robin y lo encola en
//el runqueue de ESE cpu. Sin migration despues, asi que el thread se pega ahi.
//
//Fase 4c: RMW de nextCpuAssign bajo _addLock — sin esto, dos add() paralelos
//en CPUs distintos podian leer el mismo valor y asignar el mismo cpuId
//(round-robin roto, desbalance de load; no corrompe listas porque
//ready[cpuId].list.pushBack tiene su propio SpinlockIrq).
void Scheduler::add(Thread* t) {
    if (policy) policy->onCreate(t);
    u32 cpuCount = arch.cpu->cpuCount();
    if (cpuCount == 0) cpuCount = 1;
    _addLock.lock();
    t->cpuId = nextCpuAssign;
    nextCpuAssign = (nextCpuAssign + 1) % cpuCount;
    _addLock.unlock();
    ready[t->cpuId].list.pushBack(t);
    //Fase 3a-3: si el thread se encolo en un ready remoto, pincha ese CPU
    //via IPI para que rompa el hlt (si esta idle) o al menos pickee en su
    //proxima ventana de schedule. Sin esto, si el target CPU esta idle-hlt
    //y su LAPIC timer no dispara wake, el thread queda encolado forever.
    if (t->cpuId != arch.cpu->currentCpuId())
        arch.cpu->sendReschedIpi(t->cpuId);
}

//Saca el thread de dondequiera que esté (curr, ready-de-su-cpuId, o blocked).
//OJO SMP: `curr` es per-CPU. Solo el propio CPU sabe si un thread es SU curr;
//si otro CPU llama remove() sobre un thread que es curr en otro CPU, no lo
//encontramos aca. Fase 3a-3 cubrira ese caso con IPI de reschedule.
//
//Fase 4c: check + remove atomico bajo el lock de la lista candidata. Antes
//se leia t->state y t->schedNode.linked() sin lock, luego se actuaba —
//race con wakeup/block concurrente podia leer estado stale y remover de la
//lista equivocada. Ahora inspeccionamos state DENTRO del lock del candidato
//y aprovechamos el invariante Fase 3: state==THREAD_BLOCK ⇒ en blocked;
//else ⇒ en ready[cpuId] (o corriendo en otro CPU, fuera de alcance sin IPI).
//Los callers termination-path han hecho t->terminate() antes (state=ZOMBIE)
//asi que no habra transiciones state entrantes durante el remove.
void Scheduler::remove(Thread* t) {
    Thread*& myCurr = curr.get();
    if (myCurr == t) {
        myCurr = 0;
        return;
    }

    blocked.lock();
    if (t->schedNode.linked() && t->state == THREAD_BLOCK) {
        blocked.unlocked().remove(t);
        blocked.unlock();
        return;
    }
    blocked.unlock();

    LockedIntrusiveList<Thread>& rl = ready[t->cpuId].list;
    rl.lock();
    if (t->schedNode.linked() && t->state != THREAD_BLOCK) {
        rl.unlocked().remove(t);
        rl.unlock();
        return;
    }
    rl.unlock();
}

//Saca `t` de blocked si está ahí. Check+unlink atómicos bajo blocked.lock().
//API dedicada para cleanup al terminar un thread: sólo toca blocked, no busca
//en curr/ready — esa búsqueda multi-lista de remove() no es atómica cross-list.
//No-op si `t` no está en blocked (por ejemplo, wakeup concurrente lo movió a
//ready antes de que nosotros llegáramos).
void Scheduler::removeBlocked(Thread* t) {
    blocked.lock();
    if (t->schedNode.linked() && t->state == THREAD_BLOCK) {
        blocked.unlocked().remove(t);
    }
    blocked.unlock();
}

//Cross-CPU wakeup: encola en el ready del CPU dueño (t->cpuId), no del waker.
//Sin IPI (Fase 3a-3 TODO), el target CPU vera al thread en su proximo LAPIC
//timer tick (~1ms latencia max).
//
//Fix SMP: check + remove ATOMICO bajo blocked.lock(). Antes se leia
//t->state y t->schedNode.linked() sin lock -> race con block() /
//deactivateCurrent() en otro CPU podia dejar el thread en dos listas o en
//ninguna (list corrupt o lost wakeup). Ahora la transicion BLOCK->READY
//es indivisible respecto de otras transiciones sobre `blocked`.
void Scheduler::wakeup(Thread* t, int prio) {
    blocked.lock();
    if (t->state != THREAD_BLOCK || !t->schedNode.linked()) {
        //No estaba en blocked (o ya fue despertado por otro CPU) → no-op.
        blocked.unlock();
        return;
    }
    blocked.unlocked().remove(t);
    t->state = THREAD_READY;
    blocked.unlock();

    //ready[t->cpuId] tiene su propio SpinlockIrq — soltamos blocked antes
    //de tomarlo para no mantener dos SpinlockIrq simultaneamente.
    if (prio == ADP_PRIORITY_HIGHT) ready[t->cpuId].list.pushFront(t);
    else                            ready[t->cpuId].list.pushBack(t);

    //Fase 3a-3: mismo racional que Scheduler::add — si despertamos un thread
    //cuyo owner es otro CPU, IPI para que descubra el ready lleno. El caso
    //dominante es notify de socket/IPC/join desde un CPU X sobre un waiter
    //que dormia mapeado a CPU Y (Y idle en hlt → sin IPI, el timer local es
    //la unica esperanza).
    if (t->cpuId != arch.cpu->currentCpuId())
        arch.cpu->sendReschedIpi(t->cpuId);
}

Thread* Scheduler::current() { return curr.get(); }

//Fase 3a-2b v2: prev se devuelve al ready de SU cpuId (que es el CPU actual
//— prev estaba corriendo aqui). Blocked sigue global. Sin ventana race con
//otros CPUs: ready[me] es solo mio.
void Scheduler::deactivateCurrent() {
    Thread*& myCurr = curr.get();
    if (!myCurr) return;
    if (policy) policy->onDeactivate(myCurr);

    switch (myCurr->state)
    {
    case THREAD_RUN:
        ready.get().list.pushBack(myCurr);   //local — sin cross-CPU
        break;

    case THREAD_BLOCK:
        // El protocolo de bloqueo garantiza BLOCK + publicación en
        // Scheduler::blocked antes de liberar su lock y llamar schedule().
        KASSERT(myCurr->schedNode.linked());
        break;

    default:
        break;
    }

    myCurr = 0;
}

//pickNext local: solo mi runqueue. Si vacia → 0 (scheduler idlea).
//Sin work stealing en este pase (Fase 3a-2c).
Thread* Scheduler::pickNext() {
    return ready.get().list.popFront();
}

//Fase 4c: bundle atomico de "block self + publish en blocked". Reemplaza el
//antiguo pushBlocked(Thread*) suelto, cuyo contrato dependia de la
//repeticion `t->block(); pushBlocked(t);` en cada caller. Ahora el contrato
//vive en la firma:
//  - self-block: el thread se bloquea a si mismo (no cross-thread).
//  - state=BLOCK y push ocurren consecutivamente, sin ventana intermedia.
//  - Caller mantiene su lock del predicado alrededor de esta llamada; asi
//    un wakeup remoto no puede empezar antes de que el waiter este visible.
//NO toca curr — el thread sigue siendo curr hasta que schedule() ->
//deactivateCurrent() lo detecte con state=BLOCK y linked (verificado por
//KASSERT alli) y lo limpie.
void Scheduler::blockCurrent(u32 reason) {
    Thread* self = curr.get();
    KASSERT(self != 0);
    self->block(reason);      //state=BLOCK + filter
    blocked.pushBack(self);   //schedNode.linked = true bajo lock interno
}

void Scheduler::activate(Thread* t) {
    curr.get() = t;
    t->onActivate();
    if (policy)
        policy->onActivate(t);
}

bool Scheduler::tick() {
    Thread* myCurr = curr.get();
    if (!myCurr || !policy) return false;
    return policy->onTick(myCurr);
}

void Scheduler::disablePreemption() {
    _preemptCount++;
}

void Scheduler::enablePreemption() {
    if (_preemptCount > 0)
        --_preemptCount;
}

bool Scheduler::isPreemptionDisabled() const {
    return _preemptCount > 0;
}

//O(1): mi ready local + mi curr. Otros CPUs no cuentan aqui (podrian tener
//trabajo pero eso no ayuda a este CPU sin work stealing).
bool Scheduler::hasRunnable() {
    if (!ready.get().list.empty()) return true;
    Thread* myCurr = curr.get();
    return myCurr && myCurr->state != THREAD_BLOCK
                  && myCurr->state != THREAD_ZOMBIE;
}
