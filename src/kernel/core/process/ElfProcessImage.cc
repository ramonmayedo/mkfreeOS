#include "ElfProcessImage.h"

ElfProcessImage::ElfProcessImage(ProcessAddressSpace* aas, u32 aentry, u32 astackTop,
                                   u32 aheap, u32 athreadPool)
    : as(aas), entry(aentry), stackTop(astackTop), heap(aheap), threadPool(athreadPool) {}
