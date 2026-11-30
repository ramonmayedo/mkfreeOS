#include "collectionitem.h"

CollectionItem::CollectionItem(const char* atext, GgraphicsBitmap* aicon)
    : text(atext ? atext : ""),
      icon(aicon),
      userData(0) {}
