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

#ifndef I_ARCH_CPU_H
#define I_ARCH_CPU_H

#include "../defines/types.h"
#include "IArchThreadContext.h"
#include "../contracts/devices/ICpuDevice.h"

//Frame capturado por IArchCPU::backtrace. POD, safe en freestanding.
struct BacktraceFrame {
    u32 eip;   //return address del frame (x86: frame[1])
    u32 ebp;   //frame pointer del frame (para debug)
};

//Interfaz arch-especifica: agrupa TODO lo que es singleton por arquitectura
//relacionado con CPU/threading:
//  - idle (HLT/WFI)
//  - setKernelStack (TSS.esp0 / SP_EL1)
//  - switchContext (machine-level context switch)
//  - createUserContext (factory de IArchThreadContext per-thread)
//
//IArchThreadContext queda separado — es per-instance (uno por Thread), guarda
//estado (regs) y se aloca con createUserContext.
class IArchCPU {
public:
    virtual ~IArchCPU() {}

    //Suspende la CPU hasta la proxima interrupcion.
    //x86: sti; hlt; cli. ARM: WFI. RISC-V: WFI.
    virtual void idle() = 0;

    //Configura la kernel stack que la CPU usara en la proxima entrada
    //a kernel (syscall/IRQ) desde userland.
    //x86: escribe TSS.esp0. ARM64: SP_EL1.
    virtual void setKernelStack(u64 stack) = 0;

    //Cambia el contexto de kernel de un thread a otro. Salva callee-saved
    //regs en la stack saliente, guarda el SP en *oldStack (si no es NULL),
    //carga newStack como SP y restaura callee-saved del entrante.
    virtual void switchContext(u64* oldStack, u64 newStack) = 0;

    //Factory: aloca e inicializa un contexto arch-especifico per-thread.
    virtual IArchThreadContext* createUserContext(u64 entryPoint, u64 userStack) = 0;

    //Factory para kernel task (thread residente en anillo 0). El contexto
    //arma un frame IRET intra-anillo con `arg` pre-pusheado para cdecl.
    virtual IArchThreadContext* createKernelContext(u64 entryPoint, u64 arg) = 0;

    //Reinicia / apaga el sistema. x86: architecture.reset/shutDown.
    virtual void reset() = 0;
    virtual void shutDown() = 0;

    //Inicializacion de plataforma — llamadas desde start() en orden de arranque.
    virtual void initialize() = 0;           //CPU init — x86: cpu.initialized() (GDT, modo protegido)
    virtual void initializeTimer() = 0;      //Timer — x86: pit8253.initialize()
    virtual void initializeSMP() = 0;        //SMP cores — x86: cpu.smp.initialized()
    virtual void initializeCPUs() = 0;       //todas las CPUs post-IRQ — x86: cpu.initializedCpus()
    virtual const char* getVendor() = 0;     //vendor string — x86: cpu.getcpuVendor()
    virtual ICpuDevice* getDevice() = 0;     //device del procesador fisico — disponible tras initialize()
    virtual void startKernel() = 0;          //TSS + ltr — x86: kgdt[7].dacces=0xE9 + asm ltr

    //---- Fase 1 SMP-first: identidad y conteo de CPUs ----------------------

    //ID del CPU que está ejecutando esta llamada. x86: LAPIC ID.
    //Valor estable per-CPU (0..cpuCount()-1 típicamente). Usado por PerCpu<T>
    //para indexar el array per-CPU.
    //IMPORTANTE: llamable sólo DESPUÉS de que el LAPIC esté inicializado.
    //Durante boot muy temprano (antes de initializeSMP) retorna 0.
    virtual u32 currentCpuId() = 0;

    //Cantidad total de CPUs disponibles en el sistema. Sirve como límite
    //superior para los arrays de PerCpu. En single-CPU (aún sin encender APs)
    //retorna 1 aunque haya más detectados.
    virtual u32 cpuCount() = 0;

    //Fase 3a-3: dispara IPI de reschedule al CPU targetCpuId (identidad
    //arch-especifica: x86 = LAPIC ID). Usado por Scheduler::add/wakeup para
    //despertar el target CPU si acaba de encolar un thread en su ready
    //remoto. Sin esto, el target CPU solo ve el nuevo thread al proximo
    //tick de su timer local (o nunca, si esta idle en hlt sin timer).
    //No-op si targetCpuId == currentCpuId() (caller ya debe filtrar).
    virtual void sendReschedIpi(u32 targetCpuId) = 0;

    //Captura backtrace de la pila actual usando el frame pointer arch-especifico.
    //Rellena `out` hasta `maxDepth` frames o hasta EBP invalido/no creciente.
    //Retorna cuantos frames se llenaron. NO imprime — el caller formatea.
    //x86: lee %ebp y camina frame[0]=nextEbp, frame[1]=retEip.
    virtual u32 backtrace(BacktraceFrame* out, u32 maxDepth) = 0;
};

#endif
