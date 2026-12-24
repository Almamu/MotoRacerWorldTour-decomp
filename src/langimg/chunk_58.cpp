#include "common.h"
#include "psyq.h"
#include "langimg/ui.h"
#include "gte.h"
#include "mulshift.h"

// Four shorts (2-byte aligned: copied with lwl/lwr)
struct SVec58 {
    short x;
    short y;
    short z;
    short pad;
};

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
struct Cam58 {
    short m_00;
    short m_02;
    u8 m_04[4];
    short m_08;
    short m_0A;
    SVec58 m_0C; // where it is
    SVec58 m_14; // where it looks
    SVec58 m_1C; // from
    SVec58 m_24; // to
    u8 m_2C[0x14];
    SVec58 m_40; // from
    SVec58 m_48; // to
    int m_50;    // when it started
    int m_54;    // how long it takes
    short m_58;  // how far along, in 4096ths
};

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
// The race (chunk_36's Own36) and a bike (chunk_36's Bike36)
struct Vec58 {
    long vx, vy, vz;
};
struct Body58 {
    u8 m_00[0x64];
    Vec58 m_64; // its position
};
struct Bike58 {
    u32 m_00; // bit 6: in the race; bits 1-5: its kind
    u8 m_04[0x2C];
    Body58 *m_30;
    u8 m_34[0x2EC];
    s8 m_320;
    u8 m_321[0x247];
};
struct Hold58 {
    u8 m_00[0x52C];
    int m_52C; // the race's state
};
struct Run58 {
    u8 m_00[0x10];
    Hold58 *m_10;
    u8 m_14[0x2C];
    int m_40[5]; // the bikes' places
    u8 m_54[0x294];
    Bike58 m_2E8[5];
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
struct Own58 {
    u8 m_00[0x378];
    Run58 *m_378;
    u8 m_37C[0xF4];
    s8 m_470[2];
};
struct Gfx58 {
    u8 m_00[0x58];
    int m_58;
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

struct Ent58 {
    int m_00;
    u8 m_04[0xC];
};

extern Cfg58 D_800CC030;
extern short D_800C8BAC; // the steps' lengths
// The same read as an array element (func_80085888): a struct or array
// access may alias the stores into c, so its load stays between them as the
// original's does; a scalar's moves above them. Declared with 2 bytes it's
// still reached through $gp.
extern short D_800C8BACa[1] asm("D_800C8BAC");
extern Own58 *D_800C5E14;
extern Gfx58 *D_800C886C;
extern "C" int func_8006CA84(int id, int a);
extern int D_800CBD30;
extern int D_800CBD34;
extern int D_800CBD3C;
extern int D_800CBD44;
extern int D_800CBCE0;
extern int D_800C8A7C;
extern int D_800CBD68; // five Ent58s, declared small: its address is one `la`
extern int D_800D60EC;

extern "C" {
void func_80019F0C(void *r, void *def);
void func_80085258(void);
void func_80085888(Set58 *c, int b);
void func_80086350(Cam58 *c, SVec58 *v);
void func_800863CC(Cam58 *c, SVec58 *v, int a);
void func_80086424(Cam58 *c);
void func_800869E4(void);
int func_80086A38(Buf58 *b, int i);
void func_80086A50(Pt58 *c, int a, int b);
Buf58 *func_80086E68(Buf58 *b);
void func_80086E7C(Buf58 *b, int f);
void func_80086EC0(Buf58 *b);
void func_80086F14(Buf58 *b, void *p, int n);
void func_80086F20(Buf58 *b, int n);
}

void func_80085258(void) {
    int i = 5;
    Ent58 *e = (Ent58 *)&D_800CBD68;

    for (; i != 0; i--) {
        e->m_00 |= 0xF0;
        e++;
    }
}

#ifdef NON_MATCHING
// Registers (212 off of 385, two instructions longer): the original keeps the
// address of the vector on the stack and the kind's mask (-16) in $t2, saved
// around the calls, and the other masks and pointers in other saved
// registers; ours spill the second matrix's address instead.
// A marker on the map's edge (chunk_57's Mark57): its kind, where it is, its
// distance and the next in the list
struct Mark58 {
    u32 kind : 4;
    u32 who : 4;
    u32 place : 4;
    int x : 10;
    int y : 10;
    int m_04;
    u32 m_08;
    Mark58 *m_0C;
};
// A body: its matrix
struct Body58b {
    u8 m_00[0x34];
    MATRIX *m_34;
};
// A camera's projection
struct Proj58 {
    u8 m_00[0x14];
    int m_14;
    u8 m_18[4];
    int m_1C;
    u8 m_20[0x20];
    int m_40; // the height's scale
};
struct View58 {
    u8 m_00[0x40];
    MATRIX m_40;
    u8 m_60[0x98];
    Vec58 m_F8; // its position
    u8 m_104[0x38];
    Proj58 *m_13C;
};
struct Scr58b {
    u8 m_00[0x18];
    int m_18; // the screen's bounds
    int m_1C;
    int m_20;
    int m_24;
};
extern "C" {
extern int D_800C8B58[]; // the distances' shifts
extern int D_800C8B74[];
extern int D_800C8B90[];
Vec58 *func_80099834(Vec58 *v, Vec58 *a);
Vec58 *func_80099D48(Vec58 *v, int k);
Mark58 *func_80085284(Mark58 *m, View58 *c, Body58b **bodies, int s);
}

#define GTE_SET_LIGHT_VA(m) \
    __asm__ volatile("lw $3, 0(%0)\n\tlw $4, 4(%0)\n\t" \
                     "ctc2 $3, $8\n\tctc2 $4, $9\n\t" \
                     "lw $3, 8(%0)\n\tlw $4, 12(%0)\n\tctc2 $3, $10\n\t" \
                     "lw $3, 16(%0)\n\tctc2 $4, $11\n\tctc2 $3, $12" \
                     : \
                     : "r"(m) \
                     : "$3", "$4")
#define GTE_SET_ROT_V58(m) \
    __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                     "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                     "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t" \
                     "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                     : \
                     : "r"(m) \
                     : "$2", "$3")
// The light matrix times vector 1, plus the back colour
#define GTE_MVMVA_LV1BK() __asm__ volatile("nop\n\tnop\n\t.word 0x4A4AA012")

// A matrix's second row scaled by the projection's height scale
static inline void ScaleY58(MATRIX *m, Proj58 *p) {
    m->m[1][0] = MULSHIFT((int)m->m[1][0], p->m_40, 12);
    m->m[1][1] = MULSHIFT((int)m->m[1][1], p->m_40, 12);
    m->m[1][2] = MULSHIFT((int)m->m[1][2], p->m_40, 12);
    m->t[1] = MULSHIFT(m->t[1], p->m_40, 12);
}

// A matrix's translation copied, all three read first
static inline void VecCopyT58(Vec58 *d, MATRIX *m) {
    int x = m->t[0];
    int y = m->t[1];
    int z = m->t[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The bodies' markers on the map's edge, sorted by distance: each body's
 * position projected through the camera, clamped to the screen's bounds. */
Mark58 *func_80085284(Mark58 *m, View58 *c, Body58b **bodies, int s) {
    Mark58 *list = 0;
    Body58b *b = *bodies++;
    int lim = 1 << D_800C8B58[s];
    MATRIX r;
    MATRIX r2;
    Vec58 v;
    Proj58 *p;
    int x0, x1, y0, y1;
    int a, e;
    int d;
    int sxy, flag;
    int x, y;
    int dx, dy, dz;
    Mark58 *q, *prev;

    GTE_MTC2(D_800C8B74[s], 2);
    GTE_MTC2(0, 3);
    GTE_CTC2(0, 13);
    GTE_CTC2(D_800C8B90[s], 14);
    GTE_CTC2(0, 15);
    GTE_CTC2(0, 5);
    GTE_CTC2(0, 6);
    GTE_CTC2(0, 7);
    p = c->m_13C;
    a = (p->m_1C << 16) / (p->m_14 * 0x1800);
    e = (p->m_1C << 16) / (p->m_14 * 0x2000);
    GTE_CTC2(a, 29);
    GTE_CTC2(e, 30);
    r = c->m_40;
    ScaleY58(&r, p);
    r2 = r;
    r2.m[2][0] = -r2.m[2][0];
    r2.m[2][1] = -r2.m[2][1];
    r2.m[2][2] = -r2.m[2][2];
    x0 = ((Scr58b *)D_800C8D90)->m_18;
    x1 = ((Scr58b *)D_800C8D90)->m_1C;
    y0 = ((Scr58b *)D_800C8D90)->m_20;
    y1 = ((Scr58b *)D_800C8D90)->m_24;
    do {
        if (b->m_34) {
            VecCopyT58(&v, b->m_34);
            func_80099834(&v, &c->m_F8);
            func_80099D48(&v, 5);
            dx = v.vx;
            dy = v.vy;
            dz = v.vz;
            GTE_SET_IR(dx >> 4, dy >> 4, dz >> 4);
            GTE_SQR0();
            {
                int sx, sy, sz;

                GTE_GET_MAC(sx, sy, sz);
                d = sx + sy + sz;
            }
            m->m_04 = d;
            if (d < lim) {
                GTE_SET_LIGHT_VA(b->m_34);
                GTE_MVMVA_LV1BK();
                GTE_SET_ROT_V58(&r);
                {
                    int ix, iy, iz;

                    GTE_MFC2(iy, 10);
                    GTE_MFC2(ix, 9);
                    GTE_MFC2(iz, 11);
                    ix += dx;
                    iy += dy;
                    iz += dz;
                    GTE_SET_V0((iy << 16) + (ix & 0xFFFF), iz);
                }
                GTE_RTPS();
                GTE_MFC2(sxy, 14);
                GTE_CFC2(flag, 31);
                if (flag < 0) {
                    if (flag & 0x40000) {
                        GTE_SET_ROT_V58(&r2);
                        GTE_RTPS();
                        GTE_MFC2(sxy, 14);
                    }
                    GTE_CFC2(flag, 31);
                    m->kind = 3;
                }
                x = (short)sxy;
                y = sxy >> 16;
                if (x < x0 + 15) {
                    m->kind = 1;
                    m->x = x0 + 15;
                } else if (x > x1 - 15) {
                    m->x = x1 - 15;
                    m->kind = 2;
                } else {
                    m->x = x;
                }
                if (y > y1 - 15) {
                    m->kind = 3;
                } else if (y < y0 + 15) {
                    do {
                        m->y = y0 + 15;
                    } while (0);
                } else {
                    m->y = y;
                }
                if (!list) {
                    list = m;
                } else if (d < list->m_04) {
                    m->m_0C = list;
                    list = m;
                } else {
                    q = list;
                    do {
                        prev = q;
                        q = prev->m_0C;
                    } while (q && q->m_04 < d);
                    m->m_0C = q;
                    prev->m_0C = m;
                }
            }
        }
        b = *bodies++;
        m++;
    } while (b);
    return list;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_58", func_80085284);
#endif

/* The lamps cleared: their three images, the size, the first step. */
void func_80085888(Set58 *c, int b) {
    memset(c, 0, sizeof(Set58));
    c->m_0C = D_800CC030.m_27C;
    c->m_10 = D_800CC030.m_280;
    c->m_14 = D_800CC030.m_284;
    c->m_08 = 150;
    c->m_0A = 50;
    c->m_30 = D_800C8BACa[0];
    c->m_2C = b;
    c->m_24 = 0;
}

/* The start's lights stepped at time now: their lamps lit one by one, then the
 * go; their size grows and shrinks. */
// The sizes as an else-if chain, each arm storing both (one else storing a
// size and the 50 either put the 50 in $v0 or had its store cross-jumped
// with the first arm's). The step's length read through a pointer to it
// (indexing the table put its address in $a0 and the length in $v1, the
// other way round). Cases 0 and 10 each store the size (cross-jumping merges
// the two), case 10's 0x1000 put in v first: with one shared tail (a goto)
// v is global and the 0x1000 gets a register of its own.
extern "C" void func_80085900(Set58 *c, int now) {
    Own58 *o = D_800C5E14;
    Bike58 *b = 0;
    int k = o->m_470[0];
    Run58 *r = o->m_378;
    int t, v;
    int a, n;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    if (D_800C886C->m_58 == 2) {
        c->m_00 = 0x80;
        c->m_02 = 0x80;
    } else if (!b->m_320) {
        c->m_00 = 0x100;
        c->m_02 = 50;
    } else {
        c->m_00 = 0x80;
        c->m_02 = 50;
    }
    if (c->m_28 == 0x1000) {
        c->m_2C = now;
        if (++c->m_24 >= 12) {
            c->m_24 = 11;
        }
        {
            short *q = &D_800C8BAC + c->m_24;

            c->m_30 = *q;
        }
    }
    t = ((now - c->m_2C) << 12) / c->m_30;
    c->m_28 = t;
    {
        int lim;

        if (t >= 0) {
            lim = 0x1000;
            if (t <= 0x1000) {
                lim = t;
            }
        } else {
            lim = 0;
        }
        c->m_28 = lim;
    }
    a = -1;
    n = -1;
    switch (c->m_24) {
    case 0:
        c->m_1E[0] = 0xFF;
        c->m_1E[1] = 0xFF;
        c->m_1E[2] = 0xFF;
        c->m_1E[3] = 0xFF;
        c->m_1E[4] = 0xFF;
        c->m_1E[5] = 0xFF;
        c->m_18[0] = 0;
        c->m_18[1] = 0;
        c->m_18[2] = 0;
        c->m_18[3] = 0;
        c->m_18[4] = 0;
        c->m_18[5] = 0;
        v = c->m_28;
        c->m_08 = (u32)(v * 75) >> 11;
        c->m_0A = (u32)(v * 25) >> 11;
        break;
    case 2:
        c->m_18[0] = 1;
        c->m_1E[0] = c->m_28 * 255 >> 12;
        if (!c->m_28) {
            a = 0x42;
            n = 0x25;
        }
        break;
    case 4:
        c->m_18[1] = 1;
        c->m_1E[1] = c->m_28 * 255 >> 12;
        if (!c->m_28) {
            a = 0x42;
            n = 0x26;
        }
        break;
    case 6:
        c->m_18[2] = 1;
        c->m_1E[2] = c->m_28 * 255 >> 12;
        if (!c->m_28) {
            a = 0x42;
            n = 0x27;
        }
        break;
    case 8:
        c->m_18[5] = c->m_18[4] = c->m_18[3] = 2;
        {
            int l = c->m_28 * 255 >> 12;

            c->m_1E[0] = c->m_1E[1] = c->m_1E[2] = ~l;
            c->m_1E[3] = c->m_1E[4] = c->m_1E[5] = l;
        }
        if (!c->m_28) {
            a = 0x43;
            n = 0x28;
        }
        break;
    case 10:
        v = 0x1000;
        v -= c->m_28;
        c->m_08 = (u32)(v * 75) >> 11;
        c->m_0A = (u32)(v * 25) >> 11;
        break;
    }
    func_8006CA84(a, 127);
    func_8006CA84(n, 127);
    c->m_04 = c->m_00 - c->m_08 / 2;
    c->m_06 = c->m_02 - c->m_0A / 2;
}

extern s8 D_800B8868;    // the buffer drawn into
extern u8 D_800C885C;    // the image's mode
extern u8 D_800C885D;    // and level
extern u32 D_800C8BC4[]; // colours
struct Opts58 {
    u8 m_00[0x16A0];
    int m_16A0;
};
extern Opts58 *D_800BC884;
extern "C" {
void func_8009574C(UiScreen *s, RECT *r);
int func_80077BE4(int img, int a, int x, int y); // returns int (chunk_51)
void func_80085C28(Set58 *o);
}

// A draw area packet for a rectangle, in the buffer being drawn
#define SET_AREA58(p, x, y, w, h) \
    do { \
        int bank; \
\
        (p)[0] = 0x02000000; \
        bank = D_800B8868 << 8; \
        (p)[1] = 0xE3000000 | ((x) & 0x3FF) | ((((y) + bank) & 0x3FF) << 10); \
        (p)[2] = 0xE4000000 | (((x) + (w)) & 0x3FF) | ((((y) + (h) + bank) & 0x3FF) << 10); \
    } while (0)

#ifdef NON_MATCHING
// The start lights' packets and sprites in the original's order and shape, the constants in its saved registers; left: the original reloads the packet pointer before each link (GCC keeps it in a register, not treating the packets' stores as aliasing it), the draw areas' two words or'ed in another order, and the images' base and 5 in swapped saved registers (424 off, 196 with stack offsets and branch targets left out).
void func_80085C28(Set58 *o) {
    if (o->m_24 != 11) {
        RECT r;
        u_long *p;
        int *img;

        func_8009574C(D_800C8D90, &r);
        do {
            r.w--;
        } while (0);
        r.h--;
        p = (u_long *)D_800C8C70;
        SET_AREA58(p, r.x, r.y, r.w, r.h);
        ADD_PRIM(D_800CBDC0 + 1, p);
        D_800C885C = 5;
        D_800C8C70 = (u8 *)(p + 3);
        img = &o->m_0C;
        D_800C885D = o->m_1E[3];
        func_80077BE4(img[o->m_18[3]], 0x10, o->m_00 - 0x20, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[4];
        func_80077BE4(img[o->m_18[4]], 0x10, o->m_00, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[5];
        func_80077BE4(img[o->m_18[5]], 0x10, o->m_00 + 0x20, o->m_02 - 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[3];
        func_80077BE4(o->m_0C, 0x10, o->m_00 - 0x20, o->m_02 - 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[4];
        func_80077BE4(o->m_0C, 0x10, o->m_00, o->m_02 - 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[5];
        func_80077BE4(o->m_0C, 0x10, o->m_00 + 0x20, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[0];
        func_80077BE4(img[o->m_18[0]], 0x210, o->m_00 - 0x20, o->m_02 + 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[1];
        func_80077BE4(img[o->m_18[1]], 0x210, o->m_00, o->m_02 + 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[2];
        func_80077BE4(img[o->m_18[2]], 0x210, o->m_00 + 0x20, o->m_02 + 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[0];
        func_80077BE4(o->m_0C, 0x210, o->m_00 - 0x20, o->m_02 + 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[1];
        func_80077BE4(o->m_0C, 0x210, o->m_00, o->m_02 + 1);
        D_800C885C = 0;
        D_800C885D = 0xFF - o->m_1E[2];
        func_80077BE4(o->m_0C, 0x210, o->m_00 + 0x20, o->m_02 + 1);

        // A grey bar over the lights
        {
            int x = o->m_04;
            int w = o->m_08;
            int y = o->m_02;
            u_long a, b, c, d;

            a = ((x + 1) & 0xFFFF) | ((y - 20) << 16);
            b = ((x + w - 1) & 0xFFFF) | ((y - 20) << 16);
            c = ((x + 1) & 0xFFFF) | ((y - 16) << 16);
            d = ((x + w - 1) & 0xFFFF) | ((y - 16) << 16);
            p = (u_long *)D_800C8C70;
            p[0] = 0x05000000;
            p[1] = 0x28404040;
            p[2] = a;
            p[3] = b;
            p[4] = c;
            do {
                p[5] = d;
            } while (0);
        }
        ADD_PRIM(D_800CBDC0 + 1, D_800C8C70);

        // The box's outline: three sides as a polyline, then the fourth
        {
            u_long *q;

            p = (u_long *)D_800C8C70;
            do {
                q = p + 6;
            } while (0);
            D_800C8C70 = (u8 *)q;
            p[6] = 0x06000000;
            q[6] = 0x55555555;
            q[1] = 0x4CFFFFFF;
            q[2] = (u16)o->m_04 | (o->m_06 << 16);
            q[3] = ((o->m_04 + o->m_08) & 0xFFFF) | (o->m_06 << 16);
            q[4] = ((o->m_04 + o->m_08) & 0xFFFF) | ((o->m_06 + o->m_0A) << 16);
            q[5] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
        }
        ADD_PRIM(D_800CBDC0 + 1, D_800C8C70);
        {
            u_long *q;

            p = (u_long *)D_800C8C70;
            q = p + 7;
            D_800C8C70 = (u8 *)q;
            p[7] = 0x03000000;
            q[1] = 0x40FFFFFF;
            q[2] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
            q[3] = (u16)o->m_04 | (o->m_06 << 16);
        }
        ADD_PRIM(D_800CBDC0 + 1, D_800C8C70);

        // The box, in the player's colour
        p = (u_long *)D_800C8C70;
        p[4] = 0x05000000;
        p += 4;
        D_800C8C70 = (u8 *)p;
        p[1] = D_800C8BC4[D_800BC884->m_16A0] | 0x28000000;
        p[2] = (u16)o->m_04 | (o->m_06 << 16);
        p[3] = ((o->m_04 + o->m_08) & 0xFFFF) | (o->m_06 << 16);
        p[4] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
        p[5] = ((o->m_04 + o->m_08) & 0xFFFF) | ((o->m_06 + o->m_0A) << 16);
        ADD_PRIM(D_800CBDC0 + 1, D_800C8C70);

        // Drawing kept to the box
        {
            u_long *q;

            p = (u_long *)D_800C8C70;
            q = p + 6;
            p[6] = 0x02000000;
            D_800C8C70 = (u8 *)q;
            SET_AREA58(q, o->m_04, o->m_06, o->m_08, o->m_0A);
            ADD_PRIM(D_800CBDC0 + 1, q);
            do {
                D_800C8C70 = (u8 *)(q + 3);
            } while (0);
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_58", func_80085C28);
#endif

void func_80086350(Cam58 *c, SVec58 *v) {
    c->m_40 = *v;
    c->m_0C = *v;
    c->m_48 = *v;
    c->m_58 = 0x1000;
}

void func_800863CC(Cam58 *c, SVec58 *v, int a) {
    c->m_40 = c->m_0C;
    c->m_48 = *v;
    c->m_50 = D_800D60EC;
    c->m_54 = a;
    c->m_58 = 0;
}

#ifdef NON_MATCHING
// Registers: the fraction in $a1 (the original's $a2) and everything after
// one register over (45 off aligned)
/* The camera moved along: both pairs interpolated by the time elapsed. */
void func_80086424(Cam58 *c) {
    int t = D_800D60EC - c->m_50;
    int n;
    int r = 0;
    int f;
    int d0, d1, d2, d3, d4, d5, d6, d7;

    if (t >= 0) {
        n = c->m_54;
        if (n < t) {
            r = n;
        } else {
            r = t;
        }
    } else {
        n = c->m_54;
    }
    f = (r << 12) / n;
    do {
        d0 = (c->m_48.x - c->m_40.x) * (short)f;
    } while (0);
    d1 = (c->m_48.y - c->m_40.y) * (short)f;
    d2 = (c->m_48.z - c->m_40.z) * (short)f;
    d3 = (c->m_48.pad - c->m_40.pad) * (short)f;
    d4 = (c->m_24.x - c->m_1C.x) * (short)f;
    d5 = (c->m_24.y - c->m_1C.y) * (short)f;
    d6 = (c->m_24.z - c->m_1C.z) * (short)f;
    d7 = (c->m_24.pad - c->m_1C.pad) * (short)f;
    c->m_58 = f;
    c->m_0C.x = c->m_40.x + (d0 >> 12);
    c->m_0C.y = c->m_40.y + (d1 >> 12);
    c->m_0C.z = c->m_40.z + (d2 >> 12);
    c->m_0C.pad = c->m_40.pad + (d3 >> 12);
    c->m_14.x = c->m_1C.x + (d4 >> 12);
    c->m_14.y = c->m_1C.y + (d5 >> 12);
    c->m_14.z = c->m_1C.z + (d6 >> 12);
    c->m_14.pad = c->m_1C.pad + (d7 >> 12);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_58", func_80086424);
#endif

// A model's faces (0x1C bytes): their points' indices, colour and flags
struct Face58 {
    u32 m_00; // points 0 and 1
    u32 m_04; // points 2 and 3
    u32 m_08; // the colour
    u8 m_0C[0xC];
    u32 m_18; // bits 27-28: 2 for a triangle; bit 4: semi-transparent
};
struct Mesh58 {
    short m_00; // the faces
    short m_02;
    short m_04; // the points
    u8 m_06[0x12];
    SVECTOR *m_18;
    Face58 *m_1C;
};
struct Model58 {
    u8 m_00[4];
    Mesh58 *m_04;
};
// A flat model shown on the screen, and its two lines of text (0x5C bytes,
// chunk_32's Cam32)
struct Pic58 {
    Model58 *m_00;
    short m_04, m_06; // the model's centre
    short m_08, m_0A; // its size
    short m_0C, m_0E; // where it goes
    short m_10, m_12; // and its size there
    short m_14, m_16; // the first line's place
    short m_18, m_1A; // the second's
    u8 m_1C[0x10];
    int m_2C;          // added to the second's x
    char *m_30, *m_34; // the lines
    void *m_38, *m_3C; // their fonts
    u8 m_40[0x1A];
    short m_5A;
};
struct Scr58 {
    u8 m_00[0x18];
    int m_18; // the screen's origin
    int m_1C;
    int m_20;
};
extern int D_800C89D0;
extern u8 D_800C89D4, D_800C89D5;
extern int D_800C89D8;
extern "C" {
void func_80080F8C(void);
void func_80080040(void *font, char *text, int x, int y, int f);
}

static inline void Ident58(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = 0;
    m->m[0][2] = 0;
    m->m[1][0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][2] = 0;
    m->m[2][0] = 0;
    m->m[2][1] = 0;
    m->m[2][2] = 0x1000;
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

#define GTE_RTV0TR58() __asm__ volatile("nop\n\tnop\n\t.word 0x4A480012")

#ifdef NON_MATCHING
/* A model drawn flat, scaled to its box on the screen: its points turned
 * into the scratchpad, its faces into flat triangles and quads, then its
 * two lines of text. Parked, 106 off (93 aligned), registers (each arm's
 * depth its own variable, as the original's $v0 and $v1): in the faces' loop the
 * ordering table should take $s0 and its length $t7 (GCC gives the length
 * $s0 and the table $t2, and the scratchpad's base $t6 for $t0), and
 * before it the second scale and its product other registers. The products
 * and the screen's origin are read before the matrix is filled (GCC can't
 * move the reads of o past its stores), the translation computed before
 * the rotation's moves. */
extern "C" void func_800865B4(Pic58 *o) {
    int sx = (o->m_10 << 12) / o->m_08;
    int sy = (o->m_12 << 12) / o->m_0A;
    int ox = sx * o->m_04;
    int oy = sy * o->m_06;
    int bx = ((Scr58 *)D_800C8D90)->m_18;
    Mesh58 *s = o->m_00->m_04;
    int by = ((Scr58 *)D_800C8D90)->m_20;
    MATRIX m;
    int x, y, tx, ty;

    Ident58(&m);
    m.m[2][2] = 0;
    x = o->m_0C + bx;
    y = o->m_0E + by;
    do {
        m.m[0][0] = sx;
    } while (0);
    tx = x - (ox >> 12);
    m.m[1][1] = sy;
    ty = y - (oy >> 12);
    GTE_SET_ROT_VA(&m);
    GTE_SET_TRANS(tx, ty, 0);
    {
        SVECTOR *v = s->m_18;
        u32 *d = (u32 *)0x1F800000;
        int n = s->m_04;

        do {
            int mx, my;

            GTE_LWC2(0, 0, v);
            GTE_LWC2(1, 4, v);
            GTE_RTV0TR58();
            GTE_MFC2(mx, 25);
            GTE_MFC2(my, 26);
            v++;
            *d++ = (my << 16) + (mx & 0xFFFF);
        } while (--n);
    }
    {
        u32 *sp = (u32 *)0x1F800000;
        u_long *ot = D_800CBDC0;
        u_long *p = (u_long *)D_800C8C70;
        Face58 *f = s->m_1C;
        int n = s->m_00;
        int len = D_800CBDC4->len;

        do {
            u32 fl = f->m_18;
            u32 a = f->m_00;
            u32 b = f->m_04;
            int t = (fl >> 3) & 2;

            if ((fl & 0x18000000) == 0x10000000) {
                p[0] = 0x4000000;
                p[1] = f->m_08;
                ((u8 *)p)[7] = t | 0x20;
                p[2] = sp[a & 0xFFFF];
                p[3] = sp[a >> 16];
                p[4] = sp[b & 0xFFFF];
                int z = 0 < len - 5 ? 0 : len - 6;
                ADD_PRIM(ot + z, p);
                p += 5;
            } else {
                p[0] = 0x5000000;
                p[1] = f->m_08;
                ((u8 *)p)[7] = t | 0x28;
                p[2] = sp[a & 0xFFFF];
                p[3] = sp[a >> 16];
                p[5] = sp[b & 0xFFFF];
                p[4] = sp[b >> 16];
                int z = 0 < len - 5 ? 0 : len - 6;
                ADD_PRIM(ot + z, p);
                p += 6;
            }
            f++;
        } while (--n);
        do {
            p[0] = 0x1000000;
        } while (0);
        ADD_PRIM(ot, p);
        do {
            p[1] = 0xE1000200;
        } while (0);
        p += 2;
        D_800C8C70 = (u8 *)p;
    }
    x = o->m_14 + ((Scr58 *)D_800C8D90)->m_18;
    y = o->m_16 + ((Scr58 *)D_800C8D90)->m_20;
    if (D_800C89D4 != 8 || D_800C89D5 != 0) {
        D_800C89D4 = 8;
        D_800C89D5 = 0;
        func_80080F8C();
    }
    if (D_800C89D8 != 0x808080) {
        D_800C89D8 = 0x808080;
        func_80080F8C();
    }
    D_800C89D0 = 16;
    func_80080040(o->m_38, o->m_30, x, y, 0);
    D_800C89D0 = 0;
    func_80080040(o->m_3C, o->m_34, o->m_18 + ((Scr58 *)D_800C8D90)->m_18 + o->m_2C,
                  o->m_1A + ((Scr58 *)D_800C8D90)->m_20, 0);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_58", func_800865B4);
#endif

void func_800869E4(void) {
    int *w = &D_800CBD30;

    D_800CBD30 = 0;
    D_800CBD34 = 0;
    w[2] = -1;
    D_800CBD3C = 0;
    w[4] = -1;
    D_800CBD44 = 0;
    func_80019F0C(&D_800CBCE0, &D_800C8A7C);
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
Vec58 *func_80099DCC(Vec58 *out, Vec58 *v, int shift);
void func_80098768(MATRIX *m, Vec58 *v, Vec58 *out);
Vec58 *func_800997D0(Vec58 *v, Vec58 *a);
void func_80086A78(Map58 *m);
}

// A draw mode packet: its tag and its one word
struct Dm58 {
    u_long m_tag;
    u_long m_code;
};

/* The draw mode packet and the map's quad are linked with ADD_PRIM_E (a
 * statement expression, not a do { } while (0)), the first followed by
 * D_800C8C70 += 8: the original keeps a copy of the packet pointer for the
 * link and bumps another. */
void func_80086A78(Map58 *m) {
    Run58 *r = D_800C5E14->m_378;

    if ((u32)(r->m_10->m_52C - 5) >= 2) {
        if (m->m_24) {
            int *pl = r->m_40;
            int i = 0;
            Bike58 *b = r->m_2E8;

            for (; i < 5; b++, i++, pl++) {
                if ((b->m_00 >> 6) & 1) {
                    Vec58 w, v;
                    u32 col;
                    u_long *p;

                    func_80099DCC(&v, &b->m_30->m_64, 12);
                    func_80098768(&m->m_04, &v, &w);
                    func_800997D0(&w, (Vec58 *)m->m_04.t);
                    col = 0xF04020;
                    if ((int)(b->m_00 << 26) >> 27 == 1) {
                        col = 0xFF40;
                    } else if (!*pl) {
                        col = 0xFF;
                    }
                    p = (u_long *)D_800C8C70;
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
                    ADD_PRIM(D_800CBDC0 + 1, D_800C8C70);
                    D_800C8C70 += 0x14;
                }
            }
            {
                Dm58 *p = (Dm58 *)D_800C8C70;

                p->m_tag = 0x1000000;
                p->m_code = (m->m_24->m_06 & 0x1FF) | 0xE1000200;
                ADD_PRIM_E(D_800CBDC0 + 1, D_800C8C70);
                D_800C8C70 += 8;
            }
        }
        if (m->m_28) {
            u8 *p = D_800C8C70;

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
            ADD_PRIM_E(D_800CBDC0 + 1, D_800C8C70);
            D_800C8C70 += 0x28;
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
