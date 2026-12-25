#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "mulshift.h"
#include "match.h"
#include "langimg/mesh.h"

/* The display: its environments, the vsync and drawsync callbacks (docs/matching/issue-53-langimg-chunk52.md) */

extern "C" {
// The display's state
struct Gfx52 {
    u8 m_00[0x24];
    int m_24; // the buffer's size
    u8 *m_28; // a buffer
    int m_2C; // its largest
    int m_30; // how many entries
    u8 m_34[0x50];
    u8 m_84[4];
    u8 m_88[0x58];
    u8 m_E0[4];
    u8 m_E4[0x44];
    u16 m_128; // the screen's width
    u8 m_12A[2];
    u16 m_12C;
    u16 m_12E;
    u8 m_130[0x10];
    u16 m_140;
    u16 m_142;
    u8 m_144[0x18];
    int m_15C; // drawing to the front buffer
    u16 m_160;
    u8 m_162[2];
    u16 m_164;
    u8 m_166[6];
    u8 m_16C[3];
    u8 m_16F;
    int m_170;
    u8 m_174[0xC];
    u8 m_180;
    u8 m_181[0x0F];
    u8 m_190[0];
};
// Read split: arrays of unknown size, used as x[0]
extern int D_800B886C[]; // the last frame's length
extern int D_800B8870[];
typedef void (*Cb52)(int a);
extern Cb52 D_800B8874[]; // a callback each vsync
extern int D_800B8878[];  // and its argument
void func_80078CEC(void *a, void *b, void *c);
void func_80088FD4(void *o);
void func_800A22D8(void);
void func_800792DC(Gfx52 *g);
int func_80079328(void);
void func_80079350(void);
void func_80079390(void);
void func_800793C0(void);
void func_80079400(void);
void func_80079494(void *a, void *b, void *c);
int func_800794B4(void);
void func_800794BC(struct Gfx52 *g);
void func_80079648(void *o, Cb52 cb, int arg);
// An entry: a rectangle, and whether it's used
struct Ent52 {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    u8 m_10[0x38];
    int m_48;
};
struct Vt52 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self, int i);
};
struct Sys52 {
    u8 m_00[0x68];
    Vt52 *m_68;
};
extern Sys52 *D_800C886C[];
// A drawable: its vtable at 0x14
struct VtE52 {
    short m_delta;
    short m_index;
    void *(*m_func)(void *self);
};
struct Drw52 {
    u8 m_00[0x14];
    VtE52 *m_14;
};
// The display with its two buffers' environments
struct Disp52 {
    u8 m_00[0x60];
    Drw52 *m_60; // what's drawn
    u8 m_64[8];
    DRAWENV m_6C[2];
    DISPENV m_124[2];
    int m_14C; // the frames to wait
    int m_150; // the frame's length
    int m_154; // the last VSync's
    int m_158;
    u8 m_15C[0x14];
    int m_170;             // the largest time
    int (*m_174)(void *a); // a callback before drawing
    void *m_178;
    int m_17C;
};
extern u8 *gPacketStart, *gPacketNext; // the primitive buffer's start and end this frame
// The same two read as arrays: GCC then builds each one's high half in a register of its own
// and loads through %lo (lui, lui, lw, lw) where a plain global is loaded as one lw macro
extern u8 *gPacketStartArr[] asm("gPacketStart");
extern u8 *gPacketNextArr[] asm("gPacketNext");
int func_8007968C(Disp52 *d);
// The ordering table: its entries, and the range drawn to
struct Ot52 {
    u_long *m_ot;
    int m_04;
    int m_08;
};
extern u_long *gOt; // the ordering table
extern Ot52 *gOtBuffer;
extern s8 gDrawBuffer[];
// and as arrays, for func_800798FC's high halves (see gPacketNextArr)
extern u_long *gOtArr[] asm("gOt");
extern Ot52 *gOtBufferArr[] asm("gOtBuffer");
void *malloc(int n);
int func_800895A0(u8 *p, int n);
int func_80088F34(u8 *p);
Ent52 *func_800891E8(void *l, int i);
void func_800798FC(Gfx52 *g, int a, int b, int c, int d);
int func_800AC110(RECT *r, int x, int y);
int func_800794E8(Gfx52 *g, RECT *r);
int func_800795A0(Gfx52 *g, int n);
int func_800795FC(Gfx52 *g);
int func_80079438(Gfx52 *g);
void func_80079848(Gfx52 *g);
struct Vec52 {
    int x;
    int y;
    int z;
};
// A matrix and its translation
struct Mat52 {
    short m[3][3];
    short pad;
    Vec52 t;
};
// The rotation matrix, as GTE_SET_ROT but through $v0 and $v1 (chunk_56's). The do { } while (0)
// (a macro's usual wrapper) moves func_80079DC0's registers to the original's.
#define GTE_SET_ROT_V(m) \
    do { \
        __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                         "ctc2 $2, $0\n\tctc2 $3, $1\n\t" \
                         "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $2\n\t" \
                         "lw $2, 16(%0)\n\tctc2 $3, $3\n\tctc2 $2, $4" \
                         : \
                         : "r"(m) \
                         : "$2", "$3"); \
    } while (0)
