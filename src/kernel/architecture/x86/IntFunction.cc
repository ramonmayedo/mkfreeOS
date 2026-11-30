/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
 */

#include "IntFunction.h"
#include "X86Components.h"
#include "../intel/IrqVectors.h"
#include "../arch.h"
#include "../../core/score.h"   //KernelCore (core.schedulerService)

extern X86Components x86;
extern Arch          arch;
extern KernelCore    core;

void c_passint() {
    x86.intHandler.eoi();
}

//Timer IRQ handlers — thin dispatch. El counter+scheduler tick vive en el
//callback registrado por AdminProcess (patron IdeController). El decrement de
//x86KernelDelay se hace aqui porque es estado arch-interno (Lapic boot wait).

void c_int_timer() {
    x86.intHandler.eoi();
    if (x86KernelDelay > 0) x86KernelDelay--;
    x86.intHandler.dispatch(X86_IRQ_PIT_TIMER);   //→ AdminProcess::tick via handlers[]
}

void c_lapic_timer() {
    x86.intHandler.eoi();
    if (x86KernelDelay > 0) x86KernelDelay--;
    x86.intHandler.dispatch(X86_IRQ_APIC_TIMER);   //→ AdminProcess::tick via handlers[]
}

//IPI de reschedule (Fase 3a-3): otro CPU nos aviso que hay trabajo nuevo en
//nuestro ready queue. Solo EOI + IRET; el IRET despierta el hlt del idle loop
//de SchedulerService::schedule y pickNext() re-corre naturalmente.
void c_ipi_reschedule() {
    x86.intHandler.eoi();
}

void c_int_keyboard() {
    x86.intHandler.dispatch(X86_IRQ_KEYBOARD);   //IRQ1 = teclado PS/2
    x86.intHandler.eoi();
}

void c_int_disk0() { x86.intHandler.dispatch(X86_IRQ_DISK_0); }
void c_int_disk1() { x86.intHandler.dispatch(X86_IRQ_DISK_1); }

void c_mouse_ps2() {
    x86.intHandler.dispatch(X86_IRQ_MOUSE);   //IRQ12 = mouse PS/2
    x86.intHandler.eoi();
}

void c_gp() {
    arch.eventHandler->onException(EX_GENERAL_PROTECTION, 0);
}

void c_page_fault() {
    u32 addr;
    u32 *ebpVal;
    asm volatile("mov %%cr2,%0"  : "=r"(addr));
    asm volatile("mov %%ebp, %0" : "=m"(ebpVal));
    u32 errorCode = ebpVal[14];        //error code push por CPU antes de EIP (offset 56)
    u32 faultEip  = ebpVal[15];        //Fase 9: EIP userspace donde ocurrio el fault
    arch.eventHandler->onPageFault((void*)addr, errorCode, faultEip);
}

void c_syscall() {
    u32 noSystemCall, parameter1, parameter2, parameter3, parameter4, parameter5, ret, *ebp;
    asm volatile("movl %%ebp,%0" : "=m"(ebp));
    asm volatile("movl %%eax,%0" : "=m"(noSystemCall));
    asm volatile("movl %%ecx,%0" : "=m"(parameter1));
    asm volatile("movl %%edx,%0" : "=m"(parameter2));
    asm volatile("movl %%ebx,%0" : "=m"(parameter3));
    asm volatile("movl %%esi,%0" : "=m"(parameter4));
    asm volatile("movl %%edi,%0" : "=m"(parameter5));
    arch.eventHandler->saveCurrentContext(ebp);
    ret = arch.eventHandler->onSyscall(noSystemCall, parameter1, parameter2, parameter3, parameter4, parameter5);
    ebp[13] = ret;
}

void c_bootCpus() {
    if (x86.log) x86.log->printf("CPU %i running /n", x86.intHandler.getLapicId());
    //Fase 3a-2b: cargar IDT ANTES de habilitar cualquier IRQ. El trampolin solo
    //carga GDT/TSS; sin lidt el primer IRQ del LAPIC timer triple-faultea.
    x86.modeProtected.loadIdt();
    //Enable LAPIC local del AP + timer periodico para preempcion.
    x86.intHandler.initializeApLapic();
    //Entra al scheduler. curr per-CPU=0 → primer schedule pasa prev=NULL a
    //contextSwitch1: switch_context asm skipea el save y carga next stack.
    //Si ready vacia → idle() hasta proximo tick del LAPIC timer local.
    core.schedulerService.schedule();
    //Safety si schedule() retorna: timer LAPIC nos despertara.
    while (1) {
        asm volatile("sti; hlt; cli");
    }
}