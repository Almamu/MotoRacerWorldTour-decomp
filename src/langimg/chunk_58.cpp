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

struct Ent58 {
    int m_00;
    u8 m_04[0xC];
};

extern Cfg58 D_800CC030;
// The steps' lengths (12), declared with one so they're reached through $gp.
// An array: func_80085888's read may alias its stores into c and stays
// between them, as the original's (a scalar's moves above them).
extern short D_800C8BAC[1];
extern "C" int SfxPlay(int id, int a);
extern int D_800CBD30;
extern int D_800CBD34;
extern int D_800CBD3C;
extern int D_800CBD44;
extern int D_800CBD68; // five Ent58s, declared small: its address is one `la`

extern "C" {
void func_80085258(void);
void func_80085888(Set58 *c, int b);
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
    Vector3 m_F8; // its position
    u8 m_104[0x38];
    Proj58 *m_13C;
};
extern "C" {
extern int D_800C8B58[]; // the distances' shifts
extern int D_800C8B74[];
extern int D_800C8B90[];
extern int D_800C8B58_s[1] asm("D_800C8B58");
Mark58 *func_80085284(Mark58 *m, View58 *c, Body58b **bodies, int s);
}

// The light matrix set from five words, read through "m" operands as GTE_SET_ROT_V58 below: the
// pointer then is a pseudo of its own, the original's $v0, not b's dying $s1 (group D36b)
#define GTE_SET_LIGHT_VA(m) \
    __asm__ volatile("lw $3, %0\n\tlw $4, %1\n\t" \
                     "ctc2 $3, $8\n\tctc2 $4, $9\n\t" \
                     "lw $3, %2\n\tlw $4, %3\n\tctc2 $3, $10\n\t" \
                     "lw $3, %4\n\tctc2 $4, $11\n\tctc2 $3, $12" \
                     : \
                     : "m"(((int *)(m))[0]), "m"(((int *)(m))[1]), "m"(((int *)(m))[2]), \
                       "m"(((int *)(m))[3]), "m"(((int *)(m))[4]) \
                     : "$3", "$4")
