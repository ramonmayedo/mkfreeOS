#include "textlayout.h"
#include "canvasPainter.h"
#include "cstring.h"

Gsize TextLayout::textSize(const Gfont* font, const char* text) {
    if (!font || !text) return Gsize(0, 0);
    int len = 0;
    for (const char* p = text; *p; p++) len++;
    return Gsize(len * (font->width + font->spaceSeparator), font->height);
}

Gsize TextLayout::measure(const Gfont* font, const char* text,
                          int availWidth, bool wordWrap, int padding) {
    if (!font || !text) return Gsize(0, 0);
    int charW = font->width + font->spaceSeparator;

    if (!wordWrap) {
        int len = 0;
        for (const char* p = text; *p; p++) len++;
        return Gsize(len * charW + padding * 2, font->height + padding * 2);
    }

    int lineH  = font->height + 1;
    int availW = availWidth - padding * 2;
    if (availW < charW) availW = charW;

    int lineCount = 1;
    int lineW     = 0;
    int lineLen   = 0;   //0 = línea vacía (sin palabras todavía)

    const char* p = text;
    while (true) {
        const char* wordStart = p;
        while (*p && *p != ' ' && *p != '\n') p++;
        int wordLen = (int)(p - wordStart);
        int wordW   = wordLen * charW;

        if (wordLen > 0) {
            if (lineLen > 0 && lineW + charW + wordW > availW) {
                lineCount++; lineW = 0; lineLen = 0;
            }
            if (lineLen > 0) { lineW += charW; lineLen++; }
            lineW += wordW; lineLen += wordLen;
        }

        if (*p == '\0') break;
        bool nl = (*p == '\n');
        p++;
        if (nl) { lineCount++; lineW = 0; lineLen = 0; }
    }

    return Gsize(availWidth, lineCount * lineH + padding * 2);
}

void TextLayout::draw(GcanvasPainter* canvas, Grect rect, int margin,
                      const Gfont* font, const char* text,
                      Gcolor color, int alignment, bool wordWrap) {
    if (!canvas || !font || !text) return;

    if (!wordWrap) {
        canvas->drawText(rect, margin, const_cast<Gfont*>(font), string(text), color, alignment);
        return;
    }

    int charW  = font->width + font->spaceSeparator;
    int lineH  = font->height + 1;
    int availW = rect.width() - margin * 2;
    int y      = rect.y();

    char line[512];
    int  lineLen = 0;
    int  lineW   = 0;

    const char* p = text;
    while (true) {
        const char* wordStart = p;
        while (*p && *p != ' ' && *p != '\n') p++;
        int wordLen = (int)(p - wordStart);
        int wordW   = wordLen * charW;

        if (wordLen > 0) {
            if (lineLen > 0 && lineW + charW + wordW > availW) {
                line[lineLen] = '\0';
                Grect lr(rect.x(), y, rect.width(), lineH);
                canvas->drawText(lr, margin, const_cast<Gfont*>(font), string(line), color, alignment);
                y += lineH; lineLen = 0; lineW = 0;
            }
            if (lineLen > 0) { line[lineLen++] = ' '; lineW += charW; }
            for (int i = 0; i < wordLen && lineLen < 510; i++)
                line[lineLen++] = wordStart[i];
            lineW += wordW;
        }

        if (*p == '\0') break;
        bool nl = (*p == '\n');
        p++;

        if (nl) {
            if (lineLen > 0) {
                line[lineLen] = '\0';
                Grect lr(rect.x(), y, rect.width(), lineH);
                canvas->drawText(lr, margin, const_cast<Gfont*>(font), string(line), color, alignment);
                lineLen = 0; lineW = 0;
            }
            y += lineH;
        }
    }

    if (lineLen > 0) {
        line[lineLen] = '\0';
        Grect lr(rect.x(), y, rect.width(), lineH);
        canvas->drawText(lr, margin, const_cast<Gfont*>(font), string(line), color, alignment);
    }
}
