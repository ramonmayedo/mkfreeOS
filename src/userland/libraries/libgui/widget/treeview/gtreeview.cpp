#include "gtreeview.h"
#include "treeviewrenderer.h"
#include "../scrollview/gscrollview.h"
#include "../core/theme.h"
#include "../../../libc/includes/input.h"

GTreeView::GTreeView(int x, int y, int w, int h)
    : GControl(x, y, w, h),
      _root(new TreeNode("", 0)),
      _selected(0),
      _hovered(0),
      _scrollView(0),
      _font(0),
      _rowHeight(22),
      _indentWidth(18),
      _expanderSize(14) {
    _root->childrenLoaded = true;
}

GTreeView::~GTreeView() {
    clearVisibleRows();
    delete _root;
}

//----- modelo ----------------------------------------------------------------

TreeNode* GTreeView::addRootItem(const char* text) {
    TreeNode* node = _root->addChild(text);
    buildVisibleRows();
    notifyContentSizeChanged();
    invalidate();
    return node;
}

void GTreeView::clear() {
    _selected = 0;
    _hovered  = 0;
    clearVisibleRows();
    for (int i = 0; i < _root->children.count(); i++)
        delete _root->children.getItem(i);
    _root->children.clear();
    notifyContentSizeChanged();
    invalidate();
}

//----- selección -------------------------------------------------------------

void GTreeView::setSelected(TreeNode* node) {
    if (_selected == node) return;
    _selected = node;
    invalidate();
    if (selectionChanged) selectionChanged(this);
}

//----- configuración ---------------------------------------------------------

void GTreeView::setScrollView(GScrollView* sv) {
    _scrollView = sv;
}

void GTreeView::setRowHeight(int h) {
    if (h <= 0) return;
    _rowHeight = h;
    notifyContentSizeChanged();
    invalidate();
}

void GTreeView::setFont(Gfont* f) {
    _font = f;
    invalidate();
}

void GTreeView::setIndentWidth(int w) {
    if (w <= 0) return;
    _indentWidth = w;
    invalidate();
}

//----- acceso del renderer ---------------------------------------------------

const GTreeView::VisibleRow* GTreeView::visibleRow(int i) const {
    if (i < 0 || i >= _visibleRows.count()) return 0;
    return _visibleRows.getItem(i);
}

//----- refresh público -------------------------------------------------------

void GTreeView::refresh() {
    buildVisibleRows();
    notifyContentSizeChanged();
    invalidate();
}

//----- IWidget ---------------------------------------------------------------

Gsize GTreeView::preferredSize() const {
    int h = _visibleRows.count() * _rowHeight;
    if (h < _rowHeight) h = _rowHeight;
    return Gsize(_bounds.width(), h);
}

void GTreeView::onPaint(PaintContext& ctx) {
    ctx.widgetState = computeState();
    TreeViewRenderer::paint(ctx, *this);
}

bool GTreeView::onMouseDown(int x, int y) {
    int idx = rowIndexAt(y);
    if (idx < 0 || idx >= _visibleRows.count()) return false;
    VisibleRow* row = _visibleRows.getItem(idx);
    int xExpander   = row->depth * _indentWidth;
    bool hasKids    = !row->node->childrenLoaded || row->node->children.count() > 0;
    if (hasKids && x >= xExpander && x < xExpander + _expanderSize)
        toggleExpand(row->node);
    else
        setSelected(row->node);
    requestFocus();
    return true;
}

bool GTreeView::onMouseMove(int x, int y) {
    (void)x;
    int idx = rowIndexAt(y);
    TreeNode* nowHovered = (idx >= 0 && idx < _visibleRows.count())
                         ? _visibleRows.getItem(idx)->node
                         : 0;
    if (nowHovered != _hovered) {
        _hovered = nowHovered;
        invalidate();
    }
    return true;
}

void GTreeView::onMouseLeave() {
    if (_hovered) {
        _hovered = 0;
        invalidate();
    }
}

