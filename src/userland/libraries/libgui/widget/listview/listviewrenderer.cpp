#include "listviewrenderer.h"
#include "glistview.h"
#include "fileitem.h"
#include "gcolumn.h"
#include "icollectionlayout.h"
#include "../../basics/canvasPainter.h"
#include "../../basics/gbitmap.h"
#include "../../basics/gicon.h"
#include "../../basics/font.h"
#include "../core/theme.h"

static int iconSizeForMode(ViewMode m, const ListViewStyle& s) {
    switch (m) {
        case vmList:    return s.iconSizeList;
        case vmIcons:   return s.iconSizeSmallIcons;
        case vmDetails: return s.iconSizeLargeIcons;
        case vmTiles:   return s.iconSizeTiles;
        default:        return s.iconSizeList;
    }
}

void ListViewRenderer::paint(PaintContext& ctx, const GListView& lv) {
    if (!ctx.canvas || !ctx.theme) return;
    const ListViewStyle& s = ctx.theme->listView;

    ctx.canvas->drawRect(ctx.widgetRect, s.background);

    int count = lv.itemCount();
    if (count == 0) return;

    const ICollectionLayout* layout = lv.layout();
    if (!layout) return;

    int first = 0, last = -1;
    layout->visibleRange(ctx.damage, count, &first, &last);

    bool focused  = (ctx.widgetState & wstFocused) != 0;
    bool isIcons  = (lv.viewMode() == vmIcons || lv.viewMode() == vmTiles);
    bool isDetails = (lv.viewMode() == vmDetails && lv.columnModel() != 0);
    int  iconSz   = iconSizeForMode(lv.viewMode(), s);
    Gfont* font   = lv.font();
    const HeaderViewStyle& hs = ctx.theme->headerView;

    for (int i = first; i <= last; i++) {
        const FileItem* item = lv.itemAt(i);
        if (!item) continue;
        Grect r  = layout->itemRect(i);
        bool sel = (i == lv.selectedIndex());
        bool hov = (i == lv.hoveredIndex());

        if (isDetails)
            paintDetailsItem(ctx, s, hs, lv, i, r, sel, hov, focused, font);
        else if (isIcons)
            paintIconItem(ctx, s, item, r, sel, hov, focused, iconSz, font);
        else
            paintListItem(ctx, s, item, r, sel, hov, focused, font);
    }

    if (ctx.widgetState & wstFocused)
        ctx.canvas->borderColor(1, ctx.widgetRect, ctx.theme->focusOutline);
}

void ListViewRenderer::paintListItem(PaintContext& ctx,
                                     const ListViewStyle& s,
                                     const FileItem* item,
                                     const Grect& rect,
                                     bool sel, bool hov, bool foc,
                                     Gfont* font) {
    Gcolor bg;
    if (sel && foc) bg = s.rowSelectedFocused;
    else if (sel)   bg = s.rowSelected;
    else if (hov)   bg = s.rowHover;
    else            bg = s.background;
    ctx.canvas->drawRect(rect, bg);

    int x = rect.x() + s.textPadding;

    if (item->icon && s.iconSizeList > 0) {
        GgraphicsBitmap* bm = item->icon->getBitmap(s.iconSizeList, s.iconSizeList);
        if (bm) {
            int iconY = rect.y() + (rect.height() - s.iconSizeList) / 2;
            ctx.canvas->drawBitmapAlpha(bm,
                                        Grect(x, iconY, s.iconSizeList, s.iconSizeList),
                                        0, 0);
        }
        x += s.iconSizeList + s.textPadding;
    }

    if (font) {
        Gcolor fg = sel ? s.textSelected : s.text;
        Grect textRect(x, rect.y(), rect.right() - x, rect.height());
        if (!textRect.isEmpty())
            ctx.canvas->drawText(textRect, s.textPadding, font,
                                 item->name, fg, talignTopLeft);
    }
}

