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

//POSIX-style System V shared memory sobre sysSharedMemory.
//shmget crea/obtiene un shmid (namespace kernel). shmat hace el attach real
//via el kernel — devuelve la direccion virtual mapeada en este proceso.
//shmdt desataca y avisa al kernel. shmctl soporta IPC_STAT y IPC_RMID.
//Cache local (shm_mapping) mantiene shmid→addr para responder a shmat
//repetido sin re-syscall y para poblar size en IPC_STAT.
#include "../includes/sys/shm.h"
#include "../includes/syscall.h"
#include "../includes/sys/types.h"

//SYNC WITH: kernel/core/syscall/abi/SharedMemoryAbi.h
enum commandSharedMemory {
    cmsGetZone     = 1,
    cmsAddZone     = 2,
    cmsSharedZone  = 3,
    cmsDetachZone  = 4,
    cmsCtlZone     = 5
};

#define SHM_CACHE_MAX 16

//Mappings LOCALES a este proceso. Reverse-lookup addr→shmid para shmat
//repetido y para pasar size en IPC_STAT sin nueva syscall.
struct shm_mapping {
    int    shmid;
    void  *addr;
    size_t size;
    int    used;
};

static shm_mapping g_shm_mappings[SHM_CACHE_MAX];

static shm_mapping* mapping_find_by_id(int id) {
    for (int i = 0; i < SHM_CACHE_MAX; i++)
        if (g_shm_mappings[i].used && g_shm_mappings[i].shmid == id)
            return &g_shm_mappings[i];
    return 0;
}

static shm_mapping* mapping_find_by_addr(const void *addr) {
    for (int i = 0; i < SHM_CACHE_MAX; i++)
        if (g_shm_mappings[i].used && g_shm_mappings[i].addr == addr)
            return &g_shm_mappings[i];
    return 0;
}

static int mapping_alloc(int id, void *addr, size_t size) {
    for (int i = 0; i < SHM_CACHE_MAX; i++) {
        if (!g_shm_mappings[i].used) {
            g_shm_mappings[i].shmid = id;
            g_shm_mappings[i].addr  = addr;
            g_shm_mappings[i].size  = size;
            g_shm_mappings[i].used  = 1;
            return 0;
        }
    }
    return -1;
}

int shmget(key_t key, size_t size, int shmflg) {
    int id = (int) sysCall_4(sysSharedMemory, cmsGetZone,
                             (int) key, (u32) size, (u32) shmflg);
    return (id < 0) ? -1 : id;
}

void *shmat(int shmid, const void *shmaddr, int shmflg) {
    (void) shmaddr; (void) shmflg;
    //Si ya lo teniamos mapeado en este proceso, devolvemos el mismo addr —
    //el kernel mapea siempre en la misma virt address para todos los procesos,
    //y no vale la pena crear dos SharedMemoryMapping en el kernel.
    shm_mapping *cached = mapping_find_by_id(shmid);
    if (cached) return cached->addr;

    size_t size_out = 0;
    u32 addr = sysCall_3(sysSharedMemory, cmsSharedZone,
                         (u32) shmid, (uintptr_t) &size_out);
    if (addr == 0) return (void*) -1;

    void *p = (void*) (uintptr_t) addr;
    if (mapping_alloc(shmid, p, size_out) < 0) {
        //Cache lleno — soltamos el attach para no dejar el mapping huerfano.
        sysCall_2(sysSharedMemory, cmsDetachZone, (uintptr_t) p);
        return (void*) -1;
    }
    return p;
}

int shmdt(const void *shmaddr) {
    if (shmaddr == 0) return -1;
    shm_mapping *m = mapping_find_by_addr(shmaddr);
    if (!m) return -1;
    int r = (int) sysCall_2(sysSharedMemory, cmsDetachZone, (uintptr_t) shmaddr);
    m->used = 0;
    return r;
}

int shmctl(int shmid, int cmd, struct shmid_ds *buf) {
    if (cmd == IPC_STAT) {
        if (!buf) return -1;
        u32 size_out = 0;
        int r = (int) sysCall_4(sysSharedMemory, cmsCtlZone,
                                (u32) shmid, (u32) IPC_STAT, (uintptr_t) &size_out);
        if (r < 0) return -1;
        buf->shm_segsz = (size_t) size_out;
        shm_mapping *m = mapping_find_by_id(shmid);
        if (m) m->size = (size_t) size_out;
        return 0;
    }
    if (cmd == IPC_RMID) {
        return (int) sysCall_4(sysSharedMemory, cmsCtlZone,
                               (u32) shmid, (u32) IPC_RMID, 0);
    }
    return -1;
}
