# Decoration theme system

**Files:** `src/windowing/core/server/Services/themes/`, `src/windowing/core/server/Composer/DecorationRenderer.h/.cpp`

---

## Overview

The decoration system is split into three layers:

```
IDecorationTheme      — visual assets (colors, bitmaps, fonts, icon cache)
IDecorationMetrics    — geometry (button sizes, title height, padding, insets)
DecorationRenderer    — paint engine + hit-test; never owns visual resources
```

`DecorationRenderer` uses both interfaces without knowing the concrete implementation. Swapping the visual style means creating a new `IDecorationTheme` and replacing the pointer — no rendering code changes.

---

## IDecorationTheme

**File:** `src/windowing/core/server/Services/themes/IDecorationTheme.h`

```cpp
class IDecorationTheme {
public:
    virtual IDecorationMetrics* metrics() = 0;

    // Title bar gradient (ARGB)
    virtual int titleGradientStart() const = 0;
    virtual int titleGradientEnd()   const = 0;
    virtual int titleTextColor()     const = 0;
    virtual int buttonBackground()   const = 0;

    // Button bitmaps (20×20 draw size, owned by theme)
    virtual GgraphicsBitmap* closeButton()    = 0;
    virtual GgraphicsBitmap* maximizeButton() = 0;
    virtual GgraphicsBitmap* minimizeButton() = 0;
    virtual GgraphicsBitmap* restoreButton()  = 0;  // shown when maximized

    virtual Gfont* titleFont() = 0;

    // Icon cache — load PNG once, return same bitmap on repeat paths
    virtual GgraphicsBitmap* getIcon(const char* path) = 0;
};
```

---

## IDecorationMetrics

**File:** `src/windowing/core/server/Services/themes/IDecorationMetrics.h`

```cpp
struct DecorationButtonMetrics {
    Gsize    hitSize;          // 22×22 click area
    Gsize    drawSize;         // 20×20 visual bitmap (centered in hit rect)
    Gpadding clusterPadding;   // L=6, T=1, R=8, B=1 → cluster total = 80px
    int      spacing;          // 0 = buttons adjacent
};

struct DecorationTitleMetrics {
    int height;        // 24 px
    int borderRadius;  // 6 px for rounded corners
};

struct DecorationTextMetrics {
    int left;         // 24 px from left edge
    int rightMargin;  // 60 px from right edge (clear of button cluster)
};

struct DecorationIconMetrics {
    int x;    // 5 px from left edge
};

class IDecorationMetrics {
public:
    virtual DecorationButtonMetrics buttons()      const = 0;
    virtual DecorationTitleMetrics  title()        const = 0;
    virtual DecorationTextMetrics   text()         const = 0;
    virtual DecorationIconMetrics   icon()         const = 0;
    virtual Gpadding                contentInsets() const = 0;  // {0,24,0,0}
};
```

`contentInsets()` returns `{left=0, top=24, right=0, bottom=0}` — the title bar height is the only inset. The compositor uses this to place client content below the title bar.

---

## ClassicDecorationTheme

**File:** `src/windowing/core/server/Services/themes/ClassicDecorationTheme.h/.cpp`

Implements both `IDecorationTheme` and `IDecorationMetrics` via multiple inheritance. Colors follow the Windows Classic gray palette.

```cpp
class ClassicDecorationTheme : public IDecorationTheme, public IDecorationMetrics {
public:
    ClassicDecorationTheme();

    // IDecorationMetrics
    DecorationButtonMetrics buttons()       const override { return { {22,22}, {20,20}, {6,1,8,1}, 0 }; }
    DecorationTitleMetrics  title()         const override { return { 24, 6 }; }
    DecorationTextMetrics   text()          const override { return { 24, 60 }; }
    DecorationIconMetrics   icon()          const override { return { 5 }; }
    Gpadding                contentInsets() const override { return Gpadding(0, 24, 0, 0); }

    // IDecorationTheme — colors
    int titleGradientStart() const override { return 0x00545454; }
    int titleGradientEnd()   const override { return 0x00FFFFFF; }
    int titleTextColor()     const override { return 0x00000000; }
    int buttonBackground()   const override { return 0x00c7c7c7; }

    // IDecorationTheme — assets
    IDecorationMetrics*  metrics()         override { return this; }
    GgraphicsBitmap*     closeButton()     override { return _btnClose; }
    GgraphicsBitmap*     maximizeButton()  override { return _btnMax; }
    GgraphicsBitmap*     minimizeButton()  override { return _btnMin; }
    GgraphicsBitmap*     restoreButton()   override { return _btnRestore; }
    Gfont*               titleFont()       override { return _titleFont; }
    GgraphicsBitmap*     getIcon(const char* path) override;

private:
    Gfont*            _titleFont;
    Gfont*            _iconFont;    // Marlett.fnt — provides button glyphs
    GgraphicsBitmap*  _btnClose;
    GgraphicsBitmap*  _btnMax;
    GgraphicsBitmap*  _btnMin;
    GgraphicsBitmap*  _btnRestore;

    struct IconEntry { const char* path; GgraphicsBitmap* bitmap; };
    Clist<IconEntry*> _iconCache;

    GgraphicsBitmap* createButtonBitmap(char glyph, int fgColor);
};
```

