#include "common.h"
#include "psyq.h"
#include "langimg/frame.h"
#include "langimg/display.h"
#include "gte.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"

/* chunk_61 from func_8008C500 on, built without -fno-expensive-optimizations
 * (docs/matching/issue-62-langimg-chunk61.md). */

// A colour, or its word
union Col61 {
    int w;
    u8 c[4];
};

// A layer: its scroll, and four colours faded from one set to another
struct Zone61 {
    int m_00; // 0 off, 1 fixed, or fading
    u8 m_04[4];
    int m_08;
    int m_0C;
    int m_10;
    int m_14;
    int m_18;
    int m_1C;
    u8 m_20[4];
    Col61 m_24[4]; // the colours
    Col61 m_34[4]; // from
    Col61 m_44[4]; // to
    int m_54;      // how long
    int m_58;      // how far, 16.16
    u8 m_5C[4];
    int m_60;
    int m_64;
    int m_68;
    int m_6C;
};

struct Plane61 {
    u8 m_00[0xC];
    Vector3 m_0C; // its position
    u8 m_18[0x14];
    Vector3 m_2C;
    int m_38;
    Vector3 m_3C;
    int m_48;
    u8 m_4C[8];
    struct Plane61 *m_54; // the next
    int m_58;             // flags: 1 easing in, 4 the bike's flag
    int m_5C;             // who it doesn't apply to
    short m_60;           // the camera's mode
    short m_62;           // how long it eases in
    short m_64;
    short m_66;
    short m_68; // the angle it got to
    short m_6A, m_6C;
    short m_6E; // the lens's limit
    short m_70;
    short m_72, m_74;
    short m_76; // either plane will do
};

struct List61 {
    u8 m_00[4];
    Plane61 *m_04;
};

// A rectangle and its flags
struct Rect61 {
    u16 m_00;
    u16 m_02;
    u16 m_04;
    u16 m_06;
    int m_08;
    u8 m_0C[0xC];
    int m_18;
};

// A section's point (20 bytes): at 0x10 the ids of its two textures, 7 signed
// bits each, read as shifts: bits 15-21 for even laps, 22-28 for odd ones
// (0x3F: none)
struct Pt61 {
    u8 m_00[0x10];
    u32 m_10;
};
// A track's section (0x68 bytes, race.h's TrackSection): its points
struct Sec61 {
    u8 m_00[0xC];
    Pt61 *m_0C;
    u8 m_10[0x58];
};
struct Track61 {
    Sec61 *m_00;
};
// A bike as func_8008C500 reads it (chunk_29's Bk29)
struct Rider61 {
    u8 m_00[0x20];
    short m_20; // its section, or -1
    short m_22; // its point
    u8 m_24[0x1C];
    u8 m_40; // its lap
};
// The textures loaded: the current one at 8, the table at 0xC
struct Tex61 {
    u8 m_00[8];
    void *m_08;
    void **m_0C;
};

// Six bytes in eight
struct Six61 {
    int m_00;
    u16 m_04;
    u16 m_06;
};

extern int D_800CBDCC;
extern int D_800CBDD4;
extern int D_800CBDE4;
extern int D_800CBDE8;
extern int D_800CBDEC;
extern int D_800CBDF0;
extern int D_800CBDF4;

extern "C" {
void func_8008BA50(void *tex);
void *func_8008C500(Tex61 *o, int a, int b, Rider61 *r, Track61 *t);
int func_8008B998(Plane61 *o, Vector3 *v);
Plane61 *func_8008C678(List61 *l, int a, Vector3 *v, int b);
void func_8008CE34(Zone61 *z);
void func_8008CF58(Zone61 *z);
void func_8008C78C(void);
void func_8008C7E8(Zone61 *z, int a, int b, int c, int d);
void func_8008C808(Zone61 *z, int a, int *b, int *c, int *d, int *e);
void func_8008C83C(Zone61 *z, int *a, int *b, int *c, int *d);
void func_8008C884(Zone61 *z);
Rect61 *func_8008D05C(Rect61 *r, int a, int *b, u16 x, u16 y, u16 w, u16 h);
void func_8008D0A4(Rect61 *r, u16 x, u16 y, u16 w, u16 h);
void func_8008D0CC(Six61 *d, Six61 *s, int n);
void func_8008D0FC(Six61 *d, int n);
void func_8008D120(int *d, int *s, int n);
void func_8008D148(int *d, int n);
}

