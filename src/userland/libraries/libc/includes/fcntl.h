#ifndef FCNTL_H
#define FCNTL_H
#define O_RDONLY   0x1
#define O_WRONLY   0x2
#define O_RDWR     0x3
//Kernel usa los mismos bits para FILE_TRUNCATE/FILE_CREATE en fopen.
#define O_TRUNC    0x4
#define O_CREAT    0x8
#define O_NONBLOCK 04000
#endif