### Button creation

Buttons are 20×20 bitmaps with a Marlett glyph centered on a gray background:

```cpp
ClassicDecorationTheme::ClassicDecorationTheme() {
    _titleFont = new Gfont();
    _iconFont  = new Gfont("a/system/fonts/Marlett.fnt");

    _btnClose   = createButtonBitmap('r', 0x00DF0D02);  // red  × glyph
    _btnMax     = createButtonBitmap('1', 0x00000080);  // blue □ glyph
    _btnMin     = createButtonBitmap('0', 0x0001742F);  // green − glyph
    _btnRestore = createButtonBitmap('2', 0x00000080);  // blue ❐ glyph
}

GgraphicsBitmap* ClassicDecorationTheme::createButtonBitmap(char glyph, int fg) {
    int dw = buttons().drawSize.width();   // 20
    int dh = buttons().drawSize.height();  // 20
    int ox = (dw - _iconFont->width)  / 2;
    int oy = (dh - _iconFont->height) / 2;
    GgraphicsBitmap* bmp = new GgraphicsBitmap(dw, dh);
    GcanvasPainter p(bmp);
    p.drawRect (Grect(0, 0, dw, dh), Gcolor(buttonBackground()));
    p.drawGlyp(Grect(ox, oy, 0, 0), 0, _iconFont, glyph, Gcolor(fg));
    return bmp;
}
```

### Icon cache

`getIcon` loads each PNG path once and returns the cached bitmap on subsequent calls:

```cpp
GgraphicsBitmap* ClassicDecorationTheme::getIcon(const char* path) {
    if (!path || !*path) return 0;
    for (int i = 0; i < _iconCache.count(); i++) {
        IconEntry* e = _iconCache.getItem(i);
        if (strcmp(e->path, path) == 0) return e->bitmap;
    }
    GgraphicsBitmap* bmp = Gpng().loadPNG((char*) path);
    if (!bmp) return 0;
    char* copy = new char[strlen(path) + 1];
    strcpy(copy, path);
    _iconCache.add(new IconEntry{ copy, bmp });
    return bmp;
}
```

---

## DecorationRenderer — paint and hit-test

**File:** `src/windowing/core/server/Composer/DecorationRenderer.h/.cpp`

The renderer is stateless with respect to any single window. It reads window state via `IServerWindowDecoration` and writes to a `GcanvasPainter` owned by the window's `RenderSurface`.

### Paint

```cpp
void DecorationRenderer::paint(GcanvasPainter* dst, IServerWindowDecoration* info) {
    if (!info->hasTitleBar()) return;

    int w = info->frameWidth();
    DecorationTitleMetrics  ttl = _metrics->title();
    DecorationButtonMetrics btn = _metrics->buttons();
    DecorationTextMetrics   txt = _metrics->text();
    DecorationIconMetrics   ico = _metrics->icon();

    Grect decoFrame(0, 0, w, ttl.height);
    dst->cutRect = decoFrame;

    // 1. Gradient background
    dst->drawRectGradient(decoFrame, _theme->titleGradientStart(),
                                      _theme->titleGradientEnd());

    // 2. Application icon (optional)
    GgraphicsBitmap* icoMap = _theme->getIcon(info->icon());
    if (icoMap) {
        Grect icoRect(0, 0, icoMap->width(), icoMap->height());
        icoRect.setx(ico.x);
        icoRect.alignCenterVertical(decoFrame);
        dst->drawBitmapAlpha(icoMap, icoRect, 0, 0);
    }

    // 3. Title text (clipped to available width)
    Gfont* font = _theme->titleFont();
    Grect textRect(txt.left, 0, w - txt.rightMargin, font->height);
    textRect.alignCenterVertical(decoFrame);
    dst->drawText(textRect, 5, font, info->title(),
                  _theme->titleTextColor(), talignNone);

    // 4. Button cluster background
    Grect toolBg(w - clusterOuterWidth(), 0, clusterOuterWidth(), ttl.height);
    dst->drawRect(toolBg, _theme->buttonBackground());

    // 5. Close / maximize(restore) / minimize bitmaps
    auto drawBtn = [&](Grect hit, GgraphicsBitmap* bmp) {
        int dw = btn.drawSize.width(), dh = btn.drawSize.height();
        Grect draw(hit.left() + (hit.width() - dw) / 2,
                   hit.top()  + (hit.height() - dh) / 2, dw, dh);
        dst->drawBitmap(bmp, draw, 0, 0);
    };
    drawBtn(closeRect(w), _theme->closeButton());
    drawBtn(maxRect(w),   info->isMaximized() ? _theme->restoreButton()
                                               : _theme->maximizeButton());
    drawBtn(minRect(w),   _theme->minimizeButton());
}
```

