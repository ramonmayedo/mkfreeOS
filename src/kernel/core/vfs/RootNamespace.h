#ifndef ROOTNAMESPACE_H
#define ROOTNAMESPACE_H
#include "../../defines/types.h"
#include "../../libs/collections/List.h"
#include "../../contracts/filesystem/IVirtualMount.h"
//#include "IVirtualMount.h"   // → contracts/filesystem/

class IProcessHandleObject;

//Namespace raiz del VFS. Tabla de IVirtualMount* indexada por getName().
//Todas las ops (open + create/mkdir/remove/rename) splitean el primer
//segmento y delegan en el mount matching. open("") lista todos los mounts
//como directorio raiz. Cross-mount rename → false.
class RootNamespace {
public:
    void initialize();
    void addMount(IVirtualMount* m);
    IProcessHandleObject* open(const char* path, int flags);
    bool create(const char* path);
    bool mkdir (const char* path);
    bool remove(const char* path);
    bool rename(const char* from, const char* to);
private:
    List<IVirtualMount*> mounts;
    IProcessHandleObject* openRootDirectory();
    IVirtualMount*        findMount(const char* first, u32 firstLen);
};

#endif
