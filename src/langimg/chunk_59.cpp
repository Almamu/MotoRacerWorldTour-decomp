#include "common.h"
#include "psyq.h"
#include "stdarg.h"
#include "langimg/strutil.h"
#include "langimg/screen.h"
#include "langimg/display.h"

// A primitive's tag: the next one's address and its length (PsyQ's P_TAG)
struct Tag59 {
    unsigned m_addr : 24;
    unsigned m_len : 8;
};

// A screen as the list makes them (new, new[]): its lens set up first
// (chunk_60's LensSetup), then the screen (chunk_66's ScreenInit);
// ScreenDelete when it's deleted. screen.h's Screen is plain C, so the
// constructor and destructor are here, and the list's screens are deleted as
// these.
struct ScreenNew : Screen {
    ScreenNew() {
        CameraLens *l = &m_lens;

        l->m_00 = 0xC8;
        l->m_04 = 0x96;
        l->m_1C = 0x800;
        l->m_20 = 0x37;
        l->m_08 = 0x200;
        l->m_24 = 0x4C;
        l->m_0C = 0x100;
        l->m_10 = l->m_34 = 0x2AA;
        l->m_44 = 0x1000;
        LensSetup(l);
        ScreenInit(this);
    }
    ~ScreenNew() {
        ScreenDelete(this);
    }
};

// A sound and its flags
struct Snd59 {
    struct {
        unsigned m_a : 12;
        unsigned m_b : 2;
        unsigned m_c : 2;
        unsigned m_d : 16;
    } m_00;
    void *m_04;
    int m_08;
    u8 m_0C[0x1C];
    void *m_28;
};

struct Kind59 {
    u8 m_00[6];
    u8 m_06;
};

struct Voice59 {
    u8 m_00[4];
    Kind59 *m_04;
    int m_08;
    short m_0C;
    short m_0E;
};

struct Set59 {
    Voice59 **m_00;
    int m_04;
};

extern "C" {
void func_800816B4(void *p, int f);
int func_80088AA8(ScreenList *g);
Screen *func_80088BBC(ScreenList *g, int i);
int func_80088FD4(ScreenList *g);
int func_80088D04(ScreenList *g, int a, int b, int c);
Snd59 *func_8008784C(Snd59 *s);
void func_8008788C(Snd59 *s, int f);
void func_80087900(Set59 *s, int a, int b);
ScreenList *func_800879D4(ScreenList *g);
void func_80087A14(ScreenList *g, int f);
int func_80088A08(ScreenList *g, int w, int h);
int func_80088F34(ScreenList *g);
Screen *func_800891C8(ScreenList *g, int i);
int func_80087A58(ScreenList *g, int a, int b, int c, int n, int w, int h, int k, int fl,
                  va_list ap);
void *memset(void *p, int c, unsigned int n);
}

// A movie's decoder: the work buffer and its size in bytes
struct Dec59 {
    u_long *m_00;
    int m_04;
};
// A movie frame: its size, then the strips' bitstreams (or one, without the tag)
struct Mov59 {
    u8 m_00[4];
    u16 m_04; // width
    u16 m_06; // height
    u_long m_08[1];
};
// A frame's mask: a bit per pixel, rows from the bottom
struct Msk59 {
    u8 m_00[0x4E];
    u16 m_4E[1];
};

extern "C" {
extern u_long D_800C8C60[];
void func_800AA524(int mode);  // DecDCTReset
int func_800AA558(u_long *bs); // DecDCTBufSize
void func_800A6A4C(void);
void func_800A6A98(u_long *bs, u_long *buf); // DecDCTvlc
int func_800AA600(int mode);                 // DecDCToutSync
void func_800AC0B0(RECT *r, u_long *p);      // LoadImage
void func_80086F64(Dec59 *d, u_long *p, int w, int h);
int func_80087468(Dec59 *d, Mov59 *h, int mode, int x, int y, Msk59 *mk);
}

