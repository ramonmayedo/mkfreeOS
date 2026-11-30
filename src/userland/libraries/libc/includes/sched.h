#ifndef SCHED_H
#define SCHED_H

//POSIX scheduling — por ahora solo el yield voluntario. El resto de la API
//(sched_setscheduler, sched_getparam, ...) queda para tareas futuras.

#ifdef __cplusplus
extern "C" {
#endif

int sched_yield(void);

#ifdef __cplusplus
}
#endif

#endif
