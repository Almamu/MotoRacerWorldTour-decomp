#include "common.h"
#include "match.h"
#include "langimg/font.h"
#include "psyq.h"
#include "langimg/ui.h"
#include "langimg/screen.h"
#include "langimg/display.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/mr3.h"
#include "langimg/dashboard.h"
#include "stdarg.h"
#include "langimg/strutil.h"
#include "langimg/camera.h"
#include "langimg/frame.h"

// gPacketNext as this part reads it (with lui: by a second name, not one of the
// small globals; the ordering tables' code further on reads it with $gp)
extern int gPacketNext_far; // gPacketNext by its second name, not one of the small globals
SECOND_NAME("gPacketNext_far", "gPacketNext");
#define gPacketNext58 (*(u8 **)&gPacketNext_far)

/* One file (docs/source_files.md): the texts' lookup (func_80086A38) and the functions after
 * it (the old chunk_58's tail; docs/matching/issue-59-langimg-chunk58.md), the screens' list
 * (the old chunk_59) and the ordering tables (chunk_60's head, to OtBufferDelete). Its data: the
 * texts in the language played, the languages' names, the packets' buffer, and the ordering
 * tables' two vtables, which end it. */

// Four shorts (2-byte aligned: copied with lwl/lwr)

// The game's settings (chunk_23's Config)
struct Cfg58 {
    u8 m_00[0x84];
    int m_84;
    int m_88;
    u8 m_8C[0x1F0];
    int m_27C;
    int m_280;
    int m_284;
};

// A camera's target

// The start's lights (0x34 bytes): their centre, corner and size, the
// lamps' kinds and levels, the step, its progress, start and length
struct Set58 {
    short m_00, m_02;
    short m_04, m_06;
    short m_08;
    short m_0A;
    int m_0C; // the images: off, then the lamps' (indexed by their kinds)
    int m_10;
    int m_14;
    s8 m_18[6]; // the lamps' kinds
    u8 m_1E[6]; // and levels
    short m_24;
    u8 m_26[2];
    int m_28;
    int m_2C;
    int m_30;
};
// An image on the map: its texture page coordinates, its CLUT and page
struct Img58 {
    u8 m_00, m_01;
    u16 m_02; // the CLUT
    u8 m_04[2];
    u16 m_06; // the page
};
// The map: where it's drawn, how the track is turned onto it, its images
struct Map58 {
    short m_00, m_02;
    MATRIX m_04;
    Img58 *m_24; // the bikes' dot
    Img58 *m_28; // the map
};

// A point and two values
struct Pt58 {
    short m_00;
    short m_02;
    u8 m_04[0x20];
    int m_24;
    int m_28;
};

// A buffer: its memory, its size, whether it owns it
struct Buf58 {
    void *m_00;
    int m_04;
    int m_08;
};

extern Cfg58 D_800CC030;
// The steps' lengths (12), declared with one so they're reached through $gp.
// An array: func_80085888's read may alias its stores into c and stays
// between them, as the original's (a scalar's moves above them).
extern int D_800CBD68; // five Ent58s, declared small: its address is one `la`

extern "C" {
void func_80085888(Set58 *c, int b);
int func_80086A38(Buf58 *b, int i);
void func_80086A50(Pt58 *c, int a, int b);
Buf58 *func_80086E68(Buf58 *b);
void func_80086E7C(Buf58 *b, int f);
void func_80086EC0(Buf58 *b);
void func_80086F14(Buf58 *b, void *p, int n);
void func_80086F20(Buf58 *b, int n);
}

int func_80086A38(Buf58 *b, int i) {
    return ((int *)b->m_08)[i];
}

void func_80086A50(Pt58 *c, int a, int b) {
    c->m_00 = a;
    c->m_02 = b;
    c->m_24 = D_800CC030.m_84;
    c->m_28 = D_800CC030.m_88;
}

extern "C" {
void func_80086A78(Map58 *m);
}

// A draw mode packet: its tag and its one word
struct Dm58 {
    u_long m_tag;
    u_long m_code;
};