void *func_8008C500(Tex61 *o, int a, int b, Rider61 *r, Track61 *t) {
    int lap, odd, k;

    if (r->m_20 == -1) {
        goto none;
    }
    lap = (s8)r->m_40;
    odd = lap >= 0 ? lap % 2 : 0;
    if (!odd) {
        u32 w = t->m_00[r->m_20].m_0C[r->m_22].m_10;

        k = (int)(w << 10) >> 25;
    } else {
        u32 w = t->m_00[r->m_20].m_0C[r->m_22].m_10;

        k = (int)(w << 3) >> 25;
        if ((k & 0x3F) != 0x3F) {
            goto found;
        }
        k = (int)(w << 10) >> 25;
    }
    if ((k & 0x3F) == 0x3F) {
        goto none;
    }
found:
    if (o->m_08 != o->m_0C[k]) {
        func_8008BA50(o->m_0C[k]);
    }
    o->m_08 = o->m_0C[k];
    return o->m_0C[k];
none:
    return 0;
}

/* The nearest zone around v that applies to b, else the nearest. */
Plane61 *func_8008C678(List61 *l, int a, Vector3 *v, int b) {
    u32 best = 0x7FFFFFFF;
    u32 any = 0x7FFFFFFF;
    Plane61 *r = 0;
    Plane61 *ra = 0;
    Plane61 *p;
    Vector3 t;
    u32 d;

    for (p = l->m_04; p; p = p->m_54) {
        int m = 1 << b;

        VecSubTo(&t, v, &p->m_0C);
        d = VecLength(&t);
        if (!(p->m_5C & m) && func_8008B998(p, v) == 1 && d < best) {
            best = d;
            r = p;
        }
        if (d < any) {
            any = d;
            ra = p;
        }
    }
    if (!r) {
        r = ra;
    }
    return r;
}

void func_8008C78C(void) {
    D_800CBDD4++;
    D_800CBDF4++;
    D_800CBDCC++;
    D_800CBDE4++;
    D_800CBDE8++;
    D_800CBDEC++;
    D_800CBDF0++;
}

void func_8008C7E8(Zone61 *z, int a, int b, int c, int d) {
    z->m_60 = a;
    z->m_64 = b;
    z->m_68 = c;
    z->m_00 = 1;
    z->m_6C = d;
}

void func_8008C808(Zone61 *z, int a, int *b, int *c, int *d, int *e) {
    z->m_24[0].w = *b;
    z->m_24[1].w = *c;
    z->m_24[2].w = *d;
    z->m_24[3].w = *e;
    z->m_00 = a;
}

void func_8008C83C(Zone61 *z, int *a, int *b, int *c, int *d) {
    z->m_44[0].w = *a;
    z->m_44[1].w = *b;
    z->m_44[2].w = *c;
    z->m_44[3].w = *d;
    z->m_34[0].w = z->m_24[0].w;
    z->m_34[1].w = z->m_24[1].w;
    z->m_34[2].w = z->m_24[2].w;
    z->m_34[3].w = z->m_24[3].w;
}

// A tile's image: its first texel, palette, last texel and page
struct Tile61 {
    u8 m_00, m_01;
    u16 m_02; // the palette
    u8 m_04, m_05;
    u16 m_06; // the texture page
};

// ui.h's ADD_PRIM: packet p linked in at ordering table entry ot
#define ADD_PRIM61(ot, p) \
    { \
        u_long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    }
// gOt read as a table: its high half then gets a register of its own (as chunk_52's gOtArr)
extern u_long *gOtArr61[] asm("gOt");
// The ordering table entry z, or the last one
static inline int OtZ61(int z) {
    int n = gOtBuffer->m_len;

    if (z >= n) {
        z = n - 1;
    }
    return z;
}

#ifdef NON_MATCHING
/* A layer drawn: the scene told first (its fifteenth virtual, with the
 * layer's second word); fixed (1), its four tiles' images 5 by 3 times each
 * around the scroll, each tile then its texture page's mode; fading (2), a
 * grid of four-colour quads, 2 by 2 cells each, over the screen.
 * Parked, 272 off, 114 aligned since group X1 (ADD_PRIM61 a plain block
 * rather than a `do`: 135; the last step's `do` dropped: 124; gOt read as
 * a table, gOtArr61[0]: 119; nx a short: 114). Before, 255 off (145 aligned, from 176 with a greedy tools/sweep.py pass:
 * four do { } while (0), two stores after their links): registers and
 * scheduling throughout. Its constants are
 * hoisted into saved registers (the chunk's -fmove-all-movables), the
 * stack words are spilled pseudos reloaded through $s4 (w is one variable
 * for both kinds: its slot is shared), and the entry index for the tiles
 * comes from an inline function, its 1 not folded into the test as the
 * macro's was. Left: the constants and the tile pointer in other saved
 * registers, the colour's code ORed with the blue rather than the green,
 * and the fading kind's quads scheduled differently. */
