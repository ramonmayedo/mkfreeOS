#include "WindowComposer.h"
#include "DecorationRenderer.h"
#include "BitmapBlitter.h"
#include "../Services/themes/IDecorationTheme.h"
#include "../Services/interface/IWindowShape.h"

WindowComposer::WindowComposer(IDecorationTheme* decoTheme, ISynchronization* sync) {
    _sync       = sync;
    _decoration = new DecorationRenderer(decoTheme, decoTheme->metrics());
    for (int i = 0; i < MAX_WID; i++) _decoTable[i] = 0;
}

WindowComposer::~WindowComposer() {
    //Libera cualquier surface de deco que quede (shutdown del server).
    for (int i = 0; i < MAX_WID; i++) {
        if (_decoTable[i]) { _decoTable[i]->release(); _decoTable[i] = 0; }
    }
    if (_decoration) delete _decoration;
}

//----- Ciclo de vida de deco surfaces -----------------------------------------

void WindowComposer::createDecoSurface(int wid, int width, int height) {
    if (wid <= 0 || wid >= MAX_WID) return;
    //Ancho fijo (max) para no reasignar en resize. Fallback al width pasado
    //si nadie llamó setMaxDecoWidth — preserva comportamiento legacy.
    int allocW = _maxWidth > width ? _maxWidth : width;
    _decoTable[wid] = new RenderSurface(allocW, height, _sync);  //refcount=1 (ref del window)
}

RenderSurface* WindowComposer::getDecoSurface(int wid) {
    if (wid <= 0 || wid >= MAX_WID) return 0;
    return _decoTable[wid];
}

void WindowComposer::releaseWindowDecoRef(int wid) {
    if (wid <= 0 || wid >= MAX_WID || !_decoTable[wid]) return;
    _decoTable[wid]->release();  //suelta la ref del window; si 0 → delete surface
    _decoTable[wid] = 0;
}

void WindowComposer::resizeDecoSurface(int wid, int width, int height) {
    //No-op cuando la deco se aloca con ancho fijo (setMaxDecoWidth activo):
    //el buffer creado en createDecoSurface ya cubre cualquier width de la
    //ventana (drag interactivo clampeado a maximizedRect en Window.cpp).
    //Window::commitPending sigue llamando markDecoDirty → el proximo
    //buildFrame repinta el titlebar con el nuevo ancho sobre el mismo
    //buffer, sin realloc ni swap del _decoTable. Elimina el race entre
    //dispatch y render por replace del puntero.
    (void) wid; (void) width; (void) height;
}

//----- Composicion de una ventana ----------------------------------------------

void WindowComposer::composeWindow(const RenderWindow& rw, int* dest,
                                   int destStride, const Grect& damageRect) {
    int titleH = _decoration->titleHeight();

    ComposeContext ctx;
    ctx.shape     = rw.shape;
    ctx.left      = rw.drawRect.left();
    ctx.top       = rw.drawRect.top();
    ctx.width     = rw.drawRect.width();
    ctx.height    = rw.drawRect.height();
    //srcStride se fija por-pass (deco vs content) — pueden diferir cuando
    //la deco surface se aloca con ancho fijo (max) distinto al ancho del
    //content (= window width). No inicializar aqui para no sugerir default.
    ctx.mode      = rw.renderMode;
    ctx.opacity   = (ctx.mode == wrAlpha) ? rw.opacity : 255;

    ctx.shape->precompute(ctx.width, ctx.height);

    //--- Deco (title bar) ---
    if (rw.decoration) {
        Grect decoRect(ctx.left, ctx.top, ctx.width, titleH);
        if (decoRect.intersects(damageRect)) {
            Grect draw = decoRect;
            draw &= damageRect;
            int* d   = dest + draw.left() + draw.top() * destStride;
            //Stride del buffer de deco: puede ser > ctx.width si createDecoSurface
            //aloco con ancho fijo (setMaxDecoWidth). Sin esto composeOpaque/Alpha
            //avanzarian `src` fila a fila con stride del content → filas
            //desplazadas → titlebar corrupto o invisible.
            ctx.srcStride = rw.decoration->width();
            int* src = rw.decoration->data()
                       + (draw.y() - decoRect.y()) * ctx.srcStride
                       + (draw.x() - decoRect.x());
            composeWindowBitmap(src, d, destStride, draw, ctx);
        }
    }
    //--- Content (area cliente) ---
    Grect contentRect(ctx.left, ctx.top + titleH, ctx.width, ctx.height - titleH);
    if (contentRect.intersects(damageRect) && rw.contentPixels) {
        Grect draw = contentRect;
        draw &= damageRect;
        int* d   = dest + draw.left() + draw.top() * destStride;
        //Stride del content SHM — diferente al de la deco cuando la deco
        //se aloca ancho-fijo.
        ctx.srcStride = rw.contentStride;
        int* src = (int*)rw.contentPixels
                   + (draw.y() - contentRect.y()) * ctx.srcStride
                   + (draw.x() - contentRect.x());
        composeWindowBitmap(src, d, destStride, draw, ctx);
    }
}

void WindowComposer::composeWindowBitmap(int* src, int* dest, int destStride,
                                         const Grect& drawRect,
                                         const ComposeContext& ctx) {
    if (ctx.mode == wrOpaque)
        composeOpaque(src, dest, destStride, drawRect, ctx);
    else
        composeAlpha (src, dest, destStride, drawRect, ctx);
}

void WindowComposer::composeOpaque(int* src, int* dest, int destStride,
                                   const Grect& drawRect,
                                   const ComposeContext& ctx) {
    int drawL  = drawRect.left();
    int drawR  = drawL + drawRect.width();
    int drawH  = drawRect.height();
    int localY = drawRect.top() - ctx.top;
    const ShapeRow* shapeRows = ctx.shape->rows();
    for (int i = 0; i < drawH; i++, localY++) {
        int lc = shapeRows[localY].left;
        int rc = shapeRows[localY].right;
        int visL = ctx.left + lc;             if (visL < drawL) visL = drawL;
        int visR = ctx.left + ctx.width - rc; if (visR > drawR) visR = drawR;
        int visW = visR - visL;
        if (visW > 0) {
            int off = visL - drawL;
            BitmapBlitter::copyRow(src + off, dest + off, visW);
        }
        src  += ctx.srcStride;
        dest += destStride;
    }
}

void WindowComposer::composeAlpha(int* src, int* dest, int destStride,
                                  const Grect& drawRect,
                                  const ComposeContext& ctx) {
    int drawL  = drawRect.left();
    int drawR  = drawL + drawRect.width();
    int drawH  = drawRect.height();
    int localY = drawRect.top() - ctx.top;
    const ShapeRow* shapeRows = ctx.shape->rows();
    for (int i = 0; i < drawH; i++, localY++) {
        int lc = shapeRows[localY].left;
        int rc = shapeRows[localY].right;
        int visL = ctx.left + lc;             if (visL < drawL) visL = drawL;
        int visR = ctx.left + ctx.width - rc; if (visR > drawR) visR = drawR;
        int visW = visR - visL;
        if (visW > 0) {
            int off = visL - drawL;
            BitmapBlitter::blendRow(src + off, dest + off, visW, ctx.opacity);
        }
        src  += ctx.srcStride;
        dest += destStride;
    }
}