/* The draw mode packet and the map's quad are linked with ADD_PRIM_E (a
 * statement expression, not a do { } while (0)), the first followed by
 * gPacketNext58 += 8: the original keeps a copy of the packet pointer for the
 * link and bumps another. */
void func_80086A78(Map58 *m) {
    Race *r = gRace->m_race;

    if ((u32)(r->m_10->m_state - 5) >= 2) {
        if (m->m_24) {
            int *pl = r->m_placeOf;
            int i = 0;
            RaceEntry *b = r->m_entries;

            for (; i < 5; b++, i++, pl++) {
                if (((u32)b->m_flags >> 6) & 1) {
                    Vector3 w, v;
                    u32 col;
                    u_long *p;

                    VecShrTo(&v, &b->m_bike->m_64, 12);
                    VecRotate(&m->m_04, &v, &w);
                    VecAdd(&w, (Vector3 *)m->m_04.t);
                    col = 0xF04020;
                    if ((int)(b->m_flags << 26) >> 27 == 1) {
                        col = 0xFF40;
                    } else if (!*pl) {
                        col = 0xFF;
                    }
                    p = (u_long *)gPacketNext58;
                    p[0] = 0x4000000;
                    p[1] = col | 0x64000000;
                    p[2] = XY(m->m_00 + w.vx - 3, m->m_02 + w.vy - 3);
                    {
                        Img58 *im = m->m_24;
                        int u = im->m_00;
                        int t = im->m_01;
                        int c = im->m_02;

                        p[4] = 0x80008;
                        p[3] = u | (t << 8) | (c << 16);
                    }
                    ADD_PRIM(gOt + 1, gPacketNext58);
                    gPacketNext58 += 0x14;
                }
            }
            {
                Dm58 *p = (Dm58 *)gPacketNext58;

                p->m_tag = 0x1000000;
                p->m_code = (m->m_24->m_06 & 0x1FF) | 0xE1000200;
                ADD_PRIM_E(gOt + 1, gPacketNext58);
                gPacketNext58 += 8;
            }
        }
        if (m->m_28) {
            u8 *p = gPacketNext58;

            *(u_long *)(p + 0) = 0x9000000;
            *(u_long *)(p + 4) = 0x2EFFFFFF;
            *(short *)(p + 0x08) = m->m_00;
            *(short *)(p + 0x0A) = m->m_02;
            *(short *)(p + 0x10) = m->m_00 + 0x68;
            *(short *)(p + 0x12) = m->m_02;
            *(short *)(p + 0x18) = m->m_00;
            *(short *)(p + 0x1A) = m->m_02 + 0x40;
            *(short *)(p + 0x20) = m->m_00 + 0x68;
            *(short *)(p + 0x22) = m->m_02 + 0x40;
            p[0x0C] = m->m_28->m_00;
            p[0x0D] = m->m_28->m_01;
            p[0x14] = m->m_28->m_00 + 0x68;
            p[0x15] = m->m_28->m_01;
            p[0x1C] = m->m_28->m_00;
            p[0x1D] = m->m_28->m_01 + 0x40;
            p[0x24] = m->m_28->m_00 + 0x68;
            p[0x25] = m->m_28->m_01 + 0x40;
            *(u16 *)(p + 0x16) = m->m_28->m_06;
            *(u16 *)(p + 0x0E) = m->m_28->m_02;
            ADD_PRIM_E(gOt + 1, gPacketNext58);
            gPacketNext58 += 0x28;
        }
    }
}

Buf58 *func_80086E68(Buf58 *b) {
    b->m_00 = 0;
    b->m_04 = 0;
    b->m_08 = 0;
    return b;
}

void func_80086E7C(Buf58 *b, int f) {
    func_80086EC0(b);
    if (f & 1) {
        operator delete(b);
    }
}

/* The memory freed if it's the buffer's own. */
void func_80086EC0(Buf58 *b) {
    if (b->m_08 && b->m_00) {
        free(b->m_00);
        b->m_00 = 0;
    }
    b->m_04 = 0;
    b->m_08 = 0;
}

