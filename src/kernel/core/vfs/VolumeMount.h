#ifndef VOLUMEMOUNT_H
#define VOLUMEMOUNT_H
#include "../../contracts/filesystem/IVirtualMount.h"
//#include "IVirtualMount.h"   // → contracts/filesystem/

//Mount de un volumen FS montado. La letra se pasa en initialize() y
//determina getName() + el path que se reconstruye antes de delegar a
//VolumeManager. Un mismo binario sirve para varios volumenes: instanciar
//VolumeMount N veces con letras distintas (a, b, c, ...).
class VolumeMount : public IVirtualMount {
public:
    VolumeMount();
    void initialize(char letter);
    const char* getName() override { return name; }
    IProcessHandleObject* open(const char* path, int flags) override;

    //Namespace ops — soportadas por el volumen de FS.
    bool create(const char* path)                    override;
    bool mkdir (const char* path)                    override;
    bool remove(const char* path)                    override;
    bool rename(const char* from, const char* to)    override;

private:
    char name[2];   //{ letter, 0 } — string estable para getName()
    char letter;
    void makeVolumePath(char* buf, const char* rest);
};

#endif