/* A movie frame decoded and loaded: by strips (a bitstream each, with the
 * mask or colour key applied), or in one piece. */
int func_80087468(Dec59 *d, Mov59 *h, int mode, int x, int y, Msk59 *mk) {
    int r = 0;
    u_long *tab = h->m_08;

    if (!bcmp(tab, D_800C8C60, 4)) {
        int n = h->m_04 >> 4;
        u_long *bs = (u_long *)((u8 *)h->m_08 + n * 4 + 4);
        int i;

        func_800AA524(0);
        func_800A6A4C();
        i = 0;
        if (n) {
            int m2 = mode + 2;

            do {
                int sz = func_800AA558(bs) * 4;
                int words = m2 * (h->m_06 << 2);
                u_long *buf = d->m_00;
                u_long *out = (u_long *)((u8 *)buf + sz) + 1;

                if (sz + words * 4 < d->m_04) {
                    RECT rc;
                    u16 *q;

                    func_800A6A98(bs, d->m_00);
                    DecDCTin(d->m_00, mode);
                    rc.w = 16;
                    rc.y = y;
                    rc.x = x + i * 16;
                    rc.h = h->m_06;
                    DecDCTout(out, words);
                    func_800AA600(0);
                    if (mode) {
                        func_80086F64(d, out, 16, h->m_06);
                    } else if (q = (u16 *)out, mk) {
                        int w = h->m_04 >> 4;
                        u16 *src = (u16 *)((u8 *)mk + (i * 2 + 0x34)) + (h->m_06 - 2) * w + 13;
                        int j;

                        for (j = 0; j < words / 8; j++) {
                            int bits = Swap16(*src);
                            int k;

                            for (k = 0; k < 16; k++, q++) {
                                if (bits & 0x8000) {
                                    *q = 0;
                                }
                                bits <<= 1;
                            }
                            src -= w;
                        }
                    } else {
                        int k;

                        for (k = 0; k < words * 2; k++, q++) {
                            int v = *(short *)q;
                            int r5 = v & 0x1F;
                            int g5 = v & 0x3E0;
                            int b5 = v & 0x7C00;

                            if (r5 < 3 || g5 < 0x41 || b5 < 0x801) {
                                *q = 0;
                            }
                        }
                    }
                    func_800AC0B0(&rc, out);
                    r = 1;
                }
                /* The next index in a variable of its own: tab[++i] made
                 * &tab[i] a giv stepped by 4 (and the mask's row one stepped
                 * by 2), both spilled; the original indexes them afresh. */
                {
                    int ni = i + 1;
                    bs += *(u_long *)((u8 *)tab + (ni << 2)) >> 2;
                    i = ni;
                }
            } while (i < n);
        }
        return r;
    } else {
        int sz = func_800AA558(tab);
        u_long *out = d->m_00 + sz + 1;
        int words = h->m_06 * 8;

        if (sz * 4 + h->m_06 * 32 < d->m_04) {
            RECT rc;

            func_800AA524(0);
            func_800A6A4C();
            func_800A6A98(tab, d->m_00);
            DecDCTin(d->m_00, 0);
            rc.w = 16;
            rc.y = y;
            rc.h = h->m_06;
            for (rc.x = x; rc.x < x + h->m_04; rc.x += 16) {
                DecDCTout(out, words);
                func_800AA600(0);
                func_800AC0B0(&rc, out);
                DrawSync(0);
            }
            r = 1;
        }
        return r;
    }
}

Snd59 *func_8008784C(Snd59 *s) {
    s->m_00.m_a = 1;
    s->m_28 = 0;
    s->m_04 = 0;
    s->m_08 = 0;
    s->m_00.m_b = 0;
    s->m_00.m_c = 0;
    return s;
}

void func_8008788C(Snd59 *s, int f) {
    if (s->m_28) {
        operator delete(s->m_28);
        s->m_28 = 0;
    }
    if (s->m_04) {
        func_800816B4(s->m_04, 3);
        s->m_04 = 0;
    }
    if (f & 1) {
        operator delete(s);
    }
}

