#include "ilistmodel.h"

string IListModel::data(int /*row*/, const char* /*columnId*/) const {
    return string("");
}

void IListModel::sort(const char* /*columnId*/, bool /*ascending*/) {
    // no-op por defecto
}
