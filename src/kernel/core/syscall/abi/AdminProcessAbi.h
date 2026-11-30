#ifndef ADMINPROCESSABI_H
#define ADMINPROCESSABI_H

//SYNC WITH: library/includes/ stubs que despachen sysAdminProcess.
//Subcomandos de sysAdminProcess.

enum commandAdminProcess {
    cmpExecV = 1, cmpExit = 2,
    cmpCreateThread = 3,   //(trampoline_eip, start_routine, arg) → tid
    cmpKillThread   = 4,   //(tid) → 0/-1  — semantica pthread: retval=0 + notify joiner
    cmpSrbk = 5,
    cmpSendCommand = 6, cmpGetCommand = 7, cmpGetPid = 8,
    cmpReadBufferIPC = 10, cmpWriteBufferIPC = 11,
    cmpSharedMemory = 12,
    cmpSleep = 13,

    //pthread — nuevos
    cmpExitThread    = 14,  //(retval) → noreturn
    cmpJoinThread    = 15,  //(tid, void** retval_out) → 0/-1
    cmpDetachThread  = 16,  //(tid) → 0/-1
    cmpGetThreadId   = 17,  //() → tid
    cmpYieldThread   = 18,  //() → 0

    //pthread_cond — slice 3
    cmpCondWait      = 19,  //(cond_addr, mutex_sem_fd) → 0/-1; unlock+wait atomico
    cmpCondSignal    = 20,  //(cond_addr) → 0; wake 1
    cmpCondBroadcast = 21,  //(cond_addr) → 0; wake all

    //waitpid — bloquea el caller hasta que el proceso `pid` termine.
    //Necesario en shells para no imprimir el prompt siguiente antes de que
    //el hijo termine de escribir su output.
    cmpWaitPid       = 23   //(pid) → 0 (siempre)
};

//Opciones opcionales para cmpExecV. Si el ptr es nullptr (default), el hijo
//hereda fd 0/1/2 del padre. Si no, usa los fds indicados. Extensible: futuros
//campos (envp, cwd, umask, ...) sin romper ABI.
struct ExecOptions {
    int stdinFd;
    int stdoutFd;
    int stderrFd;
};

#endif
