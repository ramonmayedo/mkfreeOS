#ifndef HANDLEIDS_H
#define HANDLEIDS_H

//IIDs para IProcessHandleObject::queryInterface — paralelo a eDeviceIID pero
//en su propio espacio de nombres para no acoplar el mundo de handles con el
//de devices. Numeracion arranca en 1 (los dos espacios no se cruzan).
enum eHandleIID {
    IID_HANDLE_SEMAPHORE = 1,   //queryInterface devuelve ISemaphoreObject*
    IID_HANDLE_DIRECTORY = 2,   //queryInterface devuelve IDirectoryObject*
    IID_HANDLE_SOCKET    = 3,   //queryInterface devuelve ISocketObject* (bind/listen/accept/connect)
    //Futuro: IID_HANDLE_TIMER, IID_HANDLE_FILE, ...
};

#endif
