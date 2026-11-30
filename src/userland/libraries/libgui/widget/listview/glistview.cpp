#include "glistview.h"
#include "listviewrenderer.h"
#include "listlayout.h"
#include "iconlayout.h"
#include "../scrollview/gscrollview.h"
#include "../core/theme.h"
#include "../../../libc/includes/input.h"

GListView::GListView(int x, int y, int w, int h)
    : GControl(x, y, w, h),
      _model(0),
      _layout(0),
      _columnModel(0),
      _viewMode(vmList),
      _selected(-1),
      _hovered(-1),
      _scrollView(0),
      _font(0) {
    rebuildLayout();
}

GListView::~GListView() {
    delete _layout;
}

//----- modelo de columnas ----------------------------------------------------

void GListView::setColumnModel(GColumnModel* cm) {
    _columnModel = cm;
    if (_columnModel) _columnModel->computeLayout();
    invalidate();
}

//----- modelo ----------------------------------------------------------------

void GListView::setModel(IListModel* m) {
    _model    = m;
    _selected = -1;
    _hovered  = -1;
    rebuildLayout();
    notifyContentSizeChanged();
    invalidate();
}

int GListView::itemCount() const {
    return _model ? _model->count() : 0;
}

//----- vista -----------------------------------------------------------------

void GListView::setViewMode(ViewMode mode) {
    if (_viewMode == mode) return;
    _viewMode = mode;
    rebuildLayout();
    //notifyContentSizeChanged();
    invalidate();
}

//----- fuente ----------------------------------------------------------------

void GListView::setFont(Gfont* f) {
    _font = f;
    _layout->build(itemCount(), _bounds.width(), _font);
    invalidate();
}

//----- selección -------------------------------------------------------------

void GListView::setSelectedIndex(int i) {
    if (i < -1 || i >= itemCount()) return;
    if (_selected == i) return;
    _selected = i;
    invalidate();
    if (selectionChanged) selectionChanged(this);
}

//----- scroll ----------------------------------------------------------------

void GListView::setScrollView(GScrollView* sv) {
    _scrollView = sv;
}

void GListView::refresh() {
    _layout->build(itemCount(), _bounds.width(), _font);
    notifyContentSizeChanged();
    invalidate();
}

//----- acceso del renderer ---------------------------------------------------

const FileItem* GListView::itemAt(int i) const {
    if (!_model) return 0;
    return _model->item(i);
}

//----- IWidget ---------------------------------------------------------------

Gsize GListView::preferredSize() const {
    if (!_layout) return _bounds.size();
    Gsize cs = _layout->contentSize(itemCount());
    return Gsize(_bounds.width() > cs.width() ? _bounds.width() : cs.width(),
                 cs.height() > 0 ? cs.height() : _bounds.height());
}

void GListView::onPaint(PaintContext& ctx) {
    ctx.widgetState = computeState();
    ListViewRenderer::paint(ctx, *this);
}

bool GListView::onMouseDown(int x, int y) {
    if (!_layout) return false;
    int idx = _layout->hitTest(x, y, itemCount());
    setSelectedIndex(idx);
    requestFocus();
    return true;
}

bool GListView::onMouseMove(int x, int y) {
    if (!_layout) return false;
    int idx = _layout->hitTest(x, y, itemCount());
    if (idx != _hovered) {
        _hovered = idx;
        invalidate();
    }
    return true;
}

void GListView::onMouseLeave() {
    if (_hovered != -1) {
        _hovered = -1;
        invalidate();
    }
}

bool GListView::onKeyEvent(unsigned int keycode, unsigned int mods,
                           unsigned int cp, bool pressed) {
    if (!pressed) return false;
    (void)mods; (void)cp;
    int count = itemCount();
    switch (keycode) {
        case KEY_UP:   moveSelection(-1); return true;
        case KEY_DOWN: moveSelection(+1); return true;
        case KEY_LEFT:
            if (_viewMode == vmIcons || _viewMode == vmTiles)
                moveSelection(-1);
            return true;
        case KEY_RIGHT:
            if (_viewMode == vmIcons || _viewMode == vmTiles)
                moveSelection(+1);
            return true;
        case KEY_HOME: setSelectedIndex(0);         return true;
        case KEY_END:  setSelectedIndex(count - 1); return true;
    }
    return false;
}

void GListView::onResize() {
    if (_layout) _layout->build(itemCount(), _bounds.width(), _font);
    notifyContentSizeChanged();
}

void GListView::onFocus() { invalidateFocusVisuals(); }
void GListView::onBlur () { invalidateFocusVisuals(); }

void GListView::invalidateFocusVisuals() {
    //Focus outline (4 bordes 1px) — helper generico en GWidget. Cambia en
    //focus/blur: listviewrenderer.cpp:59-60.
    invalidateFocusOutline();
    //Rect del item seleccionado — cambia color activo/inactivo. Delegar al
    //layout (soporta list, icon y tiles con el mismo API).
    if (_selected < 0 || !_layout) return;
    Grect r = _layout->itemRect(_selected);
    if (!r.isEmpty()) invalidate(r);
}

//----- privado ---------------------------------------------------------------

void GListView::rebuildLayout() {
    delete _layout;
    _layout = 0;
    int vpW = _bounds.width() > 0 ? _bounds.width() : 1;
    const ListViewStyle& s = Theme::defaultTheme().listView;

    switch (_viewMode) {
        case vmList:
        case vmDetails:
            _layout = new ListLayout(s.rowHeight, vpW);
            break;
        case vmIcons:
            _layout = new IconLayout(s.cellWidthSmall, s.cellHeightSmall, vpW);
            break;
        case vmTiles:
            _layout = new IconLayout(s.cellWidthTiles, s.cellHeightTiles, vpW);
            break;
    }
    if (_layout) _layout->build(itemCount(), vpW, _font);
}

void GListView::moveSelection(int delta) {
    int count = itemCount();
    if (count == 0) return;
    int next = _selected + delta;
    if (next < 0)      next = 0;
    if (next >= count) next = count - 1;
    setSelectedIndex(next);

    if (_scrollView && _layout) {
        Grect r = _layout->itemRect(next);
        _scrollView->ensureVisible(r);
    }
}

void GListView::notifyContentSizeChanged() {
    if (_scrollView) _scrollView->contentSizeChanged();
}