bool GTreeView::onKeyEvent(unsigned int keycode, unsigned int mods,
                           unsigned int cp, bool pressed) {
    if (!pressed) return false;
    (void)mods; (void)cp;

    switch (keycode) {
        case KEY_UP:
            moveSelection(-1);
            return true;
        case KEY_DOWN:
            moveSelection(+1);
            return true;
        case KEY_RIGHT:
            if (_selected) {
                bool hasKids = !_selected->childrenLoaded || _selected->children.count() > 0;
                if (hasKids && !_selected->expanded)
                    toggleExpand(_selected);
                else if (_selected->expanded && _selected->children.count() > 0)
                    setSelected(_selected->children.getFirst());
            }
            return true;
        case KEY_LEFT:
            if (_selected && _selected->expanded)
                toggleExpand(_selected);
            else if (_selected && _selected->parent && _selected->parent != _root)
                setSelected(_selected->parent);
            return true;
        case KEY_ENTER:
        case KEY_SPACE:
            if (_selected) toggleExpand(_selected);
            return true;
    }
    return false;
}

void GTreeView::onFocus() { invalidateFocusVisuals(); }
void GTreeView::onBlur () { invalidateFocusVisuals(); }

void GTreeView::invalidateFocusVisuals() {
    //Focus outline (4 bordes 1px) — helper generico en GWidget. Cambia
    //visualmente en focus/blur: treeviewrenderer.cpp:38-39.
    invalidateFocusOutline();
    //Fila del item seleccionado — cambia color rowSelectedFocused vs
    //rowSelected (treeviewrenderer.cpp:57-62). Buscar indice del _selected
    //en _visibleRows para calcular su y.
    if (!_selected) return;
    for (int i = 0; i < _visibleRows.count(); i++) {
        if (_visibleRows.getItem(i)->node == _selected) {
            invalidate(Grect(0, i * _rowHeight, _bounds.width(), _rowHeight));
            break;
        }
    }
}

//----- privado ---------------------------------------------------------------

void GTreeView::buildVisibleRows() {
    clearVisibleRows();
    for (int i = 0; i < _root->children.count(); i++)
        buildVisibleRowsRec(_root->children.getItem(i), 0);
}

void GTreeView::buildVisibleRowsRec(TreeNode* node, int depth) {
    VisibleRow* row = new VisibleRow();
    row->node  = node;
    row->depth = depth;
    _visibleRows.add(row);
    if (node->expanded) {
        for (int i = 0; i < node->children.count(); i++)
            buildVisibleRowsRec(node->children.getItem(i), depth + 1);
    }
}

void GTreeView::clearVisibleRows() {
    for (int i = 0; i < _visibleRows.count(); i++)
        delete _visibleRows.getItem(i);
    _visibleRows.clear();
}

void GTreeView::toggleExpand(TreeNode* node) {
    if (!node->expanded && !node->childrenLoaded && onPopulateNode) {
        onPopulateNode(this, node);
        node->childrenLoaded = true;
    }
    node->expanded = !node->expanded;
    buildVisibleRows();
    notifyContentSizeChanged();
    invalidate();
}

int GTreeView::rowIndexAt(int y) const {
    if (_rowHeight <= 0) return -1;
    int idx = y / _rowHeight;
    if (idx < 0 || idx >= _visibleRows.count()) return -1;
    return idx;
}

void GTreeView::moveSelection(int delta) {
    if (_visibleRows.isEmty()) return;
    int cur = 0;
    if (_selected) {
        for (int i = 0; i < _visibleRows.count(); i++) {
            if (_visibleRows.getItem(i)->node == _selected) { cur = i; break; }
        }
    }
    int next = cur + delta;
    if (next < 0)                    next = 0;
    if (next >= _visibleRows.count()) next = _visibleRows.count() - 1;
    setSelected(_visibleRows.getItem(next)->node);

    //Asegurarse de que la fila sea visible en el ScrollView
    if (_scrollView) {
        int y = next * _rowHeight;
        _scrollView->ensureVisible(Grect(0, y, _bounds.width(), _rowHeight));
    }
}

void GTreeView::notifyContentSizeChanged() {
    if (_scrollView) _scrollView->contentSizeChanged();
}