void ListViewRenderer::paintIconItem(PaintContext& ctx,
                                     const ListViewStyle& s,
                                     const FileItem* item,
                                     const Grect& rect,
                                     bool sel, bool hov, bool foc,
                                     int iconSize,
                                     Gfont* font) {
    Gcolor bg;
    if (sel && foc) bg = s.rowSelectedFocused;
    else if (sel)   bg = s.rowSelected;
    else if (hov)   bg = s.rowHover;
    else            bg = s.background;
    ctx.canvas->drawRect(rect, bg);

    int textH  = font ? font->height + s.textPadding : 0;
    int totalH = iconSize + textH;
    int startY = rect.y() + (rect.height() - totalH) / 2;

    if (item->icon && iconSize > 0) {
        GgraphicsBitmap* bm = item->icon->getBitmap(iconSize, iconSize);
        if (bm) {
            int iconX = rect.x() + (rect.width() - iconSize) / 2;
            ctx.canvas->drawBitmapAlpha(bm,
                                        Grect(iconX, startY, iconSize, iconSize),
                                        0, 0);
        }
    }

    if (font) {
        Gcolor fg = sel ? s.textSelected : s.text;
        Grect textRect(rect.x() + s.textPadding,
                       startY + iconSize + s.textPadding,
                       rect.width() - 2 * s.textPadding,
                       textH);
        if (!textRect.isEmpty())
            ctx.canvas->drawText(textRect, 0, font, item->name, fg, talignCenter);
    }
}

void ListViewRenderer::paintDetailsItem(PaintContext& ctx,
                                        const ListViewStyle& s,
                                        const HeaderViewStyle& hs,
                                        const GListView& lv,
                                        int rowIdx,
                                        const Grect& rowRect,
                                        bool sel, bool hov, bool foc,
                                        Gfont* font) {
    const GColumnModel* cm = lv.columnModel();
    if (!cm) return;

    Gcolor bg;
    if (sel && foc) bg = s.rowSelectedFocused;
    else if (sel)   bg = s.rowSelected;
    else if (hov)   bg = s.rowHover;
    else            bg = s.background;
    ctx.canvas->drawRect(rowRect, bg);

    const FileItem* item = lv.itemAt(rowIdx);
    if (!item) return;

    Gcolor fg = (sel) ? s.textSelected : s.text;
    int visN  = cm->visibleCount();

    for (int c = 0; c < visN; c++) {
        GColumn* col = cm->visibleColumn(c);
        if (!col) continue;

        Grect cellRect(rowRect.x() + col->xOffset, rowRect.y(),
                       col->width, rowRect.height());

        if (c == 0) {
            //Primera columna: icono + nombre
            int x = cellRect.x() + s.textPadding;
            if (item->icon && s.iconSizeLargeIcons > 0) {
                GgraphicsBitmap* bm = item->icon->getBitmap(s.iconSizeLargeIcons,
                                                            s.iconSizeLargeIcons);
                if (bm) {
                    int iconY = cellRect.y() + (cellRect.height() - s.iconSizeLargeIcons) / 2;
                    ctx.canvas->drawBitmapAlpha(bm,
                        Grect(x, iconY, s.iconSizeLargeIcons, s.iconSizeLargeIcons),
                        0, 0);
                }
                x += s.iconSizeLargeIcons + s.textPadding;
            }
            if (font) {
                Grect textRect(x, cellRect.y(), cellRect.right() - x, cellRect.height());
                if (!textRect.isEmpty())
                    ctx.canvas->drawText(textRect, s.textPadding, font,
                                         item->name, fg, talignTopLeft);
            }
        } else {
            //Columnas siguientes: valor del modelo
            if (font && lv.model()) {
                string val = lv.model()->data(rowIdx, col->id.c_str());
                Grect textRect(cellRect.x() + s.textPadding, cellRect.y(),
                               cellRect.width() - 2 * s.textPadding, cellRect.height());
                if (!textRect.isEmpty())
                    ctx.canvas->drawText(textRect, 0, font, val, fg, col->alignment);
            }
        }

        //Separador vertical entre columnas
        ctx.canvas->drawRect(Grect(cellRect.right(), rowRect.y(), 1, rowRect.height()),
                             hs.separator);
    }
}