void func_80086F14(Buf58 *b, void *p, int n) {
    b->m_00 = p;
    b->m_04 = n;
}

void func_80086F20(Buf58 *b, int n) {
    b->m_00 = malloc(n);
    b->m_04 = n;
    b->m_08 = 1;
}

// The GTE's ORGB: the colour of IR1-IR3, 5 bits each
#define ORGB58() \
    ({ \
        int _v; \
        __asm__ volatile("mfc2 %0, $29" : "=r"(_v)); \
        _v; \
    })

// One pixel of a row, its dither added: the bytes of the next one are read
// before the colour is taken (each IR its own mtc2, so r dies first and
// takes the first register)
#define PIX58(o, dd, next) \
    r += dd; \
    g += dd; \
    b += dd; \
    r <<= 4; \
    g <<= 4; \
    b <<= 4; \
    GTE_MTC2(r, 9); \
    GTE_MTC2(g, 10); \
    GTE_MTC2(b, 11); \
    next; \
    q[o] = ORGB58();

#define ROW58(d0, d1, d2, d3) \
    k = n; \
    do { \
        int r, g, b; \
        r = s[0]; \
        g = s[1]; \
        b = s[2]; \
        PIX58(0, d0, (r = s[3], g = s[4], b = s[5])) \
        PIX58(1, d1, (r = s[6], g = s[7], b = s[8])) \
        PIX58(2, d2, (r = s[9], g = s[10], b = s[11])) \
        PIX58(3, d3, (k--, s += 12)) \
        q += 4; \
    } while (k);

/* A decoded movie strip's 24-bit pixels made 15-bit in place, with a 4x4
 * ordered dither, through the GTE's IR and ORGB: each four rows copied to the
 * scratchpad first. */
extern "C" void func_80086F64(Buf58 *bf, u_long *p, int w, int h) {
    u16 *q = (u16 *)p;
    u32 *t = (u32 *)q;
    int n;
    int j;
    int k;

    h = (h + 3) >> 2;
    n = (w + 3) >> 2;
    do {
        u8 *s = (u8 *)0x1F800200;
        u32 *c = (u32 *)0x1F800200;

        j = n * 3;
        do {
            u32 a0 = t[0];
            u32 a1 = t[1];
            u32 a2 = t[2];
            u32 a3 = t[3];

            c[0] = a0;
            c[1] = a1;
            c[2] = a2;
            c[3] = a3;
            t += 4;
            c += 4;
        } while (--j);
        ROW58(-4, 0, -3, 1)
        ROW58(2, -2, 3, -1)
        ROW58(-3, 1, -4, 0)
        ROW58(3, -1, 2, -2)
    } while (--h);
}

/* After the tables (0x800C8C0C): the texts in the language played, which
 * func_80086A38 is given (chunk_03, 22, 27, 37 and 69 read it; chunk_27 and
 * chunk_37 set it), then the languages' names, in Latin-1, and their table,
 * which nothing reads. */
void *D_800C8C0C = 0;
char D_800C8C10[] = "English";
char D_800C8C18[] = "Fran\347ais";
char D_800C8C24[] = "Deutsch";
char D_800C8C2C[] = "Italiano";
char D_800C8C38[] = "Espa\361ol";
char D_800C8C40[] = "Svenska";
char *gLanguageNames[6] = {D_800C8C10, D_800C8C18, D_800C8C24, D_800C8C2C, D_800C8C38, D_800C8C40};

// A primitive's tag: the next one's address and its length (PsyQ's P_TAG)
struct Tag59 {
    unsigned m_addr : 24;
    unsigned m_len : 8;
};

// A screen as the list makes them (new, new[]): its lens set up first
// (chunk_60's LensSetup), then the screen (chunk_65's ScreenInit);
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
void func_800AA524(int mode);  // DecDCTReset
int func_800AA558(u_long *bs); // DecDCTBufSize
void func_800A6A4C(void);
void func_800A6A98(u_long *bs, u_long *buf); // DecDCTvlc
int func_800AA600(int mode);                 // DecDCToutSync
void func_800AC0B0(RECT *r, u_long *p);      // LoadImage
int func_80087468(Dec59 *d, Mov59 *h, int mode, int x, int y, Msk59 *mk);
}

