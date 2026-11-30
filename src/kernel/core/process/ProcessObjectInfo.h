#pragma once
#include "../../contracts/object/IProcessHandleObject.h"
#include "Process.h"

class ProcessObjectInfo : public IProcessHandleObject {
public:
    ProcessObjectInfo(Process* p);
    ~ProcessObjectInfo() override;
    int read(void* buffer, u32 size) override;
    int getSize() override;
    const char* typeName() const override { return "process-info"; }
private:
    void generate();
    u32  calculateCpu();
    //Devuelve el string mostrado en el JSON. Para fds bien-conocidos (stdin,
    //stdout, stderr) devuelve el rol semantico; para el resto delega en
    //h->typeName() (defaults a "handle" si el concreto no hace override).
    static const char* handleTypeName(int fd, IProcessHandleObject* h);
    Process* p_;
    char* json_;
    u32   offset_;
    u32   length_;
    bool  generated_;
};
