#ifndef IPAGEALLOCATOR_H
#define IPAGEALLOCATOR_H

#include "../../defines/types.h"

#define INVALID_PAGE_INDEX 0xFFFFFFFF

class IPageAllocator {
public:
    virtual ~IPageAllocator() {}

    virtual void initialize(
        u32 totalPages,
        u32 reservedPages,
        u8*  memory
    ) = 0;

    // Retorna indice de la primera pagina del bloque, o INVALID_PAGE_INDEX
    virtual u32  allocatePages(u32 count) = 0;

    virtual void freePages(u32 index, u32 count) = 0;

    virtual u32  totalPages() = 0;
    virtual u32  usedPages()  = 0;
};

#endif
