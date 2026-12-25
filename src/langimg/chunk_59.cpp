#include "common.h"
#include "psyq.h"
#include "stdarg.h"
#include "langimg/strutil.h"

// A primitive's tag: the next one's address and its length (PsyQ's P_TAG)
struct Tag59 {
    unsigned m_addr : 24;
    unsigned m_len : 8;
};

// A vtable's entry at 0x20 (GCC 2's {delta, index, function})
struct Vt59 {
    u8 m_00[0x20];
    short m_20;
    short m_22;
    int (*m_24)(void *o);
    u8 m_28[8];
    short m_30;
    short m_32;
    u32 *(*m_34)(void *o); // the first and last primitives
    short m_38;
    short m_3A;
    Tag59 *(*m_3C)(void *o); // the first primitive
};

struct Obj59 {
    u8 m_00[0x14];
    Vt59 *m_14;
};

struct Sub59;
struct Tile59;

extern "C" {
void func_800893C8(Tile59 *t);
void func_800893E8(Sub59 *s);
void func_80095684(Tile59 *t);
}

// chunk_60's part at 0xA0
struct Sub59 {
    int m_00, m_04, m_08, m_0C, m_10;
    u8 m_14[8];
    int m_1C, m_20, m_24;
    u8 m_28[0xC];
    int m_34;
    u8 m_38[0xC];
    int m_44;
    u8 m_48[8];

    Sub59() {
        m_00 = 0xC8;
        m_04 = 0x96;
        m_1C = 0x800;
        m_20 = 0x37;
        m_08 = 0x200;
        m_24 = 0x4C;
        m_0C = 0x100;
        m_10 = m_34 = 0x2AA;
        m_44 = 0x1000;
        func_800893E8(this);
    }
};

// A tile: chunk_66's object (0x110 bytes)
struct Tile59 {
    u8 m_00[0x38];
    int m_38;
    int m_3C;
    int m_40;
    int m_44;
    int m_48;
    int m_4C; // its flags
    u8 m_50[0x48];
    Obj59 *m_98;
    int m_9C;
    Sub59 m_A0;
    u8 m_F0[0x20];

    Tile59() {
        func_80095684(this);
    }
    ~Tile59() {
        func_800893C8(this);
    }
};

// A grid of tiles
struct Grid59 {
    int m_00; // how many tiles
    int m_04;
    int m_08; // a row's width
    int m_0C;
    int m_10; // the tiles' width
    int m_14; // and height
    Tile59 **m_18;
    int m_1C;
    int m_20;
    Tile59 *m_24; // an array of them
    int m_28;
    int m_2C;
    int m_30;
    int m_34;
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
void func_80095794(Tile59 *t, int w, int h);
int func_80088AA8(Grid59 *g);
Tile59 *func_80088BBC(Grid59 *g, int i);
int func_80088FD4(Grid59 *g);
int ScreenListFind(Grid59 *g, int a);
int func_80088D04(Grid59 *g, int a, int b, int c);
int func_8009593C(Tile59 *t);
int func_800958E0(Tile59 *t);
int func_800958D8(Tile59 *t);
Snd59 *func_8008784C(Snd59 *s);
void func_8008788C(Snd59 *s, int f);
void func_80087900(Set59 *s, int a, int b);
Grid59 *func_800879D4(Grid59 *g);
void func_80087A14(Grid59 *g, int f);
int func_80088A08(Grid59 *g, int w, int h);
int func_80088F34(Grid59 *g);
Tile59 *ScreenListGetAt(Grid59 *g, int y, int x);
Tile59 *func_800891C8(Grid59 *g, int i);
Tile59 *ScreenListGet(Grid59 *g, int i);
int func_80087A58(Grid59 *g, int a, int b, int c, int n, int w, int h, int k, int fl, va_list ap);
int func_800960D0(Tile59 *t, int a, int n, int x);
int func_800961EC(Tile59 *t, int a);
void *memset(void *p, int c, unsigned int n);
int ScreenListSetLayout(Grid59 *g, int force, int mode, va_list ap);
void func_800957C0(Tile59 *t, Tile59 *a, int b);
void func_800957D4(Tile59 *t, Tile59 *a, int b);
void func_800957E8(Tile59 *t, Tile59 *a, int b);
void func_800957FC(Tile59 *t, Tile59 *a, int b);
void func_80095810(Tile59 *t, Tile59 *a);
void func_80095820(Tile59 *t, int a);
void func_80095830(Tile59 *t, int a);
void func_80095840(Tile59 *t, int a);
void func_80095850(Tile59 *t, int a);
void func_80095860(Tile59 *t, int a);
void func_80095870(Tile59 *t, int a);
void func_80095880(Tile59 *t, int a);
void func_80095890(Tile59 *t, int a);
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
#ifdef NON_MATCHING
// 2 off (from 10), the second quotient's register: $a1 where the original
// has $a0. Local alloc gives the division's unused remainder (4 weighted
// references over 1 insn) $a0 before the quotient (8 over 6). The two
// do { } while (0) around the divisions weigh the constant 0x8000000 above
// the index and its x4 ($t0, $t2, $t1); the pitch p apart from the product
// k gives the pitch $v1, and k = p; k *= b; in the then-arm keeps GCC's
// jump pass from turning the if/else into k = p * a; if (...) k = p * b;
// (it does when both arms are k = p * x;).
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
                        s->m_00[i]->m_0E = 0x8000000 / k;
                    } while (0);
                } while (0);
            }
        } while (++i < s->m_04);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_59", func_80087900);
