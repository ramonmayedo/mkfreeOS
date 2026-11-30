#ifndef GTREEVIEW_H
#define GTREEVIEW_H
#include "../core/gcontrol.h"
#include "../../basics/font.h"
#include "treenode.h"

class GScrollView;  //forward — incluido en .cpp para evitar dependencia circular

//Widget de árbol jerárquico. Es un único control que pinta una lista lineal
//de nodos visibles — no crea widgets hijo por nodo.
//
//Uso típico:
//    GScrollView* sv = new GScrollView(x, y, w, h);
//    GTreeView*   tv = new GTreeView(0, 0, w, h);
//    tv->setScrollView(sv);
//    sv->setContent(tv);
//    TreeNode* docs = tv->addRootItem("Documents");
//    docs->addChild("file1.txt");
class GTreeView : public GControl {
public:
    //VisibleRow es público para que TreeViewRenderer acceda sin casting.
    struct VisibleRow {
        TreeNode* node;
        int       depth;
    };

    GTreeView(int x, int y, int w, int h);
    ~GTreeView();

    //--- Modelo ---
    TreeNode* addRootItem(const char* text);
    void      clear();

    //--- Selección ---
    TreeNode*       selectedNode() const { return _selected; }
    TreeNode*       hoveredNode()  const { return _hovered; }
    void            setSelected(TreeNode* node);
    WidgetCallback* selectionChanged = 0;

    //--- Lazy loading ---
    //La app asigna este callback para rellenar node->children la primera vez
    //que el usuario expande un nodo con childrenLoaded == false.
    typedef void (PopulateCallback)(GTreeView* tv, TreeNode* node);
    PopulateCallback* onPopulateNode = 0;

    //--- Integración con GScrollView ---
    //Llama a sv->contentSizeChanged() tras expand/collapse y clear.
    void setScrollView(GScrollView* sv);

    //--- Configuración visual ---
    void setFont       (Gfont* f);
    Gfont* font()      const { return _font; }
    void setRowHeight  (int h);
    void setIndentWidth(int w);

    //--- Acceso de solo lectura para el renderer ---
    int visibleRowCount()    const { return _visibleRows.count(); }
    const VisibleRow* visibleRow(int i) const;
    int rowHeight()          const { return _rowHeight;    }
    int indentWidth()        const { return _indentWidth;  }
    int expanderSize()       const { return _expanderSize; }

    //Reconstruye _visibleRows y refresca. Llamar tras modificar el modelo
    //externamente (p.ej. después de rellenar hijos en lazy load).
    void refresh();

    //--- IWidget ---
    Gsize preferredSize() const override;
    void  onPaint    (PaintContext& ctx)                              override;
    bool  onMouseDown(int x, int y)                                  override;
    bool  onMouseMove(int x, int y)                                  override;
    void  onMouseLeave()                                             override;
    bool  onKeyEvent (unsigned int keycode, unsigned int mods,
                      unsigned int cp, bool pressed)                 override;
    void  onFocus()                                                  override;
    void  onBlur ()                                                  override;

private:
    TreeNode*          _root;
    Clist<VisibleRow*> _visibleRows;
    TreeNode*          _selected;
    TreeNode*          _hovered;
    GScrollView*       _scrollView;   //no owned
    Gfont*             _font;         //no owned
    int                _rowHeight;
    int                _indentWidth;
    int                _expanderSize;

    void buildVisibleRows();
    void buildVisibleRowsRec(TreeNode* node, int depth);
    void clearVisibleRows();
    void toggleExpand(TreeNode* node);
    int  rowIndexAt(int y) const;
    void moveSelection(int delta);
    void notifyContentSizeChanged();
    //onFocus/onBlur delegan aca — invalida solo los 4 bordes 1px + rect del
    //item seleccionado (los unicos pixels que cambian en focus/blur segun
    //TreeViewRenderer). Evita invalidar el widget entero ~15x wasteful.
    void invalidateFocusVisuals();
};

#endif