// The rotation set from a matrix's five words, read through "m" operands: each is a reference
// to the matrix's pointer, which the original's priorities need (group D36)
#define GTE_SET_ROT_V58(m) \
    __asm__ volatile("lw $2, %0\n\tlw $3, %1\n\t" \
                     "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                     "lw $2, %2\n\tlw $3, %3\n\tctc2 $2, $2\n\t" \
                     "lw $2, %4\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                     : \
                     : "m"(((int *)(m))[0]), "m"(((int *)(m))[1]), "m"(((int *)(m))[2]), \
                       "m"(((int *)(m))[3]), "m"(((int *)(m))[4]) \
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
static inline void VecCopyT58(Vector3 *d, MATRIX *m) {
    int x = m->t[0];
    int y = m->t[1];
    int z = m->t[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The bodies' markers on the map's edge, sorted by distance: each body's
 * position projected through the camera, clamped to the screen's bounds. */
// Group X2: D_800C8B58 through a small one-element alias (73 -> 72 aligned).
Mark58 *func_80085284(Mark58 *m, View58 *c, Body58b **bodies, int s) {
    // A workaround: list pinned to the original's $s3, set at the top as there. Unpinned, its
    // life from the top puts it under &r's and &r2's pointers (group D36b, 46 to 16 off).
    register Mark58 *list asm("$19") = 0;
    Body58b *b = *bodies++;
    int lim = 1 << D_800C8B58_s[s];
    MATRIX r;
    MATRIX r2;
    Vector3 v;
    Proj58 *p;
    int x0, x1, y0, y1;
    int a, e;
    int d;
    int sxy, flag;
    int x, y;
    // A workaround: dx, dy and dz pinned to the original's $a3, $a1 and $a2 (41 to 38 aligned;
    // dy, once the light matrix's pointer and the second flag were right, 24 to 17).
    register int dy asm("$5");
    register int dx asm("$7");
    register int dz asm("$6");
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
    {
        int num = p->m_1C << 16;
        int h = p->m_14 << 11;

        a = num / ((p->m_14 << 12) + h);
        e = num / (p->m_14 << 13);
    }
    GTE_CTC2(a, 29);
    GTE_CTC2(e, 30);
    r = c->m_40;
    ScaleY58(&r, p);
    r2 = r;
    r2.m[2][0] = -r2.m[2][0];
    r2.m[2][1] = -r2.m[2][1];
    r2.m[2][2] = -r2.m[2][2];
    x0 = gScreen->m_left;
    x1 = gScreen->m_right;
    y0 = gScreen->m_top;
    y1 = gScreen->m_bottom;
    do {
        // The matrices' pointers at the loop's top: loop moves them out, the original's copy of
        // the scaling's $a0 into $s5 and &r2 in $s4.
        Vector3 *pv = &v; // hoisted first, as the original's $t7 (group D36b)
        MATRIX *pr = &r;
        MATRIX *pr2 = &r2;

        if (b->m_34) {
            VecCopyT58(&v, b->m_34);
            VecSub(pv, &c->m_F8);
            VecShr(pv, 5);
            dx = v.vx;
            dy = v.vy;
            dz = v.vz;
            {
                // A workaround: the first shift pinned to the original's $v0 (and sy, below, to
                // $a0): the shifts then take $v0/$a0/$v1 and the sums $v0/$a0/$v1 (group D36c)
                register int hx asm("$2") = dx >> 4;

                GTE_SET_IR(hx, dy >> 4, dz >> 4);
            }
            GTE_SQR0();
            {
                int sx;
                register int sy asm("$4");
                int sz;

                GTE_MFC2(sx, 25);
                GTE_MFC2(sy, 26);
                GTE_MFC2(sz, 27);
                d = sx + sy + sz;
            }
            // A workaround: the comparison pinned to the original's $v1. A pinned set isn't
            // raised in sched1, so it then went above the store and lim's reload with it; the
            // do-while's loop note makes the store a barrier, and the comparison follows it.
            register int lt asm("$3");

            do {
            } while (0);
            m->m_04 = d;
            lt = d < lim;
            if (lt) {
                GTE_SET_LIGHT_VA(b->m_34);
                GTE_MVMVA_LV1BK();
                GTE_SET_ROT_V58(pr);
                {
                    int ix, iy, iz;

                    GTE_MFC2(ix, 9);
                    GTE_MFC2(iy, 10);
                    GTE_MFC2(iz, 11);
                    ix += dx;
                    iy += dy;
                    iz += dz;
                    {
                        // A workaround: the halves' sum pinned to the original's $v0, its high
                        // half to $v1 (a hard register gives no tie, so the sum takes the low
                        // half's $v0). OPAQUE hides the halves' disjoint bits, which combine
                        // otherwise turns into an `or` when it merges the copy into $v0.
                        register int hy asm("$3") = iy << 16;

                        OPAQUE(hy);
                        register int xy asm("$2") = hy + (ix & 0xFFFF);

                        GTE_SET_V0(xy, iz);
                    }
                }
                GTE_RTPS();
                GTE_MFC2(sxy, 14);
                GTE_CFC2(flag, 31);
                if (flag < 0) {
                    if (flag & 0x40000) {
                        GTE_SET_ROT_V58(pr2);
                        GTE_RTPS();
                        GTE_MFC2(sxy, 14);
                    }
                    {
                        // The flag reread into a value of its own, which the original has in $v1
                        // (as flag, its $v0 kept sxy out of $v1 and the bounds moved up one)
                        int f2;

                        GTE_CFC2(f2, 31);
                    }
                    m->kind = 3;
                }
                x = (short)sxy;
                y = sxy >> 16;
                if (x < x0 + 15) {
                    m->x = x0 + 15;
                    m->kind = 1;
                } else if (x > x1 - 15) {
                    m->x = x1 - 15;
                    m->kind = 2;
                } else {
                    m->x = x;
                }
                if (y > y1 - 15) {
                    m->kind = 3;
                } else if (y < y0 + 15) {
                    m->y = y0 + 15;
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

/* The lamps cleared: their three images, the size, the first step. */
void func_80085888(Set58 *c, int b) {
    memset(c, 0, sizeof(Set58));
    c->m_0C = D_800CC030.m_27C;
    c->m_10 = D_800CC030.m_280;
    c->m_14 = D_800CC030.m_284;
    c->m_08 = 150;
    c->m_0A = 50;
    c->m_30 = D_800C8BAC[0];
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
    CModuleMr3 *o = gRace;
    RaceEntry *b = 0;
    int k = o->m_470[0];
    Race *r = o->m_race;
    int t, v;
    int a, n;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    if (gDisplay->m_screens.m_layout == 2) {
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
            short *q = D_800C8BAC + c->m_24;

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
    SfxPlay(a, 127);
    SfxPlay(n, 127);
    c->m_04 = c->m_00 - c->m_08 / 2;
    c->m_06 = c->m_02 - c->m_0A / 2;
}

extern u8 D_800C885C; // the image's mode
extern u8 D_800C885D; // and level
// The players' colours. Two of them: declared with its size, an 8-byte object, the box's index
// load goes before the table's address (group D52, its last two instructions)
extern u32 D_800C8BC4[2];
struct Opts58 {
    u8 m_00[0x16A0];
    int m_16A0;
};
extern Opts58 *gGameStatePtr;
extern "C" {
int func_80077BE4(int img, int a, int x, int y); // returns int (chunk_51)
void func_80085C28(Set58 *o);
}

// A draw area packet for a rectangle, in the buffer being drawn
#define SET_AREA58(p, x, y, w, h) \
    { \
        int bank; \
\
        (p)[0] = 0x02000000; \
        bank = gDrawBuffer << 8; \
        (p)[1] = 0xE3000000 | ((((y) + bank) & 0x3FF) << 10) | ((x) & 0x3FF); \
        (p)[2] = 0xE4000000 | ((((y) + (h) + bank) & 0x3FF) << 10) | (((x) + (w)) & 0x3FF); \
    }

// The same through a struct: stores to a structure's fields can't reach a scalar global, so
// GCSE takes gPacketNext's later reads for the loaded value (as copies)
struct Area58 {
    u_long m_00, m_04, m_08;
};
#define SET_AREA58S(p, x, y, w, h) \
    { \
        int bank; \
\
        (p)->m_00 = 0x02000000; \
        bank = gDrawBuffer << 8; \
        (p)->m_04 = 0xE3000000 | ((((y) + bank) & 0x3FF) << 10) | ((x) & 0x3FF); \
        (p)->m_08 = 0xE4000000 | ((((y) + (h) + bank) & 0x3FF) << 10) | (((x) + (w)) & 0x3FF); \
    }
// The start lights drawn: the draw area, the six lights' images and their shades, a grey bar, the
// box's outline and the box in the player's colour, then drawing kept to the box. Matched in group
// D52 (22 aligned before): the outline's and the side's links with a scratch output, the grey
// bar's x + 1 and y - 20 in locals, its stores in order, and the colour table declared with its
// size. gPacketNext through a one-field struct alias for the middle packets: GCC takes a plain scalar
// global for one the packets' stores can't reach and keeps it in a register, the original reloads
// it before each link. The two draw areas read the plain global for their links and steps: their
// stores (a struct's fields, or offsets off the pointer) can't reach it, and GCSE turns the reads
// into the copies of the packet pointer the original links and steps through. The images read
// as an array field for the base-first address.
struct Img58x {
    u8 pad[0xC];
    int m_img[3]; // m_0C, m_10, m_14
};
struct PN58 {
    u8 *m_next;
};
extern PN58 gPN58 asm("gPacketNext");
// ui.h's link with a third, unused scratch output (no instruction): the original's links of the
// outline and the box have their two temporaries one register up from the lowest free ones (its
// $a2/$a0 and $a1/$a0 for our $a0/$v1), as if one more value were live across the asm; the unused
// output takes that register (group D52, 22 to 10 aligned with the side's link too, which no
// longer needs it once the colour table has its size)
#define ADD_PRIM58(ot, p) \
    do { \
        u_long _l, _p, _x; \
        __asm__ volatile("lwl %0, 2(%3)\n\tsll %1, %4, 8\n\tswl %0, 2(%4)\n\tswl %1, 2(%3)" \
                         : "=&r"(_l), "=&r"(_p), "=&r"(_x) \
                         : "r"(ot), "r"(p)); \
    } while (0)
#define ADD_PRIM58_E(ot, p) \
    ({ \
        u_long _l, _p, _x; \
        __asm__ volatile("lwl %0, 2(%3)\n\tsll %1, %4, 8\n\tswl %0, 2(%4)\n\tswl %1, 2(%3)" \
                         : "=&r"(_l), "=&r"(_p), "=&r"(_x) \
                         : "r"(ot), "r"(p)); \
    })
void func_80085C28(Set58 *o) {
    if (o->m_24 != 11) {
        RECT r;
        u_long *p;

        ScreenGetRect(gScreen, &r);
        // h first: the original loads it before w (group D46, 54 to 50 aligned)
        r.h--;
        r.w--;
        {
            // The first area's packet pointer a local of its own (group D46, 60 to 54 aligned):
            // one function-wide p took $t2 in every section, the original's is in $a2, loaded
            // after the rectangle's fields
            u_long *pa = (u_long *)gPacketNext;

            SET_AREA58S((Area58 *)pa, r.x, r.y, r.w, r.h);
            // The global passed as is: a memory operand of the asm, which reload copies into
            // $t3 from the packet's $a2 (inheritance), as the original's link copy; the step then
            // gets its own copy, as the original's. ADD_PRIM_E, not ADD_PRIM: the do's loop note
            // makes gOt's load a barrier, the copy and the table's add then tie in sched2 and the
            // copy (later) goes after the add, a nop in the load's slot. Without the note the add
            // outranks the copy, which fills the slot (group D37, 61 to 60 aligned, 459 built: the
            // last area still has its copy after the add, see the notes).
            ADD_PRIM_E(gOt + 1, gPacketNext);
            D_800C885C = 5;
            gPacketNext += 12;
        }
        D_800C885D = o->m_1E[3];
        func_80077BE4(((Img58x *)o)->m_img[o->m_18[3]], 0x10, o->m_00 - 0x20, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[4];
        func_80077BE4(((Img58x *)o)->m_img[o->m_18[4]], 0x10, o->m_00, o->m_02 - 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[5];
        func_80077BE4(((Img58x *)o)->m_img[o->m_18[5]], 0x10, o->m_00 + 0x20, o->m_02 - 1);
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
        func_80077BE4(((Img58x *)o)->m_img[o->m_18[0]], 0x210, o->m_00 - 0x20, o->m_02 + 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[1];
        func_80077BE4(((Img58x *)o)->m_img[o->m_18[1]], 0x210, o->m_00, o->m_02 + 1);
        D_800C885C = 5;
        D_800C885D = o->m_1E[2];
        func_80077BE4(((Img58x *)o)->m_img[o->m_18[2]], 0x210, o->m_00 + 0x20, o->m_02 + 1);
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
            // The first point's x + 1 and y - 20 in locals (group D52): computed first, then the
            // mask and the shift, as the original's (written in the expressions, sched2's tie put
            // the mask before y - 20)
            int x1 = x + 1;
            int y1 = y - 20;
            u_long a, b, c, d;

            a = (x1 & 0xFFFF) | (y1 << 16);
            b = ((x + w - 1) & 0xFFFF) | (y1 << 16);
            c = (x1 & 0xFFFF) | ((y - 16) << 16);
            d = ((x + w - 1) & 0xFFFF) | ((y - 16) << 16);
            // A block local (group D49): the original's $a3, loaded after the fields; with the
            // function's p the pointer was $t2 here and in every later section
            u_long *pg = (u_long *)gPN58.m_next;

            pg[0] = 0x05000000;
            pg[1] = 0x28404040;
            pg[2] = a;
            pg[3] = b;
            pg[4] = c;
            pg[5] = d;
        }
        // ADD_PRIM_E, and the outline's step without its `do` (group D52, 10 to 4 aligned: the
        // outline's constants before its pointer copy and step, as the original's)
        ADD_PRIM_E(gOt + 1, gPN58.m_next);

        // The box's outline: three sides as a polyline, then the fourth
        {
            u_long *q;

            p = (u_long *)gPN58.m_next;
            q = p + 6;
            gPN58.m_next = (u8 *)q;
            p[6] = 0x06000000;
            q[6] = 0x55555555;
            q[1] = 0x4CFFFFFF;
            q[2] = (u16)o->m_04 | (o->m_06 << 16);
            q[3] = ((o->m_04 + o->m_08) & 0xFFFF) | (o->m_06 << 16);
            q[4] = ((o->m_04 + o->m_08) & 0xFFFF) | ((o->m_06 + o->m_0A) << 16);
            q[5] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
        }
        // A statement expression, and the last area's link too, without the step's `do` (group
        // D49: the last area's copy in the gOt load's delay slot); with the scratch output (D52)
        ADD_PRIM58_E(gOt + 1, gPN58.m_next);
        {
            u_long *q;

            p = (u_long *)gPN58.m_next;
            q = p + 7;
            gPN58.m_next = (u8 *)q;
            p[7] = 0x03000000;
            q[1] = 0x40FFFFFF;
            q[2] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
            q[3] = (u16)o->m_04 | (o->m_06 << 16);
        }
        ADD_PRIM_E(gOt + 1, gPN58.m_next);

        // The box, in the player's colour
        {
            // Its pointer a local of its own as well (group D46, 50 to 42 aligned)
            u_long *pb = (u_long *)gPN58.m_next;

            pb[4] = 0x05000000;
            pb += 4;
            gPN58.m_next = (u8 *)pb;
            pb[1] = D_800C8BC4[gGameStatePtr->m_16A0] | 0x28000000;
            pb[2] = (u16)o->m_04 | (o->m_06 << 16);
            pb[3] = ((o->m_04 + o->m_08) & 0xFFFF) | (o->m_06 << 16);
            pb[4] = (u16)o->m_04 | ((o->m_06 + o->m_0A) << 16);
            pb[5] = ((o->m_04 + o->m_08) & 0xFFFF) | ((o->m_06 + o->m_0A) << 16);
            ADD_PRIM58(gOt + 1, gPN58.m_next); // with the scratch output (D52)
        }

        // Drawing kept to the box
        {
            u_long *q;

            p = (u_long *)gPN58.m_next;
            q = p + 6;
            p[6] = 0x02000000;
            gPacketNext = (u8 *)q;
            {
                int bank = gDrawBuffer << 8;

                q[1] = 0xE3000000 | (((o->m_06 + bank) & 0x3FF) << 10) | (o->m_04 & 0x3FF);
                q[2] = 0xE4000000 | (((o->m_06 + o->m_0A + bank) & 0x3FF) << 10) |
                       ((o->m_04 + o->m_08) & 0x3FF);
            }
            ADD_PRIM_E(gOt + 1, gPacketNext);
            gPacketNext += 12;
        }
    }
}

void func_80086350(Mr3Pic *c, SVECTOR *v) {
    c->m_40 = *v;
    c->m_0C = *v;
    c->m_48 = *v;
    c->m_58 = 0x1000;
}

void func_800863CC(Mr3Pic *c, SVECTOR *v, int a) {
    c->m_40 = c->m_0C;
    c->m_48 = *v;
    c->m_50 = gTimerRunTime;
    c->m_54 = a;
    c->m_58 = 0;
}

/* The camera moved along: both pairs interpolated by the time elapsed. The
 * second pair's last three products are in their stores (the original's
 * multiplies there come after the first stores; a permuter hint). */
void func_80086424(Mr3Pic *c) {
    int t = gTimerRunTime - c->m_50;
    int n;
    int r = 0;
    int f;
    int d0, d1, d2, d3, d4;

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
    d0 = (c->m_48.vx - c->m_40.vx) * (short)f;
    d1 = (c->m_48.vy - c->m_40.vy) * (short)f;
    d2 = (c->m_48.vz - c->m_40.vz) * (short)f;
    d3 = (c->m_48.pad - c->m_40.pad) * (short)f;
    d4 = (c->m_24.vx - c->m_1C.vx) * (short)f;
    c->m_58 = f;
    c->m_0C.vx = c->m_40.vx + (d0 >> 12);
    c->m_0C.vy = c->m_40.vy + (d1 >> 12);
    c->m_0C.vz = c->m_40.vz + (d2 >> 12);
    c->m_0C.pad = c->m_40.pad + (d3 >> 12);
    c->m_14.vx = c->m_1C.vx + (d4 >> 12);
    c->m_14.vy = c->m_1C.vy + ((c->m_24.vy - c->m_1C.vy) * (short)f >> 12);
    c->m_14.vz = c->m_1C.vz + ((c->m_24.vz - c->m_1C.vz) * (short)f >> 12);
    c->m_14.pad = c->m_1C.pad + ((c->m_24.pad - c->m_1C.pad) * (short)f >> 12);
}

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
extern "C" {}

// The identity, in the order the original stores it (each row's diagonal and translation
// first, then the other two from the right; group D43, 56 to 48 aligned)
static inline void Ident58(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][2] = 0;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][2] = 0;
    m->m[1][0] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][1] = 0;
    m->m[2][0] = 0;
}

#define GTE_RTV0TR58() __asm__ volatile("nop\n\tnop\n\t.word 0x4A480012")

/* A model drawn flat, scaled to its box on the screen: its points turned
 * into the scratchpad, its faces into flat triangles and quads, then its
 * two lines of text. Matched in group D47 (the text's fields read in the original's order); 6
 * aligned in group D45 (m_04 and m_06 read into the points' mx and my, the scales' stores
 * without the do and before the translation, the scales pinned), 31 in group D43 (the
 * identity's store order, the translation's three moves, ADD_PRIM_E and the faces' count
 * pinned), 56 in group D29 (one scratchpad pointer d for both loops). */
extern "C" void func_800865B4(Mr3Pic *o) {
    // A workaround (group D45): the scales pinned to the original's $a2 and $a1 (local alloc
    // gives ty, ranked above both, $a1; 18 to 6 aligned)
    register int sx asm("$6") = (o->m_0C.vz << 12) / o->m_08;
    register int sy asm("$5") = (o->m_0C.pad << 12) / o->m_0A;
    // The point's two GTE results' variables, as the original's (its $a3 and $t3): set twice,
    // the loads aren't raised by sched1 and stay with the scales (group D45)
    int mx = o->m_04;
    int ox = sx * mx;
    int my = o->m_06;
    int oy = sy * my;
    int bx = gScreen->m_left;
    int by = gScreen->m_top;
    Mesh58 *s = ((Model58 *)o->m_00)->m_04;
    MATRIX m;
    int x, y, tx, ty;
    u32 *d;

    Ident58(&m);
    m.m[2][2] = 0;
    x = o->m_0C.vx + bx;
    y = o->m_0C.vy + by;
    m.m[0][0] = sx;
    m.m[1][1] = sy;
    tx = x - (ox >> 12);
    ty = y - (oy >> 12);
    GTE_SET_ROT_VA(&m);
    // Three moves, as the original's (its 0's move between the second and third)
    GTE_CTC2(tx, 5);
    GTE_CTC2(ty, 6);
    GTE_CTC2(0, 7);
    {
        SVECTOR *v = s->m_18;
        // A workaround (group D19): the count pinned to $t4, the original's (84 to 62 aligned with
        // the faces' base pinned, which d now replaces).
        d = (u32 *)0x1F800000;
        register int n asm("$12") = s->m_04;

        do {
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
        d = (u32 *)0x1F800000; // the points' pointer again: the original's $t0 (group D29)
        u_long *ot = gOt;
        u_long *p = (u_long *)gPacketNext;
        Face58 *f = s->m_1C;
        // A workaround (group D43): the faces' count pinned to $t4 as well, the original's
        // (39 to 31 aligned)
        register int n asm("$12") = s->m_00;
        int len = gOtBuffer->m_len;

        do {
            u32 fl = f->m_18;
            u32 a = f->m_00;
            u32 b = f->m_04;
            int t = (fl >> 3) & 2;

            if ((fl & 0x18000000) == 0x10000000) {
                p[0] = 0x4000000;
                p[1] = f->m_08;
                ((u8 *)p)[7] = t | 0x20;
                p[2] = d[a & 0xFFFF];
                p[3] = d[a >> 16];
                p[4] = d[b & 0xFFFF];
                int z = 0 < len - 5 ? 0 : len - 6;
                ADD_PRIM_E(ot + z, p);
                p += 5;
            } else {
                p[0] = 0x5000000;
                p[1] = f->m_08;
                ((u8 *)p)[7] = t | 0x28;
                p[2] = d[a & 0xFFFF];
                p[3] = d[a >> 16];
                p[5] = d[b & 0xFFFF];
                p[4] = d[b >> 16];
                int z = 0 < len - 5 ? 0 : len - 6;
                ADD_PRIM_E(ot + z, p);
                p += 6;
            }
            f++;
        } while (--n);
        // The links as statement expressions (ADD_PRIM's do counts as a loop for the
        // allocator), and the two stores before the last: group D43, 48 to 39 aligned
        p[0] = 0x1000000;
        p[1] = 0xE1000200;
        ADD_PRIM_E(ot, p);
        p += 2;
        gPacketNext = (u8 *)p;
    }
    {
        // The fields read in this order, as the original's registers (vx $a0, left $a2, vy $v0,
        // top $a1; group D47)
        int l = gScreen->m_left;
        int a = o->m_14.vx;
        int t = gScreen->m_top;
        int b = o->m_14.vy;
        x = a + l;
        y = b + t;
    }
    if (gFontMode != 8 || gFontGrey != 0) {
        gFontMode = 8;
        gFontGrey = 0;
        FontSetColour();
    }
    if (gFontColour != 0x808080) {
        gFontColour = 0x808080;
        FontSetColour();
    }
    gFontFlags = 16;
    FontDraw((Font *)o->m_38, o->m_30, x, y, 0);
    gFontFlags = 0;
    {
        // left read before the call: sched1 then places gScreen's load between m_3C's and
        // m_34's, as the original (group D47)
        int l = gScreen->m_left;
        FontDraw((Font *)o->m_3C, o->m_34, o->m_14.vz + l + o->m_2C, o->m_14.pad + gScreen->m_top,
                 0);
    }
}

void func_800869E4(void) {
    int *w = &D_800CBD30;

    D_800CBD30 = 0;
    D_800CBD34 = 0;
    w[2] = -1;
    D_800CBD3C = 0;
    w[4] = -1;
    D_800CBD44 = 0;
    DashboardInit((Dashboard *)&gDashboardSmall, (DashboardDef *)&gDashboardDefSmall);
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
 * gPacketNext += 8: the original keeps a copy of the packet pointer for the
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
                    p = (u_long *)gPacketNext;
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
                    ADD_PRIM(gOt + 1, gPacketNext);
                    gPacketNext += 0x14;
                }
            }
            {
                Dm58 *p = (Dm58 *)gPacketNext;

                p->m_tag = 0x1000000;
                p->m_code = (m->m_24->m_06 & 0x1FF) | 0xE1000200;
                ADD_PRIM_E(gOt + 1, gPacketNext);
                gPacketNext += 8;
            }
        }
        if (m->m_28) {
            u8 *p = gPacketNext;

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
            ADD_PRIM_E(gOt + 1, gPacketNext);
            gPacketNext += 0x28;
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

/* The distances' shifts and the other tables, this file's .data (0x800C8B58), under second names (the
 * functions read them through the declarations above) */
int D_800C8B58_tab[7] __asm__("D_800C8B58") = {0, 15, 14, 14, 15, 0, 0};
int D_800C8B74_tab[7] __asm__("D_800C8B74") = {0x0,      0x730000, 0xC00000, 0x730000,
                                               0x730000, 0x0,      0x0};
int D_800C8B90_tab[7] __asm__("D_800C8B90") = {0x0, 0xC0, 0xC0, 0xC0, 0x8C, 0x0, 0x0};
short D_800C8BAC_tab[12] __asm__("D_800C8BAC") = {250, 1000, 150, 1000, 150, 1000,
                                                  150, 1000, 150, 1000, 250, 250};
u32 D_800C8BC4_tab[18] __asm__("D_800C8BC4") = {
    0x0,      0xD19D69, 0x0, 0x0, 0xFF8000, 0xFCAF7A, 0xB0A8A0, 0xC4AD8B, 0xCA8233,
    0xBE844D, 0xBE844D, 0x0, 0x0, 0xC8975D, 0xF3C5A2, 0xB1A1A1, 0xB88048, 0xBE844D};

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
