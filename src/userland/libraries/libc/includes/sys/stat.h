#ifndef SYS_STAT_H
#define SYS_STAT_H
#include "types.h"

//POSIX: crear directorio. El parametro mode se ignora por ahora — el kernel
//aun no soporta permisos. Se preserva la firma POSIX para no romper ports.
int mkdir(const char *path, mode_t mode);

#endif