/* The voices' two rates from their pitch and one of two scales. */
// The two do { } while (0) around the divisions weigh the constant 0x8000000
// above the index and its x4 ($t0, $t2, $t1); the pitch p apart from the product
// k gives the pitch $v1, and k = p; k *= b; in the then-arm keeps GCC's jump pass
// from turning the if/else into k = p * a; if (...) k = p * b; (it does when both
// arms are k = p * x;).
void func_80087900(Set59 *s, int a, int b) {
    int i;

    if (s->m_00 && s->m_04 > 0) {
        i = 0;
        do {
            Voice59 *v = s->m_00[i];

            if (v && v->m_04) {
                int p = v->m_08 >> 8;
                int k;

                if (v->m_04->m_06 & 2) {
                    k = p;
                    k *= b;
                } else {
                    k = p * a;
                }
                do {
                    do {
                        v->m_0C = 0x8000000 / (k * 3);
                        k *= 4;
                        // A workaround: the quotient pinned to $a0. At this loop
                        // weight local alloc gives the division's unused remainder
                        // (4 weighted references over 1 insn) $a0 first, and the
                        // quotient $a1; the weight is what the constant needs.
                        register int q asm("$4") = 0x8000000 / k;

                        s->m_00[i]->m_0E = q;
                    } while (0);
                } while (0);
            }
        } while (++i < s->m_04);
    }
}

ScreenList *func_800879D4(ScreenList *g) {
    g->m_w = 0;
    g->m_h = 0;
    g->m_1C = 0;
    g->m_20 = -1;
    g->m_cur = -1;
    g->m_04 = 0;
    g->m_rows = 0;
    g->m_rowLen = 0;
    g->m_n = 0;
    g->m_items = 0;
    g->m_24 = 0;
    g->m_layout = -1;
    g->m_30 = 0;
    return g;
}

void func_80087A14(ScreenList *g, int f) {
    func_80088AA8(g);
    if (f & 1) {
        operator delete(g);
    }
}

/* The list made: its screens' arrays, the screens made in order (or backwards), and
 * values given to the edges' and then the rows' screens from the arguments. */
int func_80087A58(ScreenList *g, int a, int b, int c, int n, int w, int h, int k, int fl,
                  va_list ap) {
    int ok = 0;

    if (a >= 0 && c > 0 && b > 0) {
        int ok2 = 0;

        if ((g->m_items = new Screen *[a + c * b]) != 0) {
            Screen *t = new ScreenNew[n];

            g->m_24 = t;
            if (t) {
                ok2 = 1;
            }
        }
        if (ok2) {
            ok = 1;
        }
    }
    if (ok) {
        int i, j, y, st, v, x;

        g->m_rows = b;
        g->m_04 = a;
        g->m_rowLen = c;
        g->m_1C = n;
        g->m_n = a + c * b;
        memset(g->m_items, 0, g->m_n * 4);
        memset(g->m_24, 0, g->m_1C * sizeof(Screen));
        g->m_w = w;
        g->m_h = h;
        g->m_30 = 0;
        g->m_2C = k;
        if (!(fl & 8)) {
            j = 0;
            st = 1;
            if (fl & 0x10) {
                st = -1;
                j = g->m_n - 1;
            }
            for (i = 0; i < g->m_04; i++) {
                func_80088BBC(g, j);
                j += st;
            }
            for (y = 0; y < g->m_rows; y++) {
                for (i = 0; i < g->m_rowLen; i++) {
                    func_80088BBC(g, j);
                    j += st;
                }
            }
        }
        for (i = 0; i < g->m_04; i++) {
            Screen *t = func_800891C8(g, i);

            if (fl & 4) {
                v = va_arg(ap, int);
                x = 0;
                if (fl & 0x40) {
                    x = va_arg(ap, int);
                }
                ScreenAllocOt(t, g->m_2C, v, x);
            }
            if (fl & 2) {
                ScreenSetDepth(t, va_arg(ap, int));
            }
        }
        if (ap) {
            for (i = 0; i < g->m_rowLen; i++) {
                if (fl & 4) {
                    v = va_arg(ap, int);
                    x = 0;
                    if (fl & 0x40) {
                        x = va_arg(ap, int);
                    }
                    for (y = 0; y < g->m_rows; y++) {
                        ScreenAllocOt(ScreenListGetAt(g, y, i), g->m_2C, v, x);
                    }
                }
                if (fl & 2) {
                    x = va_arg(ap, int);
                    for (y = 0; y < g->m_rows; y++) {
                        ScreenSetDepth(ScreenListGetAt(g, y, i), x);
                    }
                }
            }
        }
    } else {
        func_80088AA8(g);
    }
    return ok;
}

