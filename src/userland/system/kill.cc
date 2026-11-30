#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

//kill <tid> — termina un thread por id. MVP: el kernel solo expone
//cancelThread por tid (pthread_cancel). Para matar un proceso completo
//necesitariamos un syscall killProcess(pid) — pendiente. Mientras tanto,
//funciona sobre threads simples (procesos con 1 solo thread).
int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("usage: kill <tid>\n");
        return 1;
    }
    int tid = atoi(argv[1]);
    if (pthread_cancel((pthread_t) tid) != 0) {
        printf("kill: failed to cancel thread %d\n", tid);
        return 1;
    }
    return 0;
}