extern Mat52 *D_800C8868; // the camera
void func_80098768(Mat52 *m, Vec52 *v, Vec52 *out);
void func_800997D0(Vec52 *v, Vec52 *a);
void func_800985A8(Mat52 *m, Mat52 *out);
void func_80079AE4(Mat52 *m, int scale);
void func_80079C50(MeshQuad *q, SVECTOR *v, u_long code);
}

/* The draw area's and the display area's origin and colour from the settings. */
void func_800792DC(Gfx52 *g) {
    u16 x = g->m_160;
    u16 y = g->m_164;
    u8 a = g->m_180;
    u8 r = g->m_16C[0];
    u8 gr = g->m_16C[1];
    u8 b = g->m_16C[2];

    g->m_140 = x;
    g->m_12C = x;
    g->m_142 = y;
    g->m_12E = y;
    g->m_E0[0] = a;
    g->m_84[0] = a;
    g->m_84[1] = r;
    g->m_84[2] = gr;
    g->m_84[3] = b;
    g->m_E0[1] = r;
    g->m_E0[2] = gr;
    g->m_E0[3] = b;
}

int func_80079328(void) {
    func_80079400();
    ResetGraph(3);
    return 1;
}

/* Each vsync: the frame's work, then the user's callback. */
void func_80079350(void) {
    func_800A22D8();
    if (D_800B8874[0]) {
        D_800B8874[0](D_800B8878[0]);
    }
}

/* When drawing ends: how long the frame took. */
void func_80079390(void) {
    D_800B886C[0] = VSync(1) - D_800B8870[0];
}

void func_800793C0(void) {
    EnterCriticalSection();
    VSyncCallback(func_80079350);
    DrawSyncCallback(func_80079390);
    ExitCriticalSection();
}

void func_80079400(void) {
    EnterCriticalSection();
    VSyncCallback(0);
    DrawSyncCallback(0);
    ExitCriticalSection();
}

int func_80079438(Gfx52 *g) {
    int r;
    int ok = func_800895A0(g->m_28 + g->m_24 * gDrawBuffer[0], g->m_24);

    r = 0;
    if (ok) {
        r = func_80088F34((u8 *)g + 0x30) != 0;
    }
    return r;
}

void func_80079494(void *a, void *b, void *c) {
    func_80078CEC(a, b, c);
}

int func_800794B4(void) {
    return 1;
}

void func_800794BC(Gfx52 *g) {
    func_80079848(g);
    func_80088FD4((u8 *)g + 0x30);
}

