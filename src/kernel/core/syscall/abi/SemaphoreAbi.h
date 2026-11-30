#ifndef SEMAPHOREABI_H
#define SEMAPHOREABI_H

//SYNC WITH: userspace stubs que despachen sysExclusion.
//Subcomandos de sysExclusion. Semaforos como handles per-proceso.
//Valores 1..4 conservados por ABI de binarios existentes.

enum commandSemaphore {
    cmeNewSemaphore      = 1, //parameter2 = initialValue, devuelve fd
    cmeDelSemaphore      = 2, //parameter2 = fd, devuelve 1 si existia
    cmeWaitSemaphore     = 3, //parameter2 = fd  (antes cmeBlockSemaphore)
    cmeSignalSemaphore   = 4, //parameter2 = fd  (antes cmeUnblockSemaphore)
    cmeTryWaitSemaphore  = 5, //parameter2 = fd; 0 si adquirido, -1 si bloquearia
    cmeGetValueSemaphore = 6, //parameter2 = fd, parameter3 = int* userspace; escribe *value
};

#endif
