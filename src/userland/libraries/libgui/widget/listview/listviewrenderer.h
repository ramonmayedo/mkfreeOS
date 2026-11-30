#ifndef LISTVIEWRENDERER_H
#define LISTVIEWRENDERER_H
#include "../core/paintcontext.h"

class GListView;
struct FileItem;
struct ListViewStyle;
struct HeaderViewStyle;
class GColumnModel;
class Gfont;

class ListViewRenderer {
public:
    static void paint(PaintContext& ctx, const GListView& lv);

private:
    static void paintListItem(PaintContext& ctx,
                              const ListViewStyle& s,
                              const FileItem* item,
                              const Grect& rect,
                              bool sel, bool hov, bool foc,
                              Gfont* font);

    static void paintIconItem(PaintContext& ctx,
                              const ListViewStyle& s,
                              const FileItem* item,
                              const Grect& rect,
                              bool sel, bool hov, bool foc,
                              int iconSize,
                              Gfont* font);

    static void paintDetailsItem(PaintContext& ctx,
                                 const ListViewStyle& s,
                                 const HeaderViewStyle& hs,
                                 const GListView& lv,
                                 int rowIdx,
                                 const Grect& rowRect,
                                 bool sel, bool hov, bool foc,
                                 Gfont* font);
};

#endif