/* The screens laid out: all reset, the edges' set, then the rows by the mode
 * (from the arguments: a row, two sizes). */
#ifdef NON_MATCHING
// The original's shape, cases in its order (50 aligned, from 172). `h - (x + 8)` goes through
// Sub59: written in place, fold makes it `(h - 8) - x`, where the original subtracts an `x + 8`
// that loop.c hoists before each row's loop (with `y + 8` and `w + 12`; the sizes themselves stay
// on the stack). Each case declares its own `first`, `rowfirst` and `prev`: shared, they were one
// pseudo each across cases, which kept them in saved registers. Mode 1's `rowfirst` is only
// cleared after each row (39 aligned, 727 built): cleared before the loop as well, it outranked `x`
// for a register and `x` took its slot at 0x2C. The original clears it at the top of each row (the
// `j` back has the store in its slot), but written so `y` loses its register to it instead (11
// weighted refs over 189 insns to `rowfirst`'s 11 over 184). Left: those, the registers of mode
// 3's `row` and `rowfirst`, mode 0's 2 (kept in $s2 by the original) and x + 8 / y in $fp / $s4.
// Group X2: `row` declared in modes 3 and 1 each (39 to 27 aligned, 340 to 329 off), and
// mode 3's `first = prev = 0;` (26).
// Group D17 (26 to 7 aligned, 726 built as the original): mode 1's third tile calls ScreenSetY
// in each arm of the row test (each arm loads t into $a0 under its first load, and cross-jumping
// merges the `- y`, the call and the shift, the value in $a1 throughout; through one `v` local
// it was a global pseudo in $v0); and m_4C as `!row ? 0x10 : 0x210` (the original branches
// with `bnez`). Left: mode 3's row registers, mode 1's rowfirst store, mode 0's 2 in $s2.
static inline int Sub59(int a, int b) {
    return a - b;
}

