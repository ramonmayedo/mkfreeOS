#ifndef COLLECTIONITEM_H
#define COLLECTIONITEM_H
#include "../../basics/cstring.h"

class GgraphicsBitmap;

class CollectionItem {
public:
    CollectionItem(const char* text, GgraphicsBitmap* icon = 0);

    string           text;
    GgraphicsBitmap* icon;      //no owned
    void*            userData;  //no owned
};

#endif
