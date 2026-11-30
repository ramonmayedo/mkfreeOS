#ifndef X64_DEBUG_H
#define X64_DEBUG_H

#include "../IArchDebug.h"

class X64Debug : public IArchDebug {
public:
    void captureRegisters(RegisterDump& dump) override;
};

#endif
