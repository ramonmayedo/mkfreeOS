#ifndef UNISTD_H
#define UNISTD_H

#include <stddef.h>
#include <sys/types.h>

//POSIX unistd — procesos, memoria de heap, timers, I/O low-level.
//Semaforos: <semaphore.h>. IPC: <ipc.h>. Shared memory: <sys/shm.h>. Ioctl: <sys/ioctl.h>.

extern char **environ;   //array de "KEY=VAL" null-terminated (NULL si sin entorno)

void*                       sbrk  (intptr_t incSize);
__attribute__((noreturn)) void exit (int status);
__attribute__((noreturn)) void _exit(int status);        //POSIX: sin flush ni atexit
int                          execv   (const char *path, char *const argv[]);
int                          execve  (const char *path, char *const argv[], char *const envp[]);
//Extension mkfree: redirige stdin/stdout(=stderr) del hijo a los fds indicados
//del padre. Los fds del padre siguen vivos tras la llamada (retain interno).
int                          execv_io(const char *path, char *const argv[], int fdIn, int fdOut);
//Bloquea hasta que el proceso `pid` termine. `status` y `options` se ignoran
//en el MVP; siempre blocking. Devuelve `pid` en exito.
pid_t                        waitpid (pid_t pid, int *status, int options);
pid_t                        getpid(void);

//sleep POSIX toma SEGUNDOS. Para milisegundos usar msleep (extension no-POSIX).
//Para microsegundos usar usleep (POSIX).
unsigned int                 sleep (unsigned int seconds);
int                          usleep(useconds_t us);
void                         msleep(int ms);
void                         sync  (void);

//POSIX low-level I/O — impl en unistd_io.cc.
int     open (const char *path, int flags, ...);
ssize_t read (int fd, void*       buffer, size_t count);
ssize_t write(int fd, const void* buffer, size_t count);
int     close(int fd);
off_t   lseek(int fd, off_t offset, int whence);

//POSIX: borrar directorio (contrapartida de mkdir en sys/stat.h).
int     rmdir(const char *path);

#endif
