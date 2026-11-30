#include "PlacementManager.h"

Gpoint PlacementManager::placePopup(Gpoint anchor, Gsize popup, Grect screen) {
    int x = anchor.x();
    int y = anchor.y();
    if (x + popup.width()  > screen.x() + screen.width())  x = anchor.x() - popup.width();
    if (y + popup.height() > screen.y() + screen.height()) y = anchor.y() - popup.height();
    if (x < screen.x()) x = screen.x();
    if (y < screen.y()) y = screen.y();
    return Gpoint(x, y);
}
