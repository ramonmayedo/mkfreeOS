#include "treeviewrenderer.h"
#include "gtreeview.h"
#include "../../basics/canvasPainter.h"
#include "../../basics/gbitmap.h"
#include "../../basics/font.h"
#include "../core/theme.h"

void TreeViewRenderer::paint(PaintContext& ctx, const GTreeView& tv) {
    if (!ctx.canvas || !ctx.theme) return;
    const TreeViewStyle& s = ctx.theme->treeView;

    ctx.canvas->drawRect(ctx.widgetRect, s.background);

    int rowH      = tv.rowHeight();
    int count     = tv.visibleRowCount();
    int firstRow  = ctx.damage.y() / rowH;
    int lastRow   = (ctx.damage.bottom() + rowH - 1) / rowH;
    if (firstRow < 0)      firstRow = 0;
    if (lastRow  >= count) lastRow  = count - 1;

    bool focused = (ctx.widgetState & wstFocused) != 0;

    Gfont* font = tv.font();

    for (int i = firstRow; i <= lastRow; i++) {
        const GTreeView::VisibleRow* row = tv.visibleRow(i);
        if (!row) break;
        paintRow(ctx, s,
                 row->node, row->depth,
                 i * rowH, rowH,
                 tv.indentWidth(), tv.expanderSize(),
                 row->node == tv.selectedNode(),
                 row->node == tv.hoveredNode(),
                 focused,
                 font);
    }

    if (ctx.widgetState & wstFocused)
        ctx.canvas->borderColor(1, ctx.widgetRect, ctx.theme->focusOutline);
}

void TreeViewRenderer::paintRow(PaintContext& ctx,
                                const TreeViewStyle& s,
                                TreeNode* node,
                                int depth,
                                int y,
                                int rowH,
                                int indentW,
                                int expanderSz,
                                bool isSelected,
                                bool isHovered,
                                bool isFocused,
                                Gfont* font) {
    Grect rowRect(0, y, ctx.widgetRect.width(), rowH);

    //Fondo
    Gcolor bg;
    if (isSelected && isFocused) bg = s.rowSelectedFocused;
    else if (isSelected)         bg = s.rowSelected;
    else if (isHovered)          bg = s.rowHover;
    else                         bg = s.background;
    ctx.canvas->drawRect(rowRect, bg);

    int xBase = depth * indentW;

    //Expander — solo si el nodo puede tener hijos
    bool hasKids = !node->childrenLoaded || node->children.count() > 0;
    if (hasKids) {
        paintExpander(ctx.canvas,
                      xBase, y + (rowH - expanderSz) / 2, expanderSz,
                      node->expanded, s.expander);
    }
    xBase += expanderSz + s.textPadding;

    //Icono (si existe)
    if (node->icon && s.iconSize > 0) {
        int iconY = y + (rowH - s.iconSize) / 2;
        ctx.canvas->drawBitmapAlpha(node->icon,
                                    Grect(xBase, iconY, s.iconSize, s.iconSize),
                                    0, 0);
        xBase += s.iconSize + s.textPadding;
    }

    //Texto — solo si hay fuente asignada
    if (font) {
        Gcolor fg = isSelected ? s.textSelected : s.text;
        Grect textRect(xBase, y, ctx.widgetRect.width() - xBase, rowH);
        if (!textRect.isEmpty())
            ctx.canvas->drawText(textRect, s.textPadding, font,
                                 node->text, fg, talignTopLeft);
    }
}

void TreeViewRenderer::paintExpander(GcanvasPainter* canvas,
                                     int cx, int cy, int size,
                                     bool expanded,
                                     Gcolor color) {
    if (expanded) {
        //Triángulo apuntando abajo (▼): 7 ancho × 4 alto
        int ox = cx + (size - 7) / 2;
        int oy = cy + (size - 4) / 2;
        for (int r = 0; r < 4; r++) {
            int w = 7 - r * 2;
            if (w > 0)
                canvas->drawRect(Grect(ox + r, oy + r, w, 1), color);
        }
    } else {
        //Triángulo apuntando derecha (▶): 4 ancho × 7 alto
        int ox = cx + (size - 4) / 2;
        int oy = cy + (size - 7) / 2;
        for (int r = 0; r < 7; r++) {
            int w = (r <= 3) ? (r + 1) : (7 - r);
            if (w > 0)
                canvas->drawRect(Grect(ox, oy + r, w, 1), color);
        }
    }
}
