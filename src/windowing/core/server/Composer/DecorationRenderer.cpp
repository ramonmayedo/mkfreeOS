#include "DecorationRenderer.h"
#include "../Services/themes/IDecorationTheme.h"
#include "../Services/themes/IDecorationMetrics.h"
#include "RoundWindowShape.h"
#include "RectWindowShape.h"
#include <basics/canvasPainter.h>
#include <basics/gbitmap.h>
#include <basics/font.h>

DecorationRenderer::DecorationRenderer(IDecorationTheme* theme, IDecorationMetrics* metrics)
    : _theme(theme), _metrics(metrics),
      _roundShape(new RoundWindowShape(metrics->title().borderRadius)),
      _rectShape (new RectWindowShape()) {}

DecorationRenderer::~DecorationRenderer() {
    delete _roundShape;
    delete _rectShape;
}

GgraphicsBitmap* DecorationRenderer::getIcon(const char* path) {
    return _theme->getIcon(path);
}

IWindowShape* DecorationRenderer::windowShape() { return _roundShape; }
IWindowShape* DecorationRenderer::rectShape()   { return _rectShape;  }

int DecorationRenderer::titleHeight() const { return _metrics->title().height; }

Gpadding DecorationRenderer::contentInsets() const { return _metrics->contentInsets(); }

//--- layout (geometría derivada de las métricas) -----------------------------

int DecorationRenderer::clusterOuterWidth() const {
    DecorationButtonMetrics btn = _metrics->buttons();
    int inner = BUTTON_COUNT * btn.hitSize.width()
              + (BUTTON_COUNT - 1) * btn.spacing;
    return inner + btn.clusterPadding.left + btn.clusterPadding.right;
}

Grect DecorationRenderer::hitRectAt(int w, int indexFromRight) const {
    DecorationButtonMetrics btn = _metrics->buttons();
    int x = w - btn.clusterPadding.right
              - (indexFromRight + 1) * btn.hitSize.width()
              - indexFromRight * btn.spacing;
    return Grect(x, btn.clusterPadding.top,
                 btn.hitSize.width(), btn.hitSize.height());
}

Grect DecorationRenderer::closeRect(int w) const { return hitRectAt(w, 0); }
Grect DecorationRenderer::maxRect  (int w) const { return hitRectAt(w, 1); }
Grect DecorationRenderer::minRect  (int w) const { return hitRectAt(w, 2); }

Grect DecorationRenderer::titleRect(int w) const {
    return Grect(0, 0, w - clusterOuterWidth(), _metrics->title().height);
}

//--- paint -------------------------------------------------------------------

void DecorationRenderer::paint(GcanvasPainter* dst, IServerWindowDecoration* info) {
    if (!dst || !info || !info->hasTitleBar()) return;
    int w = info->frameWidth();
    DecorationButtonMetrics btn = _metrics->buttons();
    DecorationTitleMetrics  ttl = _metrics->title();
    DecorationTextMetrics   txt = _metrics->text();
    DecorationIconMetrics   ico = _metrics->icon();

    Grect decoFrame(0, 0, w, ttl.height);
    dst->cutRect = decoFrame;
    dst->drawRectGradient(decoFrame, _theme->titleGradientStart(),
                                     _theme->titleGradientEnd());
    //Icono (opcional).
    GgraphicsBitmap* icoMap = _theme->getIcon(info->icon());
    if (icoMap) {
        Grect icoRect(0, 0, icoMap->width(), icoMap->height());
        icoRect.setx(ico.x);
        icoRect.alignCenterVertical(decoFrame);
        dst->drawBitmapAlpha(icoMap, icoRect, 0, 0);
    }
    //Titulo.
    Gfont* font = _theme->titleFont();
    Grect text(txt.left, 0, w - txt.rightMargin, font->height);
    text.alignCenterVertical(decoFrame);
    dst->drawText(text, 5, font, info->title(), _theme->titleTextColor(), talignNone);
    //Fondo del cluster de botones (chrome). Deriva el ancho de las métricas
    //en vez de leer un `clusterWidth` pre-calculado del tema.
    int outer = clusterOuterWidth();
    Grect toolBg(w - outer, 0, outer, ttl.height);
    dst->drawRect(toolBg, _theme->buttonBackground());
    //Botones: el bitmap `drawSize` se centra dentro del `hitSize` — el hit
    //rect define interacción, el draw rect define aspecto, y el renderer
    //hace el offset por sí solo (el tema NO expone drawX/drawY).
    int dw = btn.drawSize.width();
    int dh = btn.drawSize.height();
    Grect close = closeRect(w);
    Grect maxx  = maxRect(w);
    Grect minn  = minRect(w);
    Grect closeDraw(close.left() + (close.width() - dw) / 2,
                    close.top()  + (close.height() - dh) / 2, dw, dh);
    Grect maxDraw (maxx.left()  + (maxx.width()  - dw) / 2,
                   maxx.top()   + (maxx.height() - dh) / 2, dw, dh);
    Grect minDraw (minn.left()  + (minn.width()  - dw) / 2,
                   minn.top()   + (minn.height() - dh) / 2, dw, dh);
    dst->drawBitmap(_theme->closeButton(), closeDraw, 0, 0);
    if (info->isMaximized())
        dst->drawBitmap(_theme->restoreButton(),  maxDraw, 0, 0);
    else
        dst->drawBitmap(_theme->maximizeButton(), maxDraw, 0, 0);
    dst->drawBitmap(_theme->minimizeButton(),     minDraw, 0, 0);
    //Sin `maskTopCorners`: las esquinas las decide el compositor consultando
    //`Window::activeShape()`, unificando top+bottom en un solo mecanismo.
}

//--- hit test ----------------------------------------------------------------

DecoHitAction DecorationRenderer::hitTest(IServerWindowDecoration* info, Gpoint p) {
    if (!info || !info->hasTitleBar()) return DH_NONE;
    if (p.y() < 0 || p.y() >= _metrics->title().height) return DH_NONE;
    int w = info->frameWidth();
    if (closeRect(w).contains(p)) return DH_CLOSE;
    if (maxRect(w).contains(p))   return DH_MAXIMIZE;
    if (minRect(w).contains(p))   return DH_MINIMIZE;
    if (titleRect(w).contains(p)) return DH_TITLE_DRAG;
    return DH_NONE;
}