/* A movie frame decoded and loaded: by strips (a bitstream each, with the
 * mask or colour key applied), or in one piece. */
int func_80087468(Dec59 *d, Mov59 *h, int mode, int x, int y, Msk59 *mk) {
    int r = 0;
    u_long *tab = h->m_08;

    if (!bcmp(tab, "MCOL", 4)) {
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
                        func_80086F64((Buf58 *)d, out, 16, h->m_06);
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
// `h - (x + 8)` goes through Sub59: written in place, fold makes it `(h - 8) - x`, where the
// original subtracts an `x + 8` that loop.c hoists before each row's loop. Each case declares its
// own `first`, `rowfirst` and `prev` (shared, they were one pseudo each across cases, in saved
// registers). Mode 2's third tile calls ScreenSetY in each arm of the row test: the original's
// arms share the call's tail by cross-jumping, the value in $a1 (through one local it was a
// global pseudo in $v0). The rows clear `prev` and `rowfirst` at their top. The case labels of
// modes 1 and 2 are the original's jump table's (the parked C had them swapped).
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
            first = 0;
            for (row = 0; row < 2; row++) {
                prev = 0;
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
            }
            break;
        }
        case 2: {
            int row;
            Screen *first, *rowfirst;
            int x, y;

            va_arg(ap, int);
            va_arg(ap, int);
            x = va_arg(ap, int);
            y = va_arg(ap, int);
            first = 0;
            for (row = 0; row < 2; row++) {
                rowfirst = 0;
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
                // Mode 0's 2 in $s2 as the original's, set in the body: otherwise loop.c hoists one
                // pseudo for the 2 of every mode's `i == 2`, which gets no register
                register int two asm("$18") = 2;

                t->m_4C = 0x110;
                if (i < 2) {
                    ScreenSetMarginBottom(t, 8);
                    ScreenSetBelow(t, 0, 0);
                    ScreenSetY(t, (Sub59(g->m_h, x + 8)) << 16);
                } else if (i == two) {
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
        case 1:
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

/* The models' table (cobjet.h), after the file's data (0x800C8C68) */
struct ModelTable;
ModelTable *gModels = 0;

/* (docs/matching/issue-61-langimg-chunk60.md) */

extern "C" {
// A GCC 2 vtable entry
#define VCALL(o, i) ((o)->m_vt[i].m_func((char *)(o) + (o)->m_vt[i].m_delta))

// Something with eight halfwords at 0x5C
// An entry of a list, with flags for each parity of the frame
// A pool of 0x68-byte items
struct Pool60 {
    int m_00;
    u8 *m_items;
    u8 **m_free;
    short m_0C, m_0E;
};

struct Node60;

// A list of nodes
struct Node60 {
    int m_00;
    Node60 *m_next;
};

// A pool of items of any size (0x10 bytes)

// Indices handed out (0x20 bytes)
// An id's references and its item

// An item of 36 bytes in a list

// Indices handed out (0x20 bytes)
// An id's description (12 bytes)

// What holds four of the pieces
// What a holder is set up for
struct Cfg60 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[0xC];
    struct Model60 *m_28;
};
// A model: whether its frames are 12 bytes (1) or 8, and the frames
struct Model60 {
    u8 m_00[0x16];
    u8 m_16;
    u8 m_17;
    u8 *m_18;
};
// A pooled item (0x68 bytes, func_80089F5C's), linked in its pool's list
// An entry of the game's table at 0xC70's 0x50 (16 bytes)
// What func_8008A70C is given: the entry's index at 0xA
struct Want60 {
    u8 m_00[0xA];
    short m_0A;
};

struct Hold60 {
    int m_00;
    Cfg60 *m_04;
    u16 m_08;
    u8 m_0A[2];
    u8 m_0C[0x20];
    u8 m_2C[0x10];
    u8 m_3C[0x10];
    u8 m_4C[0x10];
};

extern int D_800C8C74;
void __builtin_delete(void *p);

void func_8008A70C(struct Hold60 *h, Want60 *w);
void ClearOTagR(u_long *ot, int n);
void *memset(void *p, int c, size_t n);

void func_80089F5C(Pool60 *p, int n);
extern short gTanTable[];
long ratan2(long y, long x);
int func_80089354(ScreenList *m, int a);
void *malloc(unsigned int n);
}

/* The first entry that can be chosen, from the end or the start. The
 * downward search is a while (1) with its bound tested first inside, so GCC
 * doesn't rotate it (and indexes the entries afresh each time). */
int ScreenListFind(ScreenList *m, int last) {
    int r = -1;
    int i;

    if (last) {
        i = m->m_n - 1;
        while (1) {
            Screen *e;

            if (i < 0) {
                break;
            }
            e = m->m_items[i];
            if (e && e->m_48 && e->m_44) {
                r = i;
            }
            if (r != -1) {
                break;
            }
            i--;
        }
    } else {
        for (i = 0; r == -1 && i < m->m_n; i++) {
            Screen *e = m->m_items[i];

            if (e && e->m_48 && e->m_44) {
                r = i;
            }
        }
    }
    return r;
}

/* An entry chosen: its object's virtual call 5. */
int ScreenListSelect(ScreenList *m, int i) {
    gOtBuffer = m->m_items[i]->m_ot;
    gOt = VCALL(gOtBuffer, 5);
    m->m_cur = i;
    return gOt != 0;
}

int func_80089354(ScreenList *m, int a) {
    int r = 0;

    if (a && m->m_cur >= 0 && m->m_cur < m->m_n && m->m_items[m->m_cur]->m_placed) {
        r = ScreenGetRect(m->m_items[m->m_cur], (RECT *)a);
    }
    return r;
}

void ScreenDelete(Screen *a) {
    ScreenFreeOt(a);
}

// The projection's derived values: its focal length, the half-height and the
// field of view's angle (as chunk_65's LensUpdate)
void LensSetup(CameraLens *p) {
    int a = p->m_20 * p->m_44 / p->m_24;
    int t;

    p->m_14 = p->m_00;
    p->m_18 = p->m_04;
    p->m_28 = p->m_08;
    p->m_30 = p->m_10;
    p->m_2C = p->m_0C;
    p->m_40 = a;
    t = (p->m_08 << 12) / (gTanTable[(p->m_10 / 2) & 0xFFF] * 2);
    p->m_3C = t;
    p->m_38 = ratan2(p->m_0C << 12, t * (a << 1)) * 2;
    p->m_4C = (p->m_40 * p->m_40) >> 16;
    p->m_48 = (gTanTable[(p->m_30 / 2) & 0xFFF] << 8) / gTanTable[(p->m_34 / 2) & 0xFFF];
}

/* The file's data: the packets' buffer, the two vtables, the display's
   settings. */
u8 *gPacketStart = 0;
u8 *gPacketNext = 0;
int D_800C8C74 = 0;
int gPacketSize = 0;

// clang-format off
#define VT60(fn) {0, 0, (u_long * (*)(void *)) fn}
OtBufferVtEntry gOtBufferBaseVtable[9] = {
    {0, 0, 0},
    VT60(OtBufferBaseDelete),
    VT60(OtBufferBaseSetSize),
    VT60(OtBufferFree),
    VT60(OtBufferBaseClear),
    VT60(OtBufferOt),
    VT60(OtBufferFrame),
    VT60(OtBufferLast),
    VT60(OtBufferEntry),
};
OtBufferVtEntry gOtBufferVtable[9] = {
    {0, 0, 0},
    VT60(OtBufferDelete),
    VT60(OtBufferSetSize),
    VT60(OtBufferFree),
    VT60(OtBufferClear),
    VT60(OtBufferOt),
    VT60(OtBufferFrame),
    VT60(OtBufferLast),
    VT60(OtBufferEntry),
};
#undef VT60
// clang-format on

OtBuffer *OtBufferBaseInit(OtBuffer *b) {
    b->m_vt = gOtBufferBaseVtable;
    gPacketStart = 0;
    b->m_tables = 0;
    b->m_len = 0;
    b->m_margin = 0;
    b->m_stride = 0;
    PacketsReset();
    return b;
}

void OtBufferBaseDelete(OtBuffer *b, int flags) {
    b->m_vt = gOtBufferBaseVtable;
    OtBufferFree(b);
    if (flags & 1) {
        __builtin_delete(b);
    }
}

int PacketsSet(u8 *start, int size) {
    if (!start) {
        return 0;
    }
    gPacketStart = start;
    gPacketSize = size;
    return PacketsReset();
}

int PacketsReset(void) {
    D_800C8C74 = 0;
    gPacketNext = gPacketStart;
    return gPacketStart != 0;
}

int OtBufferFree(OtBuffer *b) {
    if (b->m_tables) {
        free(b->m_tables);
        b->m_tables = 0;
    }
    gPacketStart = 0;
    return 1;
}

int OtBufferBaseSetSize(OtBuffer *b, int a, int n) {
    b->m_margin = n;
    b->m_len = a;
    b->m_stride = n * 2 + a;
    return 1;
}

int OtBufferSizeOk(OtBuffer *b, int a, int n) {
    return a + n * 2 > 0;
}

u_long *OtBufferOt(OtBuffer *b) {
    u_long *v = VCALL(b, 6);

    if (v && b->m_ready && b->m_ready == 1) {
        v += b->m_margin;
    }
    return v;
}

u_long *OtBufferFrame(OtBuffer *b) {
    u_long *r = 0;

    if (b->m_tables && b->m_ready && b->m_ready == 1) {
        r = b->m_tables + b->m_stride * gDrawBuffer;
    }
    return r;
}

u_long *OtBufferLast(OtBuffer *b) {
    u_long *r = 0;

    if (b->m_tables) {
        r = b->m_tables + b->m_stride * gDrawBuffer + b->m_stride - 1;
    }
    return r;
}

u_long *OtBufferEntry(OtBuffer *b, int i) {
    u_long *r = 0;

    if (b->m_tables) {
        r = b->m_tables + b->m_margin + b->m_stride * gDrawBuffer + i;
    }
    return r;
}

int OtBufferBaseClear(void) {
    return 0;
}

OtBuffer *OtBufferInit(OtBuffer *b) {
    OtBufferBaseInit(b);
    b->m_vt = gOtBufferVtable;
    b->m_ready = 1;
    return b;
}

int OtBufferSetSize(OtBuffer *b, int a, int n) {
    int r = 0;

    if (OtBufferSizeOk(b, a, n)) {
        u_long *m = (u_long *)malloc((a + n * 2) * 8);

        if (m) {
            if (b->m_tables) {
                free(b->m_tables);
                b->m_tables = 0;
            }
            OtBufferBaseSetSize(b, a, n);
            b->m_tables = m;
            r = 1;
        }
    }
    VCALL(b, 4);
    return r;
}

/* The frame's ordering table cleared. gPacketNext is read here with lui and
 * lw into one register, not through $gp as elsewhere in the file: through its
 * second name, declared as a small object, GCC reads it $gp-relative and
 * maspsx (the name not being one of the chunk's small globals) expands that
 * into the assembler's lw macro, lui and lw on the destination. The register
 * variable gives the original's $v1 for it. */
int OtBufferClear(OtBuffer *b) {
    register int r asm("$3");

    if (!b->m_tables) {
        return 0;
    }
    ClearOTagR(b->m_tables + b->m_stride * gDrawBuffer, b->m_stride);
    PacketsReset();
    r = gPacketNext_far;
    return r != 0;
}

void OtBufferDelete(OtBuffer *b, int flags) {
    OtBufferBaseDelete(b, flags);
}

/* frame.h's (uninitialized: this file's .sbss, docs/data_map.md ".bss"): the
 * ordering tables' code sets them */
extern "C" {
u_long *gOt;
OtBuffer *gOtBuffer;
}
