#include <text/textgrid.h>

void TextGrid::fillRow(int r) {
    for (int c = 0; c < _cols; c++) {
        TextCell& x = _cells[r * _cols + c];
        x.ch = ' '; x.fg = _defaultFg; x.bg = _defaultBg;
    }
}

void TextGrid::notifyChange(int absRow) {
    _lineDirty[absRow] = true;
    if (_changeCb) _changeCb(_changeUser, absRow);
}

TextGrid::TextGrid(int cols, int initialRows, int defaultFg, int defaultBg)
    : _cells(0), _lineDirty(0),
      _cols(cols), _totalRows(0),
      _cap(initialRows > 0 ? initialRows : 64),
      _defaultFg(defaultFg), _defaultBg(defaultBg),
      _changeCb(0), _changeUser(0),
      _discardCb(0), _discardUser(0) {
    _cells     = new TextCell[_cap * _cols];
    _lineDirty = new bool[_cap];
    for (int r = 0; r < _cap; r++) { _lineDirty[r] = false; fillRow(r); }
    _totalRows = initialRows;
}

TextGrid::~TextGrid() {
    delete[] _cells;
    delete[] _lineDirty;
}

TextCell& TextGrid::at(int absRow, int col) {
    return _cells[absRow * _cols + col];
}

void TextGrid::setCell(int absRow, int col, char ch, int fg, int bg) {
    if (absRow < 0 || absRow >= _totalRows || col < 0 || col >= _cols) return;
    TextCell& c = _cells[absRow * _cols + col];
    c.ch = ch; c.fg = fg; c.bg = bg;
    notifyChange(absRow);
}

void TextGrid::clearLine(int absRow) {
    if (absRow < 0 || absRow >= _totalRows) return;
    fillRow(absRow);
    notifyChange(absRow);
}

void TextGrid::growIfNeeded() {
    if (_totalRows < _cap) return;
    if (_cap >= MAX_ROWS) {
        //Tope alcanzado: FIFO discard.
        for (int r = 0; r < _totalRows - 1; r++) {
            for (int c = 0; c < _cols; c++)
                _cells[r * _cols + c] = _cells[(r + 1) * _cols + c];
            _lineDirty[r] = true;
        }
        _totalRows--;
        if (_discardCb) _discardCb(_discardUser, 1);
        return;
    }
    int newCap = _cap * 2;
    if (newCap > MAX_ROWS) newCap = MAX_ROWS;
    TextCell* newCells = new TextCell[newCap * _cols];
    bool*     newDirty = new bool[newCap];
    for (int i = 0; i < _totalRows * _cols; i++) newCells[i] = _cells[i];
    for (int r = 0; r < _totalRows; r++) newDirty[r] = _lineDirty[r];
    delete[] _cells;
    delete[] _lineDirty;
    _cells = newCells; _lineDirty = newDirty; _cap = newCap;
    for (int r = _totalRows; r < _cap; r++) _lineDirty[r] = false;
}

int TextGrid::appendLine() {
    growIfNeeded();
    if (_totalRows >= _cap) return _totalRows - 1;
    int idx = _totalRows;
    fillRow(idx);
    _lineDirty[idx] = true;
    _totalRows++;
    if (_changeCb) _changeCb(_changeUser, idx);
    return idx;
}

void TextGrid::reset(int cols, int defaultFg, int defaultBg) {
    delete[] _cells;
    delete[] _lineDirty;
    _cols = cols; _defaultFg = defaultFg; _defaultBg = defaultBg;
    _cap = 64; _totalRows = 0;
    _cells     = new TextCell[_cap * _cols];
    _lineDirty = new bool[_cap];
    for (int r = 0; r < _cap; r++) { _lineDirty[r] = false; fillRow(r); }
}

bool TextGrid::isLineDirty(int absRow) const {
    if (absRow < 0 || absRow >= _totalRows) return false;
    return _lineDirty[absRow];
}

void TextGrid::markLineDirty(int absRow) {
    if (absRow < 0 || absRow >= _totalRows) return;
    _lineDirty[absRow] = true;
}

void TextGrid::clearAllDirty() {
    for (int r = 0; r < _totalRows; r++) _lineDirty[r] = false;
}