/* The screen cleared, or r; the line at 510 copied to 511. */
int func_800794E8(Gfx52 *g, RECT *r) {
    int ok = 1;

    DrawSync(0);
    if (!r) {
        RECT a;

        a.x = 0;
        a.y = 0;
        a.w = g->m_128;
        a.h = 0x200;
        ClearImage(&a, 0, 0, 0);
        a.x = 0;
        a.y = 0x1FE;
        a.w = g->m_128;
        a.h = 1;
        func_800AC110(&a, 0, 0x1FF);
    } else {
        ClearImage(r, 0, 0, 0);
    }
    DrawSync(0);
    return ok;
}

int func_800795A0(Gfx52 *g, int n) {
    if (g->m_2C < n) {
        u8 *p = (u8 *)malloc(n * 2);

        if (p) {
            g->m_28 = p;
            g->m_24 = n;
        }
    }
    g->m_170 = 0;
    return 1;
}

int func_800795FC(Gfx52 *g) {
    DrawSync(0);
    if (g->m_28) {
        free(g->m_28);
        g->m_28 = 0;
    }
    g->m_24 = 0;
    return 1;
}

void func_80079648(void *o, Cb52 cb, int arg) {
    EnterCriticalSection();
    D_800B8874[0] = cb;
    D_800B8878[0] = arg;
    ExitCriticalSection();
}

/* The frame shown: waits for the drawing and the vertical blank, puts the environments of the
 * buffer shown, calls the hook, keeps the primitives' peak size and draws the ordering table;
 * the buffers swapped. */
int func_8007968C(Disp52 *d) {
    int ok;
    int n;
    Drw52 *o;

    DrawSync(0);
    ok = 1;
    if (d->m_17C) {
        n = d->m_14C == ok ? 0 : d->m_14C;
    } else {
        n = 0;
    }
    n = VSync(n);
    d->m_154 = n;
    d->m_150 = d->m_14C * 312;
    if (d->m_150 < n) {
        d->m_150 = (n + 311) / 312 * 312;
    }
    d->m_158 = D_800B886C[0];
    PutDrawEnv(&d->m_6C[gDrawBuffer[0]]);
    PutDispEnv(&d->m_124[gDrawBuffer[0]]);
    o = d->m_60;
    if (d->m_174) {
        ok = d->m_174(d->m_178);
    }
    if (ok && o) {
        int t = gPacketNextArr[0] - gPacketStartArr[0];
        VtE52 *v;

        if (d->m_170 < t) {
            d->m_170 = t;
        }
        v = &o->m_14[7];
        DrawOTag((u_long *)v->m_func((u8 *)o + v->m_delta));
    }
    gDrawBuffer[0] ^= 1;
    return 1;
}

void func_80079848(Gfx52 *g) {
    int i;

    for (i = 0; i < g->m_30; i++) {
        Ent52 *e = func_800891E8(&g->m_30, i);

        if (e->m_48) {
            Sys52 *y = D_800C886C[0];

            y->m_68[14].m_func((char *)y + y->m_68[14].m_delta, i);
            {
                int a0 = e->m_00, a1 = e->m_04, a2 = e->m_08, a3 = e->m_0C;

                func_800798FC(g, a0, a1, a2, a3);
            }
        }
    }
}

// Links packet p in at ordering table entry ot (ui.h's ADD_PRIM)
#define ADD_PRIM52(ot, p) \
    do { \
        u_long _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    } while (0)
// Entry z of ordering table ot. Through an inline, z is computed before it's scaled (written
// out, GCC folds the -1 into the address)
static inline u_long *OtAt52(u_long *ot, int z) {
    return ot + z;
}
#define OT_LAST52 OtAt52(gOtArr[0], gOtBufferArr[0]->m_04 + gOtBufferArr[0]->m_08 - 1)

/* The drawing area set: its corners (in the buffer drawn to, unless 0x15C is set) as two
 * packets at the ordering table's end. */
