#ifndef gpaddingH
#define gpaddingH

//POD para 4 offsets simétricos (left/top/right/bottom). Sin invariante — por
//eso struct con campos públicos en vez de clase con getters (como Gsize).
struct Gpadding {
    int left, top, right, bottom;
    Gpadding() : left(0), top(0), right(0), bottom(0) {}
    Gpadding(int l, int t, int r, int b) : left(l), top(t), right(r), bottom(b) {}
};

#endif