#endif

Grid59 *func_800879D4(Grid59 *g) {
    g->m_10 = 0;
    g->m_14 = 0;
    g->m_1C = 0;
    g->m_20 = -1;
    g->m_34 = -1;
    g->m_04 = 0;
    g->m_0C = 0;
    g->m_08 = 0;
    g->m_00 = 0;
    g->m_18 = 0;
    g->m_24 = 0;
    g->m_28 = -1;
    g->m_30 = 0;
    return g;
}

void func_80087A14(Grid59 *g, int f) {
    func_80088AA8(g);
    if (f & 1) {
        operator delete(g);
    }
}

/* The grid made: its tiles' arrays, the tiles made in order (or backwards), and
 * values given to the edges' and then the rows' tiles from the arguments. */
int func_80087A58(Grid59 *g, int a, int b, int c, int n, int w, int h, int k, int fl, va_list ap) {
    int ok = 0;

    if (a >= 0 && c > 0 && b > 0) {
        int ok2 = 0;

        if ((g->m_18 = new Tile59 *[a + c * b]) != 0) {
            Tile59 *t = new Tile59[n];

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

        g->m_0C = b;
        g->m_04 = a;
        g->m_08 = c;
        g->m_1C = n;
        g->m_00 = a + c * b;
        memset(g->m_18, 0, g->m_00 * 4);
        memset(g->m_24, 0, g->m_1C * sizeof(Tile59));
        g->m_10 = w;
        g->m_14 = h;
        g->m_30 = 0;
        g->m_2C = k;
        if (!(fl & 8)) {
            j = 0;
            st = 1;
            if (fl & 0x10) {
                st = -1;
                j = g->m_00 - 1;
            }
            for (i = 0; i < g->m_04; i++) {
                func_80088BBC(g, j);
                j += st;
            }
            for (y = 0; y < g->m_0C; y++) {
                for (i = 0; i < g->m_08; i++) {
                    func_80088BBC(g, j);
                    j += st;
                }
            }
        }
        for (i = 0; i < g->m_04; i++) {
            Tile59 *t = func_800891C8(g, i);

            if (fl & 4) {
                v = va_arg(ap, int);
                x = 0;
                if (fl & 0x40) {
                    x = va_arg(ap, int);
                }
                func_800960D0(t, g->m_2C, v, x);
            }
            if (fl & 2) {
                func_800961EC(t, va_arg(ap, int));
            }
        }
        if (ap) {
            for (i = 0; i < g->m_08; i++) {
                if (fl & 4) {
                    v = va_arg(ap, int);
                    x = 0;
                    if (fl & 0x40) {
                        x = va_arg(ap, int);
                    }
                    for (y = 0; y < g->m_0C; y++) {
                        func_800960D0(ScreenListGetAt(g, y, i), g->m_2C, v, x);
                    }
                }
                if (fl & 2) {
                    x = va_arg(ap, int);
                    for (y = 0; y < g->m_0C; y++) {
                        func_800961EC(ScreenListGetAt(g, y, i), x);
                    }
                }
            }
        }
    } else {
        func_80088AA8(g);
    }
    return ok;
}

/* The tiles laid out: all reset, the edges' set, then the rows by the mode
 * (from the arguments: a row, two sizes). */
#ifdef NON_MATCHING
// The original's shape, cases in its order; left: in the two-row modes the original keeps the sizes on the stack and computes x + 8, y + 8 and w + 12 again before each row's loop, where GCC hoists them out of both loops, which shifts the saved registers (480 off).
int ScreenListSetLayout(Grid59 *g, int force, int mode, va_list ap) {
    int r = 0;
    int i, row, w, h;
    Tile59 *t, *prev, *first, *rowfirst;

    if (!g->m_18) {
        goto out;
    }
    if (force || g->m_28 != mode) {
        g->m_28 = mode;
        w = (g->m_10 << 5) >> 12;
        h = (g->m_14 << 5) >> 12;
        for (i = 0; i < g->m_00; i++) {
            t = ScreenListGet(g, i);
            t->m_9C = 0;
            t->m_44 = 1;
            t->m_48 = 0;
            func_80095820(t, 0x7FFFFFFF);
            func_80095830(t, 0x7FFFFFFF);
            func_80095840(t, 0x7FFFFFFF);
            func_80095850(t, 0x7FFFFFFF);
            func_80095860(t, 0);
            func_80095880(t, 0);
            func_80095870(t, 0);
            func_80095890(t, 0);
            t->m_4C = 0x110;
        }
        for (i = 0; i < g->m_04; i++) {
            t = ScreenListGet(g, i);
            if ((unsigned)(i - 2) < 8) {
                func_80095860(t, 0);
                func_80095870(t, 0);
                func_80095880(t, 0);
                func_80095890(t, 0);
            } else {
                func_80095860(t, w + 12);
                func_80095870(t, w + 12);
                func_80095880(t, h + 8);
                func_80095890(t, h + 8);
            }
            func_800957C0(t, 0, 0);
            func_800957E8(t, 0, 0);
            func_800957D4(t, 0, 0);
            func_800957FC(t, 0, 0);
            t->m_4C = 0x110;
            t->m_48 = 1;
        }
        switch (mode) {
        case 3: {
            int x, y;

            va_arg(ap, int);
            va_arg(ap, int);
            x = va_arg(ap, int);
            y = va_arg(ap, int);
            first = 0;
            prev = 0;
            for (row = 0; row < 2; row++) {
                rowfirst = 0;
                for (i = 0; i < g->m_08; i++) {
                    t = ScreenListGet(g, g->m_04 + i + g->m_08 * row);
                    if (i == 0) {
                        rowfirst = t;
                        if (row == 0) {
                            first = t;
                        }
                    }
                    func_80095810(t, prev);
                    t->m_48 = 1;
                    if (row == 0) {
                        func_80095860(t, w + 12);
                        func_800957C0(t, 0, 0);
                        func_80095820(t, 0x8000);
                        t->m_4C = 0x100;
                    } else {
                        func_80095860(t, w);
                        func_800957C0(t, first, 0);
                        func_80095870(t, w + 12);
                        func_800957D4(t, 0, 0);
                        t->m_4C = 0x120;
                    }
                    if (i < 2) {
                        func_80095890(t, 8);
                        func_800957FC(t, 0, 0);
                        func_80095850(t, (g->m_14 - (x + 8)) << 16);
                    } else if (i == 2) {
                        func_80095890(t, 0);
                        func_800957FC(t, rowfirst, 0);
                        func_80095850(t, (g->m_14 - (x + 8) - y) << 16);
                    } else if ((unsigned)(i - 3) < 3) {
                        func_80095880(t, 8);
                        func_800957E8(t, 0, 0);
                        func_800957FC(t, rowfirst, 0);
                    } else if (i == 6) {
                        func_80095880(t, 8);
                        func_800957E8(t, 0, 0);
                        func_80095830(t, (y + 8) << 16);
                    } else if (i == 7) {
                        func_80095880(t, 8);
                        func_800957E8(t, 0, 0);
                        func_80095890(t, 8);
                        func_800957FC(t, 0, 0);
                    }
                    prev = t;
                }
                prev = 0;
            }
            break;
        }
        case 1: {
            int x, y;

            va_arg(ap, int);
            va_arg(ap, int);
            x = va_arg(ap, int);
            y = va_arg(ap, int);
            first = 0;
            rowfirst = 0;
            for (row = 0; row < 2; row++) {
                for (i = 0; i < g->m_08; i++) {
                    t = ScreenListGet(g, g->m_04 + i + g->m_08 * row);
                    if (row == 0 && i == 0) {
                        first = t;
                    }
                    if (i == 0) {
                        rowfirst = t;
                    }
                    func_800957C0(t, 0, 0);
                    func_800957D4(t, 0, 0);
                    func_80095860(t, w + 12);
                    func_80095870(t, w + 12);
                    func_80095810(t, 0);
                    t->m_48 = 1;
                    t->m_4C = row ? 0x210 : 0x10;
                    if (i < 2) {
                        if (row == 1) {
                            func_80095890(t, 8);
                            func_80095850(t, (g->m_14 - (x + 8)) << 16);
                            func_80095830(t, (x + 8) << 16);
                        } else {
                            func_80095890(t, 0);
                            func_80095850(t, (g->m_14 / 2 - x) << 16);
                            func_80095830(t, x << 16);
                        }
                        func_800957FC(t, 0, 0);
                    } else if (i == 2) {
                        int v;

                        if (row == 0) {
                            v = g->m_14 / 2 - x;
                        } else {
                            v = g->m_14 - (x + 8);
                        }
                        func_80095850(t, (v - y) << 16);
                        func_80095890(t, 0);
                        func_800957FC(t, rowfirst, 0);
                        func_80095830(t, y << 16);
                    } else if ((unsigned)(i - 3) < 3) {
                        if (row == 0) {
                            func_80095880(t, 8);
                            func_800957E8(t, 0, 0);
                        } else {
                            func_80095880(t, 0);
                            func_800957E8(t, first, 0);
                        }
                        func_800957FC(t, rowfirst, 0);
                    } else if (i == 6) {
                        if (row == 0) {
                            func_80095880(t, 8);
                            func_800957E8(t, 0, 0);
                            func_80095830(t, (y + 8) << 16);
                        } else {
                            func_80095880(t, 0);
                            func_800957E8(t, first, 0);
                            func_80095830(t, y << 16);
                        }
                    } else if (i == 7) {
                        func_80095830(t, 0x8000);
                        if (row == 0) {
                            func_80095880(t, 8);
                            func_800957E8(t, 0, 0);
                        } else {
                            func_80095850(t, 0x8100);
                            func_80095890(t, 8);
                            func_800957FC(t, 0, 0);
                        }
                    }
                }
                rowfirst = 0;
            }
            break;
        }
        case 0: {
            int m, x, y;

            m = va_arg(ap, int);
            va_arg(ap, int);
            x = va_arg(ap, int);
            y = va_arg(ap, int);
            prev = 0;
            rowfirst = 0;
            for (i = 0; i < g->m_08; i++) {
                t = ScreenListGet(g, g->m_04 + m * g->m_08 + i);
                if (i == 0) {
                    rowfirst = t;
                }
                t->m_48 = 1;
                func_80095810(t, prev);
                func_80095860(t, w + 12);
                func_800957C0(t, 0, 0);
                func_80095870(t, w + 12);
                func_800957D4(t, 0, 0);
                t->m_4C = 0x110;
                if (i < 2) {
                    func_80095890(t, 8);
                    func_800957FC(t, 0, 0);
                    func_80095850(t, (g->m_14 - (x + 8)) << 16);
                } else if (i == 2) {
                    func_80095890(t, 0);
                    func_800957FC(t, rowfirst, 0);
                    func_80095850(t, (g->m_14 - (x + 8) - y) << 16);
                } else if ((unsigned)(i - 3) < 3) {
                    func_80095880(t, 8);
                    func_800957E8(t, 0, 0);
                    func_800957FC(t, rowfirst, 0);
                } else if (i == 6) {
                    func_80095880(t, 8);
                    func_800957E8(t, 0, 0);
                    func_80095830(t, (y + 8) << 16);
                } else if (i == 7) {
                    func_80095880(t, 8);
                    func_800957E8(t, 0, 0);
                    func_80095890(t, 8);
                    func_800957FC(t, 0, 0);
                }
                prev = t;
            }
            break;
        }
        case 2:
            prev = 0;
            for (i = 0; i < g->m_00; i++) {
                t = ScreenListGet(g, i);
                t->m_48 = 1;
                func_800957C0(t, 0, 0);
                func_800957E8(t, 0, 0);
                func_800957D4(t, 0, 0);
                func_800957FC(t, 0, 0);
                func_80095860(t, w + 12);
                func_80095870(t, w + 12);
                func_80095880(t, h + 8);
                func_80095890(t, h + 8);
                func_80095810(t, prev);
                t->m_4C = 0x110;
                prev = t;
            }
            break;
        case -1:
        default:
            g->m_28 = -1;
            break;
        }
    } else {
        r = 1;
    }
    if (g->m_28 != -1) {
        r = func_80088D04(g, 0, 0, 0);
    }
out:
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_59", ScreenListSetLayout);
#endif

/* The tiles resized. */
int func_80088A08(Grid59 *g, int w, int h) {
    Tile59 **t;
    int i;
    int r = 0;

    if (w > 0 && h > 0) {
        t = g->m_18;
        g->m_10 = w;
        g->m_14 = h;
        for (i = 0; i < g->m_00; i++) {
            if (*t) {
                func_80095794(*t, g->m_10, g->m_14);
            }
            t++;
        }
        r = func_80088D04(g, 1, 0, 0);
    }
    g->m_30 = 0;
    return r;
}

/* The tiles deleted. */
int func_80088AA8(Grid59 *g) {
    int i;

    for (i = 0; i < g->m_00; i++) {
        if (g->m_18[i]) {
            delete g->m_18[i];
            g->m_18[i] = 0;
        }
    }
    if (g->m_18) {
        delete[] g->m_18;
        g->m_18 = 0;
    }
    if (g->m_24) {
        delete[] g->m_24;
        g->m_24 = 0;
    }
    g->m_04 = 0;
    g->m_00 = 0;
    g->m_0C = 0;
    g->m_30 = 0;
    return 1;
}

/* A tile made anew. */
Tile59 *func_80088BBC(Grid59 *g, int i) {
    Tile59 *r = 0;

    if (i >= 0 && i < g->m_00) {
        if (g->m_18[i]) {
            delete g->m_18[i];
            g->m_18[i] = 0;
        }
        g->m_18[i] = new Tile59;
        if (g->m_18[i]) {
            r = g->m_18[i];
            func_80095794(r, g->m_10, g->m_14);
        }
    }
    g->m_30 = 0;
    return r;
}

/* The tiles brought up to date, in two passes, unless skipped. */
#ifdef NON_MATCHING
// 16 off aligned (from 25), registers: the second search's flag in $t0
// (here $a2), set to 0 at the start (the original's first flag starts as a
// copy of it, addu $a0, $t0), and the second update loop's count in $v1
// (here $a1). The search loops written with gotos, the count's test at the
// top and the jump back to it (a for is rotated), and the second search's
// test through a block-local (int b = m_3C && m_40; if (!b) need2 = 1;).
// need1 = need2 (need2 = 0 at the top) is folded to need1 = 0 by CSE, as
// is any constant source; with need2 left unset, need1 = need2 gives the
// copy (9 aligned) but not the original's clear at the top, and changes
// what the code does, so it isn't kept.
int func_80088D04(Grid59 *g, int all, int skip1, int skip2) {
    int r1 = 1;
    int r2 = 1;
    int need1;
    int need2 = 0;
    int i;
    Tile59 **p;

    if (!skip1) {
        need1 = 1;
        if (!all) {
            need1 = 0;
            p = g->m_18;
            i = 0;
        loop1:
            if (i < g->m_00) {
                if ((*p)->m_48) {
                    need1 = *p && (*p)->m_38 == 0;
                }
                i++;
                p++;
                if (need1) {
                    goto found1;
                }
                goto loop1;
            }
        }
        if (need1) {
        found1:
            r1 = 1;
            p = g->m_18;
            g->m_30 = 0;
            for (i = 0; i < g->m_00; i++, p++) {
                if ((*p)->m_48) {
                    r1 &= func_8009593C(*p);
                }
            }
        }
    }
    if (!skip2) {
        need2 = 1;
        if (!all) {
            need2 = 0;
            p = g->m_18;
            i = 0;
        loop2:
            if (i < g->m_00) {
                if ((*p)->m_48) {
                    need2 = 0;
                    if (*p) {
                        int b = (*p)->m_3C && (*p)->m_40;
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
        }
        if (need2) {
        found2:
            r2 = 1;
            p = g->m_18;
            g->m_30 = 0;
            for (i = 0; i < g->m_00; i++, p++) {
                if ((*p)->m_48) {
                    r2 &= func_800958E0(*p) && func_800958D8(*p);
                }
            }
        }
    }
    return r2 && r1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_59", func_80088D04);
#endif

/* Each live tile's object told (its method at 0x20). */
int func_80088F34(Grid59 *g) {
    int i;
    Tile59 **t = g->m_18;

    for (i = 0; i < g->m_00; i++) {
        if (*t && (*t)->m_48) {
            Obj59 *o = (*t)->m_98;

            o->m_14->m_24((u8 *)o + o->m_14->m_20);
        }
        t++;
    }
    g->m_30 = 0;
    return 1;
}

/* Each drawn tile's primitives linked after the next one's. */
/* The tag searched for is read first (`k`, masked), then the new link, then
 * the list's start: in that order the loads take the original's registers. */
int func_80088FD4(Grid59 *g) {
    if (g->m_00 > 0 && g->m_2C == 1) {
        int n = ScreenListFind(g, 1);

        if (n > 0) {
            int i = n - 1;
            Tile59 *last = g->m_18[n];
            Tile59 **p = &g->m_18[i];
            Tile59 *prev = last;

            for (; i >= 0; i--, p--) {
                Tile59 *t = *p;

                if (t && t->m_48 && t->m_44) {
                    Obj59 *o = t->m_98;
                    Obj59 *q = prev->m_98;
                    Tag59 *a = o->m_14->m_3C((u8 *)o + o->m_14->m_38);
                    u32 *b = q->m_14->m_34((u8 *)q + q->m_14->m_30);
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
            g->m_30 = (int)last->m_98;
        } else {
            g->m_30 = 0;
        }
    }
    return 1;
}

Tile59 *ScreenListGetAt(Grid59 *g, int y, int x) {
    return ScreenListGet(g, g->m_04 + y * g->m_08 + x);
}

Tile59 *func_800891C8(Grid59 *g, int i) {
    return ScreenListGet(g, i);
}

Tile59 *ScreenListGet(Grid59 *g, int i) {
    return g->m_18[i];
}
