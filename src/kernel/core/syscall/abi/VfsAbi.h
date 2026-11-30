#ifndef VFSABI_H
#define VFSABI_H

//SYNC WITH: library/includes/ y cualquier userspace stub que despache
//subcomandos de sysFileSystem. Cambios aquí rompen el ABI kernel↔userspace.

//Subcomandos de sysFileSystem
#define NEW_FOLDER            0x1    //Crear Nuevo Directorio
#define NEW_FILE              0x2    //Crear Nuevo Archivo
#define SET_DIR_WORK          0x3    //Fijar directorio de trabajo a partir del directorio raiz
#define OPEN_DIR              0x4    //Abrir directorio a partir del directorio
#define RENAME                0x5    //Renombrar un archivo
#define GET_NEXT_FILE         0x6    //Obtener el siguiente archivo
#define OPEN_FILE             0x7    //Abre un archivo
#define READ_FILE             0x8    //Lee una archivo
#define WRITE_FILE            0x9    //Escribe un archivo
#define SEEK_CUR_FILE         0xA    //Cambia la posicion del cursor realativa al cursor
#define SEEK_END_FILE         0xB    //
#define SEEK_SET_FILE         0xC    //Incrementa la posicion del archivo al comienzo
#define DELETE_FILE           0xE    //Borrar un archivo
#define DELETE_FOLDER         0xF    //Borrar Carpeta
#define RENAME_FILE           0x10   //Renombrar Archivo
#define MOVE_FILE             0x11   //Mueve de una ruta a otra un archivo

//Flags de open()/create()
#define FILE_R                0x1    //Flag Lectura de Archivo
#define FILE_W                0x2    //Flag Escritura de Archivo
#define FILE_RW               0x3    //Lectura y Escritura de Archivo
#define FILE_TRUNCATE         0x4    //Sobrescribe un archivo
#define FILE_CREATE           0x8    //Crea un archivo
#define DIR_R                 0x10   //Lectura de Directorio

//Modos de seek()
#define SEEK_SET              0x0    //Cursor a posicion inicial del archivo
#define SEEK_CUR              0x1    //Fijar a posicion indicada el puntero del archivo
#define SEEK_END              0x2    //Ir a posicion final del archivo

//Códigos de error VFS
#define NAME_MAX_LENGHT       0x1   //Si el nombre excede 240 caracteres
#define NAME_INVALID          0x2   //Nombre invalido
#define FILE_NO_EXIST         0x3   //El archivo no existe
#define DIRECTORY_ENTRY_FULL  0x4   //No hay entradas vacias en el directorio
#define FILE_EXIST            0x6
#define COMMAND_INVALID       0x8   //Comando Invalido

#define FIND_END              0x1

#endif
