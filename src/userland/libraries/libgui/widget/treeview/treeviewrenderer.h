#ifndef TREEVIEWRENDERER_H
#define TREEVIEWRENDERER_H
#include "../core/paintcontext.h"

class GTreeView;
class TreeNode;
struct TreeViewStyle;
class GcanvasPainter;
class Gcolor;
class Gfont;

class TreeViewRenderer {
public:
    static void paint(PaintContext& ctx, const GTreeView& tv);

private:
    static void paintRow(PaintContext& ctx,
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
                         Gfont* font);

    //Triángulo pixelado de 7×7 como indicador expand/collapse.
    //Centrado en el cuadrado [cx, cy, size, size].
    static void paintExpander(GcanvasPainter* canvas,
                              int cx, int cy, int size,
                              bool expanded,
                              Gcolor color);
};

#endif