### Button hit-test

Buttons are right-aligned inside the cluster. `hitRectAt(w, 0)` = close, `hitRectAt(w, 1)` = maximize, `hitRectAt(w, 2)` = minimize.

```cpp
Grect DecorationRenderer::hitRectAt(int w, int indexFromRight) const {
    DecorationButtonMetrics btn = _metrics->buttons();
    int x = w - btn.clusterPadding.right
              - (indexFromRight + 1) * btn.hitSize.width()
              - indexFromRight * btn.spacing;
    return Grect(x, btn.clusterPadding.top,
                 btn.hitSize.width(), btn.hitSize.height());
}

DecoHitAction DecorationRenderer::hitTest(IServerWindowDecoration* info, Gpoint p) {
    if (!info->hasTitleBar()) return DH_NONE;
    if (p.y() < 0 || p.y() >= _metrics->title().height) return DH_NONE;
    int w = info->frameWidth();
    if (closeRect(w).contains(p)) return DH_CLOSE;
    if (maxRect(w).contains(p))   return DH_MAXIMIZE;
    if (minRect(w).contains(p))   return DH_MINIMIZE;
    if (titleRect(w).contains(p)) return DH_TITLE_DRAG;
    return DH_NONE;
}
```

---

## Title bar layout (800px wide example)

```
 0px                                                               800px
 ┌──────────────────────────────────────────────────────────────────────┐
 │5px│ icon │  window title text  │  ...  │ [−] [□] [×] │8px│
 │   │ 16px │  left=24  right=60px buffer  │       80px   │   │
 └──────────────────────────────────────────────────────────────────────┘
                                                   ↑
                                     cluster: 6 + 22+22+22 + 8 = 80px
```

Hit zones inside cluster (right to left):
- `close`:    `[w-30, 1, 22, 22]`
- `maximize`: `[w-52, 1, 22, 22]`
- `minimize`: `[w-74, 1, 22, 22]`

---

## IServerWindowDecoration — window side

`Window` implements this interface so `DecorationRenderer` can query state without depending on the `Window` class:

```cpp
class IServerWindowDecoration {
public:
    virtual int         frameWidth()  const = 0;
    virtual const char* title()       const = 0;
    virtual const char* icon()        const = 0;
    virtual bool        isMaximized() const = 0;
    virtual bool        hasTitleBar() const = 0;
};

// Window's implementation
int         Window::frameWidth()  const { return width; }
const char* Window::title()       const { return caption.c_str(); }
const char* Window::icon()        const { return iconPath.c_str(); }
bool        Window::isMaximized() const { return windowState == wtMaximized; }
bool        Window::hasTitleBar() const { return drawTitleBar; }
```

Calling `setCaption` or changing window state marks `_decoDirty = true`. `Composer::buildFrame` repaints the decoration surface only on that tick, then clears the flag.

---

## Window shapes

`DecorationRenderer` owns the two shape objects shared across all windows:

| Shape | Used when | Effect |
|---|---|---|
| `RoundWindowShape` | Normal state | Clips corners (radius from `borderRadius = 6`) |
| `RectWindowShape` | Maximized state | No clip — full rectangle blit (faster) |

At window creation `WindowService` calls:

```cpp
window->setShapes(renderer->windowShape(), renderer->rectShape());
```

`Window::activeShape()` returns the correct one based on current state; the compositor consults it per-pixel during blending.
