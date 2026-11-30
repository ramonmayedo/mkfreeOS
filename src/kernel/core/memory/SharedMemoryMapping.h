#ifndef SHAREDMEMORYMAPPING_H
#define SHAREDMEMORYMAPPING_H
#include "../../defines/types.h"

class SharedMemoryRegion;
class ProcessAddressSpace;

//View per-address-space de una SharedMemoryRegion. Una instancia por cada
//shmat() exitoso; vive en ProcessAddressSpace::sharedMappings. En fork() se
//clona en el hijo (retain al region comun). Al detach() unmap del address
//space y release() del region (puede liberarlo si zombie y refs→0).
//NO hereda IProcessHandleObject — SHM no es un fd/stream.
class SharedMemoryMapping {
public:
    SharedMemoryMapping(SharedMemoryRegion* region, ProcessAddressSpace* space);
    ~SharedMemoryMapping();

    bool attach();
    void detach();

    SharedMemoryRegion* region() const { return _region; }
    void*               vaddr()  const { return _vaddr; }

private:
    SharedMemoryRegion*  _region;
    ProcessAddressSpace* _space;
    void*                _vaddr;
    bool                 _attached;
};

#endif