#ifdef NON_MATCHING
// 101 off, 91 aligned, 122 instructions as the original since group 4aa (103 off, 86 aligned,
// 124 built): the three `do`s dropped (each packet's p[0] then p[1], as the original stores
// them; the last `+= 8` in a block of its own made the two tails cross-jump, two more insns).
// Leads: the first branch's end stored after its colour word (`p += 2; p[1] = ...;
// gPacketNextArr[0] = (u8 *)p;`) gives that order, but the link then takes a copy of p where the
// original reloads the end; through the plain gPacketNext it reloads, with a $at store. Left:
// the registers throughout (x, y and buf one along).
// 103 off, 86 aligned since group 4z's greedy sweep (`buf` read first, two `do`s), from 94.
// 104 off (127 before the array aliases, which give each global's high half a register, the
// ordering table's entry through OtAt52, each colour word with its y part first and the first
// branch's second packet's end stored between its words, which gives the original's reload of
// it for the link). Left: the original's store of the end comes after the colour word (GCC keeps
// it before; stored after it, the end isn't reloaded), and the registers throughout.
void func_800798FC(Gfx52 *g, int x, int y, int w, int h) {
    int buf = gDrawBuffer[0];
    int x1 = x + w - 1;
    int y1 = y + h - 1;
    u_long *p;

    if (!g->m_15C) {
        p = (u_long *)gPacketNextArr[0];
        p[0] = 0x01000000;
        p[1] = 0xE3000000 | (((y + (buf << 8)) & 0x3FF) << 10) | (x & 0x3FF);
        ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
        p = (u_long *)gPacketNextArr[0];
        p[2] = 0x01000000;
        gPacketNextArr[0] = (u8 *)(p += 2);
        p[1] = 0xE4000000 | (((y1 + (buf << 8)) & 0x3FF) << 10) | (x1 & 0x3FF);
        ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
        gPacketNextArr[0] += 8;
    } else {
        p = (u_long *)gPacketNextArr[0];
        p[0] = 0x01000000;
        p[1] = 0xE3000000 | ((y & 0x3FF) << 10) | (x & 0x3FF);
        ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
        p = (u_long *)(gPacketNextArr[0] += 8);
        p[0] = 0x01000000;
        p[1] = 0xE4000000 | ((y1 & 0x3FF) << 10) | (x1 & 0x3FF);
        ADD_PRIM52(OT_LAST52, gPacketNextArr[0]);
        gPacketNextArr[0] += 8;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_52", func_800798FC);
#endif

// The camera times m (its translation through the camera first) as an inline taking the camera,
// with `s = &t` after it: the parameter's copy to $a0 goes in the first call's delay slot.
static inline void Comp52(Mat52 *c, Mat52 *m, Mat52 *s) {
    func_80098768(c, &m->t, &s->t);
    func_800997D0(&s->t, &c->t);
    func_800985A8(m, s);
}

/* The GTE's matrix: the camera's, or m's through it; the translation scaled (1.0 is 0x100000). */
void func_80079AE4(Mat52 *m, int scale) {
    Mat52 t;
    Mat52 *s;
    int x;
    int y;
    int z;

    if (m) {
        Comp52(D_800C8868, m, &t);
        s = &t;
    } else {
        s = D_800C8868;
        GTE_SET_ROT_V(s);
    }
    if (scale == 0x100000) {
        x = s->t.x >> 4;
        y = s->t.y >> 4;
        z = s->t.z >> 4;
    } else {
        x = MULSHIFT(s->t.x, scale, 24);
        y = MULSHIFT(s->t.y, scale, 24);
        z = MULSHIFT(s->t.z, scale, 24);
    }
    GTE_SET_TRANS(x, y, z);
}

/* A textured quad (POLY_FT4) drawn with the given colour code: its points projected, the
 * quad dropped when the GTE flags an error, linked at its average depth (biased by the
 * quad's bits 11-12, kept below the table's last five entries). */
void func_80079C50(MeshQuad *q, SVECTOR *v, u_long code) {
    int mask = 0x7FC7E000;
    u_long *p = (u_long *)gPacketNext;
    u_long *ot = gOt;
    SVECTOR *v0 = &v[q->m_00 & 0xFFFF];
    SVECTOR *v1 = &v[q->m_00 >> 16];
    SVECTOR *v2 = &v[q->m_04 & 0xFFFF];
    SVECTOR *v3 = &v[q->m_04 >> 16];
    int n = gOtBuffer->m_04;
    u_long *s;
    int flags;
    int flag;
    int z;

    GTE_LWC2(0, 0, v0);
    GTE_LWC2(1, 4, v0);
    GTE_LWC2(2, 0, v1);
    GTE_LWC2(3, 4, v1);
    GTE_LWC2(4, 0, v3);
    GTE_LWC2(5, 4, v3);
    GTE_RTPT();
    flags = q->m_18;
    s = p;
    p[0] = 0x09000000;
    p[1] = code;
    GTE_CFC2(flag, 31);
    if (!(flag & mask)) {
        GTE_SWC2(12, 8, s);
        GTE_SWC2(13, 16, s);
        GTE_SWC2(14, 24, s);
        GTE_LWC2(0, 0, v2);
        GTE_LWC2(1, 4, v2);
        GTE_RTPS();
        {
            u_long a = q->m_10;
            u_long b = q->m_0C;
            u16 c = q->m_14;
            u16 d = q->m_16;

            p[5] = a;
            p[3] = b;
            ((u16 *)p)[18] = c;
            ((u16 *)p)[14] = d;
            ((u16 *)p)[11] += 0x20;
        }
        GTE_CFC2(flag, 31);
        if (!(flag & mask)) {
            int otz;
            int bias;

            GTE_SWC2(14, 32, s);
            GTE_AVSZ4();
            bias = flags << 19;
            bias &= 0xC0000000;
            bias >>= 25;
            GTE_MFC2(otz, 7);
            z = bias + otz;
            if (z >= n - 5) {
                z = n - 6;
            }
            ADD_PRIM52(ot + z, p);
            p += 10;
        }
    }
    gPacketNext = (u8 *)p;
}

// The camera's lens (chunk_51's, the camera's 0x13C)
struct Lens52 {
    u8 m_00[0x14];
    int m_14;
    u8 m_18[4];
    int m_1C;
    u8 m_20[0x20];
    int m_40; // the vertical scale
};
// The camera (chunk_51's C51): its matrix, its inverse, its view matrix, its position
struct Cam52 {
    Mat52 m_00;
    Mat52 m_20;
    Mat52 m_40;
    u8 m_60[0x98];
    Vec52 m_F8;
    u8 m_104[0x38];
    Lens52 *m_13C;
};
// A model's shape: its points and its quad
struct Shp52 {
    u8 m_00[0x18];
    SVECTOR *m_18;
    MeshQuad *m_1C;
};
struct Mdl52 {
    u8 m_00[4];
    Shp52 *m_04;
};
extern "C" {
extern Cam52 *gCamera;          // the camera in use
extern short gSinCosTable[][2]; // cosines and sines by angle (4.12)
void func_80098E9C(Vec52 *v);
void func_80079DC0(Mdl52 *o, Mat52 *m);
}

static inline int Sin52(int a) {
    return gSinCosTable[a][1];
}

static inline int Cos52(int a) {
    return gSinCosTable[a][0];
}

// The matrix's second row and translation scaled by the lens (chunk_51's func_8007857C)
static inline void ScaleRow52(Mat52 *m, Lens52 *l) {
    m->m[1][0] = MULSHIFT((int)m->m[1][0], l->m_40, 12);
    m->m[1][1] = MULSHIFT((int)m->m[1][1], l->m_40, 12);
    m->m[1][2] = MULSHIFT((int)m->m[1][2], l->m_40, 12);
    m->t.y = MULSHIFT(m->t.y, l->m_40, 12);
}

// The numerator read into a local before the first shifted denominator, and the screen position
// sign-extended in a statement of its own, gave most registers (38 off before); the angle kept in
// the screen position's variable (`ofx >>= 16; sxy = ((sxy - ofx) << 2) & 0xFFF;`) its $a1, and
// MAC1-3 read and set one register at a time (GTE_MFC2 and GTE_CTC2, not GTE_GET_MAC and
// GTE_SET_TRANS) their $v1, $a0, $v0. The OPAQUE(k) before GTE_SET_ROT_VA is an insn of its own
// between the last MULSHIFT and the rotation: local alloc widens a value's life by its neighbours
// (room for sched2), and without it the MULSHIFT's unused temporary reached GTE_SET_ROT_VA's
// clobbers ($v1, $a0) and took $a3 for the original's $v1.
/* A sprite in 3D: the model's quad drawn facing the camera at m's position, turned by where it
 * lands on the screen, as bright as m faces the camera (nothing when it faces away). */
void func_80079DC0(Mdl52 *o, Mat52 *m) {
    int za, zb;
    Cam52 *c;
    Mat52 *ci;
    SVECTOR d;
    Vec52 n;
    Vec52 a;
    Vec52 b;
    Mat52 r;
    u8 col[4];
    int k;

    GTE_GET_ZSF(za, zb);
    c = gCamera;
    d.vx = (m->t.x - c->m_F8.x) >> 5;
    d.vy = (m->t.y - c->m_F8.y) >> 5;
    d.vz = (m->t.z - c->m_F8.z) >> 5;
    n.x = d.vx;
    n.y = d.vy;
    n.z = d.vz;
    ci = &c->m_20;
    func_80098E9C(&n);
    {
        int x = m->m[0][2];
        int y = m->m[1][2];
        int z = m->m[2][2];

        a.x = x;
        a.y = y;
        a.z = z;
    }
    {
        int x = ci->m[0][2];
        int y = ci->m[1][2];
        int z = ci->m[2][2];

        b.x = x;
        b.y = y;
        b.z = z;
    }
    k = ((n.x * a.x + n.y * a.y + n.z * a.z) >> 16) - 40;
    if (k < 0) {
        GTE_SET_ZSF(za, zb);
        return;
    }
    if (k >= 0x100) {
        k = 0xFF;
    }
    {
        Lens52 *l = gCamera->m_13C;
        int num = l->m_1C << 16;
        int h = l->m_14 << 11;
        int z3 = num / ((l->m_14 << 12) + h);
        int z4 = num / (l->m_14 << 13);
        int flag;
        int sxy, ofx;
        int x, y, z;

        GTE_CTC2(z3, 29);
        GTE_CTC2(z4, 30);
        GTE_SET_ROT_V(&gCamera->m_40);
        GTE_CTC2(0, 5);
        GTE_CTC2(0, 6);
        GTE_CTC2(0, 7);
        GTE_LWC2(0, 0, &d);
        GTE_LWC2(1, 4, &d);
        GTE_RTPS();
        GTE_CFC2(flag, 31);
        if (flag & 0x7FC7E000) {
            GTE_SET_ZSF(za, zb);
            return;
        }
        GTE_MFC2(sxy, 14);
        GTE_CFC2(ofx, 24);
        ofx >>= 16;
        sxy = (short)sxy;
        sxy = ((sxy - ofx) << 2) & 0xFFF;
        GTE_MFC2(x, 25);
        GTE_MFC2(y, 26);
        GTE_MFC2(z, 27);
        GTE_CTC2(x, 5);
        GTE_CTC2(y, 6);
        GTE_CTC2(z, 7);
        r.m[0][0] = Sin52(sxy);
        r.m[0][1] = Cos52(sxy);
        r.m[0][2] = 0;
        r.m[1][0] = Cos52(sxy);
        r.m[1][1] = -Sin52(sxy);
        r.m[1][2] = 0;
        r.m[2][0] = 0;
        r.m[2][1] = 0;
        r.m[2][2] = 0x1000;
        ScaleRow52(&r, l);
        OPAQUE(k);
        GTE_SET_ROT_VA(&r);
        {
            u8 *pc = col;
            u8 v;

            pc[3] = 0x2E;
            v = k;
            pc[0] = v;
            pc[1] = v;
            pc[2] = v;
        }
        func_80079C50(o->m_04->m_1C, o->m_04->m_18, *(u_long *)col);
    }
    GTE_SET_ZSF(za, zb);
}