int ScreenListSetLayout(ScreenList *g, int force, int mode, va_list ap) {
    int r = 0;
    int i, w, h;
    Screen *t, *prev;

    if (!g->m_items) {
        goto out;
    }
    if (force || g->m_layout != mode) {
        g->m_layout = mode;
        w = (g->m_w << 5) >> 12;
        h = (g->m_h << 5) >> 12;
        for (i = 0; i < g->m_n; i++) {
            t = ScreenListGet(g, i);
            t->m_camera = 0;
            t->m_44 = 1;
            t->m_48 = 0;
            ScreenSetWidth(t, 0x7FFFFFFF);
            ScreenSetHeight(t, 0x7FFFFFFF);
            ScreenSetX(t, 0x7FFFFFFF);
            ScreenSetY(t, 0x7FFFFFFF);
            ScreenSetMarginLeft(t, 0);
            ScreenSetMarginTop(t, 0);
            ScreenSetMarginRight(t, 0);
            ScreenSetMarginBottom(t, 0);
            t->m_4C = 0x110;
        }
        for (i = 0; i < g->m_04; i++) {
            t = ScreenListGet(g, i);
            if ((unsigned)(i - 2) < 8) {
                ScreenSetMarginLeft(t, 0);
                ScreenSetMarginRight(t, 0);
                ScreenSetMarginTop(t, 0);
                ScreenSetMarginBottom(t, 0);
            } else {
                ScreenSetMarginLeft(t, w + 12);
                ScreenSetMarginRight(t, w + 12);
                ScreenSetMarginTop(t, h + 8);
                ScreenSetMarginBottom(t, h + 8);
            }
            ScreenSetLeft(t, 0, 0);
            ScreenSetAbove(t, 0, 0);
            ScreenSetRight(t, 0, 0);
            ScreenSetBelow(t, 0, 0);
            t->m_4C = 0x110;
            t->m_48 = 1;
        }
        switch (mode) {
        case 3: {
            int row;
            Screen *first, *rowfirst, *prev;
            int x, y;

            va_arg(ap, int);
            va_arg(ap, int);
            x = va_arg(ap, int);
            y = va_arg(ap, int);
            first = prev = 0;
            for (row = 0; row < 2; row++) {
                rowfirst = 0;
                for (i = 0; i < g->m_rowLen; i++) {
                    t = ScreenListGet(g, g->m_04 + i + g->m_rowLen * row);
                    if (i == 0) {
                        rowfirst = t;
                        if (row == 0) {
                            first = t;
                        }
                    }
                    ScreenSetPrev(t, prev);
                    t->m_48 = 1;
                    if (row == 0) {
                        ScreenSetMarginLeft(t, w + 12);
                        ScreenSetLeft(t, 0, 0);
                        ScreenSetWidth(t, 0x8000);
                        t->m_4C = 0x100;
                    } else {
                        ScreenSetMarginLeft(t, w);
                        ScreenSetLeft(t, first, 0);
                        ScreenSetMarginRight(t, w + 12);
                        ScreenSetRight(t, 0, 0);
                        t->m_4C = 0x120;
                    }
                    if (i < 2) {
                        ScreenSetMarginBottom(t, 8);
                        ScreenSetBelow(t, 0, 0);
                        ScreenSetY(t, (Sub59(g->m_h, x + 8)) << 16);
                    } else if (i == 2) {
                        ScreenSetMarginBottom(t, 0);
                        ScreenSetBelow(t, rowfirst, 0);
                        ScreenSetY(t, (Sub59(g->m_h, x + 8) - y) << 16);
                    } else if ((unsigned)(i - 3) < 3) {
                        ScreenSetMarginTop(t, 8);
                        ScreenSetAbove(t, 0, 0);
                        ScreenSetBelow(t, rowfirst, 0);
                    } else if (i == 6) {
                        ScreenSetMarginTop(t, 8);
                        ScreenSetAbove(t, 0, 0);
                        ScreenSetHeight(t, (y + 8) << 16);
                    } else if (i == 7) {
                        ScreenSetMarginTop(t, 8);
                        ScreenSetAbove(t, 0, 0);
                        ScreenSetMarginBottom(t, 8);
                        ScreenSetBelow(t, 0, 0);
                    }
                    prev = t;
                }
                prev = 0;
            }
            break;
        }
        case 1: {
            int row;
            Screen *first, *rowfirst;
            int x, y;

            va_arg(ap, int);
            va_arg(ap, int);
            x = va_arg(ap, int);
            y = va_arg(ap, int);
            first = 0;
            for (row = 0; row < 2; row++) {
                for (i = 0; i < g->m_rowLen; i++) {
                    t = ScreenListGet(g, g->m_04 + i + g->m_rowLen * row);
                    if (row == 0 && i == 0) {
                        first = t;
                    }
                    if (i == 0) {
                        rowfirst = t;
                    }
                    ScreenSetLeft(t, 0, 0);
                    ScreenSetRight(t, 0, 0);
                    ScreenSetMarginLeft(t, w + 12);
                    ScreenSetMarginRight(t, w + 12);
                    ScreenSetPrev(t, 0);
                    t->m_48 = 1;
                    t->m_4C = !row ? 0x10 : 0x210;
                    if (i < 2) {
                        if (row == 1) {
                            ScreenSetMarginBottom(t, 8);
                            ScreenSetY(t, (Sub59(g->m_h, x + 8)) << 16);
                            ScreenSetHeight(t, (x + 8) << 16);
                        } else {
                            ScreenSetMarginBottom(t, 0);
                            ScreenSetY(t, (g->m_h / 2 - x) << 16);
                            ScreenSetHeight(t, x << 16);
                        }
                        ScreenSetBelow(t, 0, 0);
                    } else if (i == 2) {
                        if (row == 0) {
                            ScreenSetY(t, (g->m_h / 2 - x - y) << 16);
                        } else {
                            ScreenSetY(t, (Sub59(g->m_h, x + 8) - y) << 16);
                        }
                        ScreenSetMarginBottom(t, 0);
                        ScreenSetBelow(t, rowfirst, 0);
                        ScreenSetHeight(t, y << 16);
                    } else if ((unsigned)(i - 3) < 3) {
                        if (row == 0) {
                            ScreenSetMarginTop(t, 8);
                            ScreenSetAbove(t, 0, 0);
                        } else {
                            ScreenSetMarginTop(t, 0);
                            ScreenSetAbove(t, first, 0);
                        }
                        ScreenSetBelow(t, rowfirst, 0);
                    } else if (i == 6) {
                        if (row == 0) {
                            ScreenSetMarginTop(t, 8);
                            ScreenSetAbove(t, 0, 0);
                            ScreenSetHeight(t, (y + 8) << 16);
                        } else {
                            ScreenSetMarginTop(t, 0);
                            ScreenSetAbove(t, first, 0);
                            ScreenSetHeight(t, y << 16);
                        }
                    } else if (i == 7) {
                        ScreenSetHeight(t, 0x8000);
                        if (row == 0) {
                            ScreenSetMarginTop(t, 8);
                            ScreenSetAbove(t, 0, 0);
                        } else {
                            ScreenSetY(t, 0x8100);
                            ScreenSetMarginBottom(t, 8);
                            ScreenSetBelow(t, 0, 0);
                        }
                    }
                }
                rowfirst = 0;
            }
            break;
        }
        case 0: {
            Screen *prev, *rowfirst;
            int m, x, y;

            m = va_arg(ap, int);
            va_arg(ap, int);
            x = va_arg(ap, int);
            y = va_arg(ap, int);
            prev = 0;
            rowfirst = 0;
            for (i = 0; i < g->m_rowLen; i++) {
                t = ScreenListGet(g, g->m_04 + m * g->m_rowLen + i);
                if (i == 0) {
                    rowfirst = t;
                }
                t->m_48 = 1;
                ScreenSetPrev(t, prev);
                ScreenSetMarginLeft(t, w + 12);
                ScreenSetLeft(t, 0, 0);
                ScreenSetMarginRight(t, w + 12);
                ScreenSetRight(t, 0, 0);
                t->m_4C = 0x110;
                if (i < 2) {
                    ScreenSetMarginBottom(t, 8);
                    ScreenSetBelow(t, 0, 0);
                    ScreenSetY(t, (Sub59(g->m_h, x + 8)) << 16);
                } else if (i == 2) {
                    ScreenSetMarginBottom(t, 0);
                    ScreenSetBelow(t, rowfirst, 0);
                    ScreenSetY(t, (Sub59(g->m_h, x + 8) - y) << 16);
                } else if ((unsigned)(i - 3) < 3) {
                    ScreenSetMarginTop(t, 8);
                    ScreenSetAbove(t, 0, 0);
                    ScreenSetBelow(t, rowfirst, 0);
                } else if (i == 6) {
                    ScreenSetMarginTop(t, 8);
                    ScreenSetAbove(t, 0, 0);
                    ScreenSetHeight(t, (y + 8) << 16);
                } else if (i == 7) {
                    ScreenSetMarginTop(t, 8);
                    ScreenSetAbove(t, 0, 0);
                    ScreenSetMarginBottom(t, 8);
                    ScreenSetBelow(t, 0, 0);
                }
                prev = t;
            }
            break;
        }
        case 2:
            prev = 0;
            for (i = 0; i < g->m_n; i++) {
                t = ScreenListGet(g, i);
                t->m_48 = 1;
                ScreenSetLeft(t, 0, 0);
                ScreenSetAbove(t, 0, 0);
                ScreenSetRight(t, 0, 0);
                ScreenSetBelow(t, 0, 0);
                ScreenSetMarginLeft(t, w + 12);
                ScreenSetMarginRight(t, w + 12);
                ScreenSetMarginTop(t, h + 8);
                ScreenSetMarginBottom(t, h + 8);
                ScreenSetPrev(t, prev);
                t->m_4C = 0x110;
                prev = t;
            }
            break;
        case -1:
        default:
            g->m_layout = -1;
            break;
        }
    } else {
        r = 1;
    }
    if (g->m_layout != -1) {
        r = func_80088D04(g, 0, 0, 0);
    }
out:
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_59", ScreenListSetLayout);
#endif

/* The screens resized. */
int func_80088A08(ScreenList *g, int w, int h) {
    Screen **t;
    int i;
    int r = 0;

    if (w > 0 && h > 0) {
        t = g->m_items;
        g->m_w = w;
        g->m_h = h;
        for (i = 0; i < g->m_n; i++) {
            if (*t) {
                ScreenSetArea(*t, g->m_w, g->m_h);
            }
            t++;
        }
        r = func_80088D04(g, 1, 0, 0);
    }
    g->m_30 = 0;
    return r;
}

/* The screens deleted. */
int func_80088AA8(ScreenList *g) {
    int i;

    for (i = 0; i < g->m_n; i++) {
        if (g->m_items[i]) {
            delete (ScreenNew *)g->m_items[i];
            g->m_items[i] = 0;
        }
    }
    if (g->m_items) {
        delete[] g->m_items;
        g->m_items = 0;
    }
    if (g->m_24) {
        delete[] (ScreenNew *)g->m_24;
        g->m_24 = 0;
    }
    g->m_04 = 0;
    g->m_n = 0;
    g->m_rows = 0;
    g->m_30 = 0;
    return 1;
}

/* A screen made anew. */
Screen *func_80088BBC(ScreenList *g, int i) {
    Screen *r = 0;

    if (i >= 0 && i < g->m_n) {
        if (g->m_items[i]) {
            delete (ScreenNew *)g->m_items[i];
            g->m_items[i] = 0;
        }
        g->m_items[i] = new ScreenNew;
        if (g->m_items[i]) {
            r = g->m_items[i];
            ScreenSetArea(r, g->m_w, g->m_h);
        }
    }
    g->m_30 = 0;
    return r;
}

/* The screens brought up to date, in two passes, unless skipped. */
// The search loops are written with gotos, the count's test at the top and the jump back to it (a
// for is rotated), and the second search's test through a block-local (int b = m_3C && m_40; if
// (!b) need2 = 1;). The flags are cleared at their declarations and again before each search, the
// "all" case setting them in an else: CSE then finds need1 already 0 at the second clear and makes
// it a copy of need2 (the original's addu $a0, $t0), and with need1 = 1 in the else, jump doesn't
// hoist it above the test. The declarations' order (r1, the flags, r2) gives the prologue's. The
// update loops keep the count in a local, read again after each call (which may change it).
int func_80088D04(ScreenList *g, int all, int skip1, int skip2) {
    int r1 = 1;
    int need1 = 0;
    int need2 = 0;
    int r2 = 1;
    int i;
    Screen **p;

    if (!skip1) {
        if (!all) {
            need1 = 0;
            p = g->m_items;
            i = 0;
        loop1:
            if (i < g->m_n) {
                if ((*p)->m_48) {
                    need1 = *p && (*p)->m_placed == 0;
                }
                i++;
                p++;
                if (need1) {
                    goto found1;
                }
                goto loop1;
            }
        } else {
            need1 = 1;
        }
        if (need1) {
        found1:
            r1 = 1;
            p = g->m_items;
            g->m_30 = 0;
            {
                // Read through a volatile cast so GCSE's PRE doesn't make it one pseudo with the search
                // loops' counts (the original's update loops have theirs in $v1, the searches' in $a1).
                int n = *(volatile int *)&g->m_n;

                for (i = 0; i < n; i++, p++) {
                    if ((*p)->m_48) {
                        r1 &= ScreenPlace(*p);
                        n = g->m_n;
                    }
                }
            }
        }
    }
    if (!skip2) {
        if (!all) {
            need2 = 0;
            p = g->m_items;
            i = 0;
        loop2:
            if (i < g->m_n) {
                if ((*p)->m_48) {
                    need2 = 0;
                    if (*p) {
                        int b = (*p)->m_depthPlaced && (*p)->m_40;
                        if (!b) {
                            need2 = 1;
                        }
                    }
                }
                i++;
                p++;
                if (need2) {
                    goto found2;
                }
                goto loop2;
            }
        } else {
            need2 = 1;
        }
        if (need2) {
        found2:
            r2 = 1;
            p = g->m_items;
            g->m_30 = 0;
            {
                int n = g->m_n;

                for (i = 0; i < n; i++, p++) {
                    if ((*p)->m_48) {
                        r2 &= ScreenPlaceDepth(*p) && func_800958D8(*p);
                        n = g->m_n;
                    }
                }
            }
        }
    }
    return r2 && r1;
}

/* Each live screen's ordering tables told (their vtable's entry 4). */
int func_80088F34(ScreenList *g) {
    int i;
    Screen **t = g->m_items;

    for (i = 0; i < g->m_n; i++) {
        if (*t && (*t)->m_48) {
            OtBuffer *o = (*t)->m_ot;

            o->m_vt[4].m_func((u8 *)o + o->m_vt[4].m_delta);
        }
        t++;
    }
    g->m_30 = 0;
    return 1;
}

/* Each drawn screen's primitives linked after the next one's. */
/* The tag searched for is read first (`k`, masked), then the new link, then
 * the list's start: in that order the loads take the original's registers. */
int func_80088FD4(ScreenList *g) {
    if (g->m_n > 0 && g->m_2C == 1) {
        int n = ScreenListFind(g, 1);

        if (n > 0) {
            int i = n - 1;
            Screen *last = g->m_items[n];
            Screen **p = &g->m_items[i];
            Screen *prev = last;

            for (; i >= 0; i--, p--) {
                Screen *t = *p;

                if (t && t->m_48 && t->m_44) {
                    OtBuffer *o = t->m_ot;
                    OtBuffer *q = prev->m_ot;
                    Tag59 *a = (Tag59 *)o->m_vt[7].m_func(
                        (u8 *)o + o->m_vt[7].m_delta); // the first primitive
                    u32 *b = (u32 *)q->m_vt[6].m_func((u8 *)q +
                                                      q->m_vt[6].m_delta); // the first and last
                    u32 k = b[0] & 0xFFFFFF;
                    u32 v = a->m_addr;
                    Tag59 *r = (Tag59 *)(b[1] | 0x80000000);

                    while (r->m_addr != k) {
                        r = (Tag59 *)(r->m_addr | 0x80000000);
                    }
                    r->m_addr = v;
                }
                prev = t;
            }
            g->m_30 = last->m_ot;
        } else {
            g->m_30 = 0;
        }
    }
    return 1;
}

Screen *ScreenListGetAt(ScreenList *g, int y, int x) {
    return ScreenListGet(g, g->m_04 + y * g->m_rowLen + x);
}

Screen *func_800891C8(ScreenList *g, int i) {
    return ScreenListGet(g, i);
}

Screen *ScreenListGet(ScreenList *g, int i) {
    return g->m_items[i];
}
