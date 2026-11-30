#ifndef GLISTVIEW_H
#define GLISTVIEW_H
#include "../core/gcontrol.h"
#include "../../basics/font.h"
#include "ilistmodel.h"
#include "icollectionlayout.h"
#include "gcolumn.h"

class GScrollView;

enum ViewMode { vmList, vmIcons, vmDetails, vmTiles };

// Widget de lista plana con modos de vista intercambiables.
// No crea widgets hijo por ítem — pinta directamente sobre el canvas.
// Genérico: no conoce el tipo concreto del modelo, solo IListModel.
//
// Uso típico:
//    GScrollView* sv      = new GScrollView(x, y, w, h);
//    GListView*   lv      = new GListView(0, 0, w, h);
//    FileSystemModel* mdl = new FileSystemModel();
//    mdl->setPath("a/");
//    lv->setFont(font);
//    lv->setModel(mdl);
//    lv->setScrollView(sv);
//    sv->setContent(lv);
class GListView : public GControl {
public:
    GListView(int x, int y, int w, int h);
    ~GListView();

    //--- Modelo ---
    void        setModel(IListModel* m);  // not owned; rebuild layout + invalidate
    IListModel* model() const { return _model; }
    int         itemCount() const;

    //--- Vista ---
    void     setViewMode(ViewMode mode);
    ViewMode viewMode() const { return _viewMode; }

    //--- Fuente ---
    void   setFont(Gfont* f);
    Gfont* font()  const { return _font; }

    //--- Selección ---
    int             selectedIndex() const { return _selected; }
    void            setSelectedIndex(int i);
    WidgetCallback* selectionChanged = 0;

    //--- Modelo de columnas (vmDetails) ---
    void           setColumnModel(GColumnModel* cm);  // not owned
    GColumnModel*  columnModel() const { return _columnModel; }

    //--- Integración con GScrollView ---
    void setScrollView(GScrollView* sv);
    void refresh();

    //--- Acceso de solo lectura para el renderer ---
    const FileItem*          itemAt(int i) const;
    int                      hoveredIndex() const { return _hovered; }
    const ICollectionLayout* layout()       const { return _layout; }

    //--- IWidget ---
    Gsize preferredSize() const override;
    void  onPaint    (PaintContext& ctx)   override;
    bool  onMouseDown(int x, int y)        override;
    bool  onMouseMove(int x, int y)        override;
    void  onMouseLeave()                   override;
    bool  onKeyEvent (unsigned int kc, unsigned int mods,
                      unsigned int cp, bool pressed) override;
    void  onResize   ()                    override;
    void  onFocus    ()                    override;
    void  onBlur     ()                    override;

private:
    IListModel*        _model;        // not owned
    ICollectionLayout* _layout;       // owned
    GColumnModel*      _columnModel;  // not owned; solo vmDetails
    ViewMode           _viewMode;
    int                _selected;
    int                _hovered;
    GScrollView*       _scrollView; // not owned
    Gfont*             _font;       // not owned

    void rebuildLayout();
    void moveSelection(int delta);
    void notifyContentSizeChanged();
    //onFocus/onBlur delegan aca — invalida solo bordes 1px + rect del item
    //seleccionado (los pixels que efectivamente cambian por ListViewRenderer:
    //borde focus outline + color rowSelectedFocused vs rowSelected). Evita
    //invalidar el widget entero.
    void invalidateFocusVisuals();
};

#endif