// Group X2: p declared in each case that uses it (114 -> 108 aligned).
// Group D21 (108 -> 104 aligned): the fixed kind's two links through plain gOt (the original's
// lui/lw at each, where the table's address is hoisted), and the tile read as the layer's
// tiles[i]: loop.c then strength-reduces it into a pointer set after the hoisted constants, as
// the original's addiu $s2 is. Left: the hoisted constants and oy in other registers (pinning
// them, or a case-local oy, is worse: 116-163).
// Group D32 (104 -> 101 aligned, 285 -> 196 off): the colour word's high byte and code in locals
// of each arm (b2, c), so the code is ORed with the green, as the original's, and the arms' tails
// cross-jump from the OR on; the size word stored before the link.
// Group D39 (101 -> 86 aligned): the fading grid's row offset written y * h2 in py, not a stepped
// oy. The inner loop hoists the product, and the outer loop then strength-reduces it into a giv
// and makes the hoisted value its copy: the original's oy in $s7 and its per-row copy on the stack
// (sw $s7, 0x18($sp) at the inner loop's entry). x2 computed after the first link, and four do
// { } while (0)s and two stores moved (a greedy tools/sweep.py pass) for the quads' schedule.
// Left: nx spilled where the original keeps it in $fp (the copy outranks it, 1124 to 1111), and
// gOt's address hoisted into $s7 (plain gOt at each link, as the original's lui/lw, makes reload
// spill the giv instead of w: 124).
// Group D79 (86 -> 82 aligned): the scene's virtual pinned to $v0, as the original's.
void func_8008C884(Zone61 *z) {
    int i;
    int x, y;
    int w;
    int ox, oy;

    if (z->m_00 == 0) {
        return;
    }
    {
        // A workaround (group D79): the virtual pinned to the original's $v0; free, the
        // vtable took $v0 and the function $v1 (86 to 82 aligned)
        register void (*fn)(void *, int) asm("$2") =
            (void (*)(void *, int))gDisplay->m_vt[14].m_func;

        fn((u8 *)gDisplay + gDisplay->m_vt[14].m_delta, *(int *)z->m_04);
    }
    switch (z->m_00) {
    case 1: {
        u32 *p;

        if (!z->m_60 || !z->m_64 || !z->m_68 || !z->m_6C) {
            break;
        }
        for (i = 0; i < 4; i++) {
            Tile61 *t = ((Tile61 **)&z->m_60)[i];
            u32 wh;

            ox = (i % 2) << 6;
            do {
                oy = (i / 2) << 6;
            } while (0);
            w = t->m_04 - t->m_00 + 1;
            wh = (w & 0xFFFF) | (w << 16);
            for (y = 0; y < 6; y += 2) {
                for (x = 0; x < 10; x += 2) {
                    int px = z->m_10 + (x - 2) * 64 + ox;
                    int py = z->m_14 + (y - 2) * 64 + oy;

                    p = (u32 *)gPacketNext;
                    do {
                        p[0] = 0x04000000;
                    } while (0);
                    if (*(int *)z->m_5C & 4) {
                        u32 b2 = z->m_20[2] << 16;
                        u32 c = (z->m_20[1] << 8) | 0x66000000;

                        p[1] = b2 | c | z->m_20[0];
                    } else {
                        u32 b2 = z->m_20[2] << 16;
                        u32 c = (z->m_20[1] << 8) | 0x64000000;

                        p[1] = b2 | c | z->m_20[0];
                    }
                    p[2] = (px & 0xFFFF) | (py << 16);
                    p[3] = *(u16 *)&t->m_00 | (t->m_02 << 16);
                    p[4] = wh;
                    ADD_PRIM61(gOt + OtZ61(1), gPacketNext);
                    gPacketNext += 0x14;
                }
            }
            t->m_06 &= ~0x60;
            t->m_06 |= (*(u16 *)z->m_5C & 3) << 5;
            p = (u32 *)gPacketNext;
            p[0] = 0x01000000;
            p[1] = (t->m_06 & 0x1FF) | 0xE1000200;
            ADD_PRIM61(gOt + OtZ61(1), gPacketNext);
            gPacketNext += 8;
        }
        break;
    }
    case 2: {
        u32 *p;
        int w2, ch, h2, ny;
        s16 nx;

        w = z->m_18;
        w2 = w * 2;
        nx = 0x200 / w2 + 1;
        ch = z->m_1C * 10 >> 4;
        h2 = z->m_1C * 20 / 16;
        ny = 0x100 / h2 + 2;
        for (y = 0; y < ny; y++) {
            ox = 0;
            for (x = 0; x < nx; x++) {
                int px = z->m_10 - w2 + ox;
                int py = z->m_14 - h2 + y * h2;
                u32 x0 = px & 0xFFFF;
                u32 y0 = py << 16;
                u32 x1 = (px + w) & 0xFFFF;
                u32 y1 = (py + ch) << 16;
                u32 x2;
                u32 y2 = (py + h2);
                y2 <<= 16;

                p = (u32 *)gPacketNext;
                p[0] = 0x05000000;
                p[1] = z->m_24[0].w | 0x28000000;
                p[2] = x0 | y0;
                p[3] = x1 | y0;
                do {
                    p[4] = x0 | y1;
                } while (0);
                p[5] = x1 | y1;
                ADD_PRIM61(gOtArr61[0] + 1, gPacketNext);
                gPacketNext += 0x18;
                x2 = (px + w2) & 0xFFFF;
                p = (u32 *)gPacketNext;
                p[0] = 0x05000000;
                p[1] = z->m_24[1].w | 0x28000000;
                p[2] = x1 | y0;
                p[3] = x2 | y0;
                ADD_PRIM61(gOtArr61[0] + 1, gPacketNext);
                do {
                    p[4] = x1 | y1;
                } while (0);
                p[5] = x2 | y1;
                gPacketNext += 0x18;
                p = (u32 *)gPacketNext;
                do {
                    p[0] = 0x05000000;
                } while (0);
                do {
                    p[1] = z->m_24[2].w | 0x28000000;
                } while (0);
                do {
                    p[2] = x0 | y1;
                } while (0);
                p[3] = x1 | y1;
                p[4] = x0 | y2;
                p[5] = x1 | y2;
                ADD_PRIM61(gOtArr61[0] + 1, gPacketNext);
                gPacketNext += 0x18;
                p = (u32 *)gPacketNext;
                p[0] = 0x05000000;
                p[1] = z->m_24[3].w | 0x28000000;
                p[2] = x1 | y1;
                p[4] = x1 | y2;
                p[5] = x2 | y2;
                p[3] = x2 | y1;
                ADD_PRIM61(gOtArr61[0] + 1, gPacketNext);
                gPacketNext += 0x18;
                ox += w2;
            }
        }
        break;
    }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_61b", func_8008C884);
#endif

/* A frame: the colours faded, the scroll moved and wrapped. */
void func_8008CE34(Zone61 *z) {
    int w;
    int h;
    int s;

    if (z->m_00 == 0) {
        return;
    }
    if (z->m_00 == 1) {
        if (!z->m_60 || !z->m_64 || !z->m_68 || !z->m_6C) {
            return;
        }
        w = 0x80;
        h = 0x80;
    } else {
        func_8008CF58(z);
        w = z->m_18 * 2;
        h = z->m_1C * 20 / 16;
    }
    s = 16 / (gTimerFps / 60);
    z->m_10 += z->m_08 << s;
    z->m_14 += z->m_0C << s;
    z->m_10 &= w - 1;
    z->m_14 %= h;
}

/* The colours faded from one set to the other. */
void func_8008CF58(Zone61 *z) {
    int i;
    int f;

    if ((z->m_58 >> 16) < z->m_54) {
        f = z->m_58 / z->m_54;
        for (i = 0; i < 4; i++) {
            z->m_24[i].c[0] = z->m_34[i].c[0] + ((z->m_44[i].c[0] - z->m_34[i].c[0]) * f >> 16);
            z->m_24[i].c[1] = z->m_34[i].c[1] + ((z->m_44[i].c[1] - z->m_34[i].c[1]) * f >> 16);
            z->m_24[i].c[2] = z->m_34[i].c[2] + ((z->m_44[i].c[2] - z->m_34[i].c[2]) * f >> 16);
        }
        z->m_58 += gTimerElapsed << 16;
    }
}

Rect61 *func_8008D05C(Rect61 *r, int a, int *b, u16 x, u16 y, u16 w, u16 h) {
    r->m_08 = *b;
    r->m_18 = a;
    func_8008D0A4(r, x, y, w, h);
    return r;
}

void func_8008D0A4(Rect61 *r, u16 x, u16 y, u16 w, u16 h) {
    r->m_00 = x;
    r->m_02 = y;
    r->m_04 = w;
    r->m_06 = h;
    r->m_18 |= 0x18000000;
}

void func_8008D0CC(Six61 *d, Six61 *s, int n) {
    for (; n != 0; n--) {
        int w = s->m_00;
        u16 h = s->m_04;

        d->m_00 = w;
        d->m_04 = h;
        d++;
        s++;
    }
}

void func_8008D0FC(Six61 *d, int n) {
    for (; n != 0; n--) {
        d->m_00 = 0;
        d->m_04 = 0;
        d++;
    }
}

void func_8008D120(int *d, int *s, int n) {
    for (; n != 0; n--) {
        *d++ = *s++;
    }
}

void func_8008D148(int *d, int n) {
    for (; n != 0; n--) {
        *d++ = 0;
    }
}
