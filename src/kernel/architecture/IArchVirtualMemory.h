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

#ifndef I_ARCH_VIRTUAL_MEMORY_H
#define I_ARCH_VIRTUAL_MEMORY_H

#include "../defines/types.h"
#include "../core/memory/VmConstants.h"
#include "IPageTableVisitor.h"


// Initial virtual memory layout contract.
// Defined by the kernel and required by architecture backends.
// Any arch implementing IArchVirtualMemory must mount the kernel page
// directory at VM_KERNEL_PAGE_DIR and reserve VM_KERNEL_PAGE1..VM_KERNEL_PAGE1_END
// as the kernel page frame area.
#define VM_KERNEL_PAGE_DIR       0x003FF000
#define VM_KERNEL_PAGE1          0x00400000
#define VM_KERNEL_PAGE1_END      0x00800000


class IArchVirtualMemory
{
public:

    virtual ~IArchVirtualMemory() {}


    // Inicializa la unidad de memoria virtual de la arquitectura.
    // Ej: habilitar paging, preparar tablas iniciales, etc.
    virtual void initialize() = 0;


    // Crea un nuevo espacio de direcciones independiente.
    // Retorna un handle opaco gestionado por la arquitectura.
    //
    // physPageDir    = página física 4KB para el page directory (va a CR3)
    // virtualPageDir = dirección virtual donde el SW puede escribir el directory
    //                  Debe estar ya mapeada física→virtual antes de llamar aquí.
    //
    virtual void* createAddressSpace(
        void *physPageDir,
        void *virtualPageDir
    ) = 0;


    // Libera el handle opaco del espacio de direcciones.
    //
    // NO libera frames físicos ni virtuales — el caller los libera
    // antes de llamar a este método.
    //
    virtual void destroyAddressSpace(void* addressSpace) = 0;


    // Adaptador temporal: reconstruye un handle opaco desde los dos punteros
    // virtuales que el proceso mantiene actualmente:
    //   - physDir    : virt pointer a la pagina con entradas fisicas (la que
    //                  se carga a CR3, dereferenciable via kernel heap).
    //   - virtualDir : virt pointer a la pagina paralela con entradas virtuales
    //                  (para walks en software).
    //
    // Este metodo desaparece en un refactor futuro: cuando cada proceso guarde
    // permanentemente el handle `addressSpace` creado por `createAddressSpace()`,
    // ya no hara falta reconstruirlo desde punteros crudos y este adaptador
    // podra eliminarse. Conceptualmente en kernels mas maduros se evita porque
    // el addressSpace ya existe.
    //
    // El caller llama destroyAddressSpace() cuando termina con el handle.
    //
    virtual void* wrapAddressSpace(void *physDir, void *virtualDir) = 0;


    // Registra un page table (4KB) para la región virtual indicada.
    //
    // physTable    = dirección física del page table
    // virtualTable = dirección virtual donde el SW puede escribir el page table
    //                Debe estar ya mapeada física→virtual antes de llamar aquí.
    //
    // Llamar antes de mapPage() cuando el directorio no tiene page table
    // para ese rango de direcciones virtuales.
    //
    virtual bool registerPageTable(
        void* addressSpace,
        void* virtualAddress,
        void* physTable,
        void* virtualTable,
        u32   flags
    ) = 0;


    // Elimina el page table de la región virtual indicada.
    //
    // Solo borra la entrada del page directory — no libera frames físicos.
    // El caller libera physTable + virtualTable después de llamar aquí.
    //
    // Retorna false si no había page table registrado para ese rango.
    //
    virtual bool unregisterPageTable(
        void* addressSpace,
        void* virtualAddress
    ) = 0;


    // Crea un mapping:
    //
    // Virtual Address -> Physical Address
    //
    // addressSpace == nullptr:
    //      espacio global del kernel
    //
    // Retorna false si no existe page table para virtualAddress.
    // En ese caso el caller debe llamar registerPageTable() y reintentar.
    //
    virtual bool mapPage(
        void* addressSpace,
        void* virtualAddress,
        void* physicalAddress,
        u32 flags
    ) = 0;


    // Mapea una pagina de dispositivo (MMIO) en el espacio del kernel.
    // La arquitectura aplica cache-disabled internamente — el caller no necesita flags.
    virtual bool mapDevicePage(void* virtualAddress, void* physicalAddress) = 0;


    // Elimina un mapping:
    //
    // Virtual Address -> Physical Address
    //
    // No libera el frame físico.
    //
    virtual bool unmapPage(
        void* addressSpace,
        void* virtualAddress
    ) = 0;


    // Traduce una dirección virtual a física.
    //
    // Retorna nullptr si no existe mapping.
    //
    virtual void* translateAddress(
        void* addressSpace,
        void* virtualAddress
    ) = 0;


    // Cambia el espacio de direcciones activo en la CPU.
    //
    // Ej x86:
    //     cargar CR3
    //
    virtual void switchAddressSpace(
        void* addressSpace
    ) = 0;


    // Activa un espacio de direcciones de proceso por su handle nativo.
    //
    // handle: valor arch-especifico (x86: valor fisico para CR3;
    //         ARM64: TTBR0; RISC-V: satp). Opaco desde el kernel neutral.
    //
    virtual void activateAddressSpace(void* handle) = 0;


    // Activa el address space del kernel. Usado antes de destruir un
    // addressSpace de proceso mientras la CPU aun tiene CR3 apuntando a el
    // (killProcessRun): si el frame del page dir se libera y otro proceso
    // lo reusa, la MMU lee memoria basura.
    //
    virtual void activateKernelAddressSpace() = 0;


    // Lee el handle nativo del espacio de direcciones activo actualmente.
    // Simetrico a activateAddressSpace — util para guardar/restaurar el
    // espacio activo (fork, temporarios del setup de proceso).
    //
    virtual void* readActiveAddressSpace() = 0;


    // Invalida una entrada concreta de la TLB.
    //
    virtual void invalidatePage(
        void* virtualAddress
    ) = 0;


    // Copia los mappings compartidos del kernel
    // al nuevo espacio de direcciones.
    //
    // Ej:
    // - kernel text
    // - kernel heap
    // - drivers
    //
    virtual void cloneKernelMappings(
        void* addressSpace
    ) = 0;


    // Itera los mappings del espacio de direcciones y los entrega al visitor.
    //
    // El visitor recibe por cada pagina:     virtual + fisica.
    // El visitor recibe por cada page table: fisica + virtual (kernel heap).
    //
    // El caller decide la politica via el visitor:
    //   - liberacion de frames (deleteDirectoryPagesUser)
    //   - clonacion (fork)
    //   - marcar COW
    //   - dump de debugging
    //   - etc.
    //
    // Actualmente itera solo el rango de usuario (dir[256..768]); un flag
    // futuro podra ampliar a kernel/shared si hiciera falta.
    //
    virtual void walkAddressSpace(
        void*              addressSpace,
        IPageTableVisitor* visitor
    ) = 0;
};


#endif
