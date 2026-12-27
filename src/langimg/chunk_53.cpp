#include "common.h"
#include "gte.h"
#include "match.h"
#include "mulshift.h"
#include "langimg/cobjet.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"

/* The game's code built with GCC 2.91.66, mostly GTE code marked
 * hand-written (docs/matching/issue-54-langimg-chunk53.md). */

extern "C" {
struct Vec53 {
    int x, y, z;
};
// A model's data: its count at 0xA (a power of two), its codes at 0xC
struct Data53 {
    u8 m_00[0xA];
    u8 m_0A;
    u8 m_0B;
    int m_0C;
    int m_10;
    u8 m_14[0xC];
    int m_20;
};
// A model's description
struct Desc53 {
    short m_00; // the faces' count
    u8 m_02[2];
    short m_04;
    u8 m_06; // flags: 2, 4
    u8 m_07[0x11];
    int m_18;
    int m_1C;
    u8 m_20[8];
    Data53 *m_28;
};
// A flat textured quad face (0x1C bytes): its four vertices' indices, its
// packet's words, and its flags
struct FaceF53 {
    u32 m_00; // the first two vertices
    u32 m_04; // the last two
    u32 m_08; // the colour and code
    int m_0C; // the first UV and the CLUT (from D_800C88FC)
    int m_10; // the second and the page
    u16 m_14; // the fourth
    u16 m_16; // the third
    u32 m_18; // flags, as Face53's
};
// A model to draw
struct Obj53 {
    short m_00;
    u8 m_02[2];
    Desc53 *m_04;
    int m_08;
    u16 m_0C; // the Z averages' scale factors
    u16 m_0E;
    u16 m_10[1]; // its codes: a kind in the low 6 bits, a count above
    u8 m_12[6];
    SVECTOR *m_18; // the vertices
    FaceF53 *m_1C; // the faces
};

extern int D_800C8904;
void func_8007ED28(MATRIX *e, Vec53 *v, int a, int b, int c);
void func_8007C1B8(MATRIX *e, int a);
int SetSp(int sp);
void func_8007C780(Obj53 *o);
void func_8007BFB0(Obj53 *o);
void func_8007BD1C(FaceF53 *f, SVECTOR *v, int n);
void func_8007C4EC(FaceF53 *f, SVECTOR *v, int n);
// A shaded quad face: FaceF53 with its four colours through a pointer at 8
struct FaceQ53 {
    u32 m_00;
    u32 m_04;
    u32 *m_08; // the four colours (and the code)
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void func_8007B3C0(FaceQ53 *f, SVECTOR *v, int n);
void func_8007B870(FaceQ53 *f, SVECTOR *v, int n);
typedef void (*Draw53)(int a, int b, int n, int c);
extern int D_800C896C; // the drawing functions (func_8007C780's), declared small as D_800C8908
typedef void (*DrawF53)(FaceF53 *f, SVECTOR *v, int n);
// The drawing loops by kind (func_8007BFB0's). Declared small, so its address
// is one la: as a table GCC splits it, the high half in another register
extern int D_800C8908;
void func_8007F21C(u8 *p, u32 c);
// A face, as copied to the scratchpad
struct Face28 {
    int m[7];
};
void ClearOTagR(int *ot, int n);

void func_8007C428(Obj53 *o, MATRIX *e, int d);
void func_8007C978(FaceF53 *f, SVECTOR *v, int n, s8 *c);
}

// The GTE's operations as these drawing loops issue them, without the two
// nops of GTE_RTPT: the original puts its own instructions there
#define GTE_RTPT_N() __asm__ volatile(".word 0x4A280030")
#define GTE_AVSZ3_N() __asm__ volatile(".word 0x4B58002D")
#define GTE_RTPS_N() __asm__ volatile(".word 0x4A180001")
// The three vertices loaded one word per asm: each pointer is then used twice,
// which weighs it for the register allocator as the original's (one asm for
// the six gave the vertex pointers rotated registers)
#define GTE_LDV3(a, b, c) \
    ({ \
        GTE_LWC2(0, 0, a); \
        GTE_LWC2(1, 4, a); \
        GTE_LWC2(2, 0, b); \
        GTE_LWC2(3, 4, b); \
        GTE_LWC2(4, 0, c); \
        GTE_LWC2(5, 4, c); \
    })
// The screen coordinates stored the same way, one swc2 per asm (func_8007BD1C's
// store pointer only gets the original's register so)
#define GTE_STSXY3(p, a, b, c) \
    ({ \
        GTE_SWC2(12, a, p); \
        GTE_SWC2(13, b, p); \
        GTE_SWC2(14, c, p); \
    })
// ui.h's ADD_PRIM_E: a statement expression, since GCC counts a
// do { } while (0) as a loop, which weighs the entry's registers
#define ADD_PRIM53(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

extern "C" {
// A face of a model (0x1C bytes): its three vertices' indices, its packet's
// words, and its flags
struct Face53 {
    u32 m_00; // the first two vertices
    u16 m_04; // the third
    u16 m_06;
    u32 m_08; // the colour and code
    int m_0C; // the first UV and the CLUT (from D_800C88FC)
    int m_10; // the second and the page
    u16 m_14; // the third
    u16 m_16;
    u32 m_18; // flags: bits 11-12 the depth's bias, in 32 entries (signed), 30 two-sided
};
extern int D_800C88FC;
void func_8007BB24(Face53 *f, SVECTOR *v, int n);
// A shaded face: its three colours through a pointer at 8
struct FaceG53 {
    u32 m_00;
    u16 m_04;
    u16 m_06;
    u32 *m_08; // the three colours (and the code)
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void func_8007B664(FaceG53 *f, SVECTOR *v, int n);
void func_8007CC3C(Face53 *f, SVECTOR *v, int n, s8 *c);
void func_8007CEB4(FaceG53 *f, SVECTOR *v, int n, s8 *c);
}

/* A model's shaded quads (POLY_G4) behind a draw mode (its transparency from
 * the face's flags) projected, culled and added to the ordering table;
 * semi-transparent faces get their colours halved. */
void func_8007B3C0(FaceQ53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 12;

    if (used + n * 8 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceQ53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        int len;
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        len = gOtBuffer->m_len;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            u32 c0, c1, c2, c3;
            int fl, z, m, s;
            int k;
            u32 *col;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p + 2;
            p[0] = 0xA000000;
            p[2] = 0;
            p[1] = (k & 0x60) + 0xE1000600;
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            col = f->m_08;
            c0 = col[0];
            c1 = col[1];
            c2 = col[2];
            c3 = col[3];
            GTE_CFC2(m, 31);
            if (m & mask) {
                continue;
            }
            GTE_SWC2(14, 32, q);
            if (s < 0) {
                GTE_NCLIP();
                GTE_MFC2(m, 24);
                if (m >= -12) {
                    if ((k >> 30) & 1) {
                        if (k & 0x80) {
                            c0 = (c0 >> 1) + 0x1D000000;
                            c1 >>= 1;
                            c2 >>= 1;
                            c3 >>= 1;
                        }
                    } else {
                        continue;
                    }
                }
            }
            GTE_AVSZ4();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;

                q[1] = c0;
                q[3] = c1;
                q[5] = c3;
                q[7] = c2;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 11;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded textured triangles (POLY_GT3) projected, culled and added
 * to the ordering table: func_8007BB24's loop with three colours. */
void func_8007B664(FaceG53 *f, SVECTOR *v, int n) {
    u32 *p = (u32 *)gPacketNext;
    int used = (u8 *)p - gPacketStart + 4;

    if (used + n * 9 < gPacketSize) {
        int mask = 0x7FC7E000;
        FaceG53 *g = f;
        u32 i = g->m_00;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *c = v + g->m_04;

        for (; n != 0; n--) {
            int fl, z;
            u32 k;
            u32 *col;
            u32 *q;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            i = g->m_00;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            col = f->m_08;
            {
                u32 c0 = col[0];
                u32 c1 = col[1];
                u32 c2 = col[2];

                GTE_CFC2(fl, 31);
                if (fl & mask) {
                    continue;
                }
                GTE_NCLIP();
                q = p;
                p[0] = 0x9000000;
                p[7] = c2;
                p[1] = c0;
                p[4] = c1;
            }
            if (!((k >> 30) & 1)) {
                GTE_MFC2(fl, 24);
                if (fl < 0) {
                    continue;
                }
            }
            GTE_STSXY3(q, 8, 20, 32);
            GTE_AVSZ3_N();
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv2 = f->m_14;
                int oz;
                int bz;

                p[3] = uv0;
                bz = (int)((k << 19) & 0xC0000000) >> 25;
                p[6] = uv1;
                *(u16 *)&p[9] = uv2;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 10;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded textured quads (POLY_GT4): func_8007BD1C's loop with four
 * colours. */
void func_8007B870(FaceQ53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 4;

    if (used + n * 7 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceQ53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            u32 c0, c1, c2, c3;
            int fl, z, m, s;
            u32 k;
            u32 *col;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p;
            p[0] = 0xC000000;
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv3 = f->m_14;
                u16 uv2 = f->m_16;
                p[3] = uv0;
                p[6] = uv1;
                *(u16 *)&p[12] = uv3;
                *(u16 *)&p[9] = uv2;
            }
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 20, 32);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            col = f->m_08;
            {
                c0 = col[0];
                c1 = col[1];
                c2 = col[2];
                c3 = col[3];

                GTE_CFC2(m, 31);
                if (m & mask) {
                    continue;
                }
                GTE_SWC2(14, 44, q);
                if (!((k >> 30) & 1)) {
                    if (s < 0) {
                        GTE_NCLIP();
                        GTE_MFC2(m, 24);
                        if (m >= -12) {
                            continue;
                        }
                    }
                }
                GTE_AVSZ4();
                {
                    int oz;
                    int bz = (int)((k << 19) & 0xC0000000) >> 25;
                    p[1] = c0;
                    p[4] = c1;
                    p[7] = c3;
                    p[10] = c2;
                    GTE_MFC2(oz, 7);
                    z = bz + oz;
                }
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 13;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's flat textured triangles (POLY_FT3) projected, culled and added
 * to the ordering table. The face list is read one face ahead (the next
 * face's vertex pointers computed while the GTE projects), the screen
 * coordinates stored through a copy of the packet pointer (`q = p` after the
 * nclip), and the depth limit written in the test (`len - 5`, which
 * -fmove-all-movables hoists to a saved register). */
void func_8007BB24(Face53 *f, SVECTOR *v, int n) {
    u32 *p = (u32 *)gPacketNext;
    int used = (u8 *)p - gPacketStart + 4;

    if (used + n * 7 < gPacketSize) {
        int mask = 0x7FC7E000;
        Face53 *g = f;
        u32 i = g->m_00;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *c = v + g->m_04;

        for (; n != 0; n--) {
            int fl, z;
            u32 col, k;
            u32 *q;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            i = g->m_00;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            col = f->m_08;
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p;
            p[0] = 0x7000000;
            p[1] = col;
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv2 = f->m_14;
                p[3] = uv0;
                p[5] = uv1;
                *(u16 *)&p[7] = uv2;
            }
            if (!((k >> 30) & 1)) {
                GTE_MFC2(fl, 24);
                if (fl < 0) {
                    continue;
                }
            }
            GTE_STSXY3(q, 8, 16, 24);
            GTE_AVSZ3_N();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 8;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's flat textured quads (POLY_FT4) projected, culled and added to the
 * ordering table: the first three vertices through rtpt, the fourth through
 * rtps, a quad culled when both its halves face away (unless two-sided). */
void func_8007BD1C(FaceF53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 4;

    if (used + n * 9 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceF53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            int fl, z, m, s;
            u32 k;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            p[0] = 0x9000000;
            p[1] = f->m_08;
            q = p;
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv3 = f->m_14;
                u16 uv2 = f->m_16;
                p[3] = uv0;
                p[5] = uv1;
                *(u16 *)&p[9] = uv3;
                *(u16 *)&p[7] = uv2;
            }
            GTE_CFC2(m, 31);
            if (m & mask) {
                continue;
            }
            GTE_SWC2(14, 32, q);
            if (!((k >> 30) & 1)) {
                if (s < 0) {
                    GTE_NCLIP();
                    GTE_MFC2(m, 24);
                    if (m >= -12) {
                        continue;
                    }
                }
            }
            GTE_AVSZ4();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 10;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model drawn from its codes (func_8007C354's, without flag 2): the Z
 * averages' scale factors set from the model, its vertices and faces copied
 * to the scratchpad when they fit (and the model isn't the one copied last),
 * the codes run through the table D_800C8908 (at most 25), the factors put
 * back and the model's colour applied to the packets drawn (func_8007F21C)
 * unless it's neutral. */
void func_8007BFB0(Obj53 *o) {
    u8 *pk = (u8 *)gPacketNext;
    int z3, z4, k, n, nv, sz, same;
    Desc53 *d;
    SVECTOR *v;
    FaceF53 *f;
    u16 *p;
    u16 *c;

    GTE_GET_ZSF(z3, z4);
    GTE_CTC2(o->m_0C, 29);
    GTE_CTC2(o->m_0E, 30);
    d = o->m_04;
    v = (SVECTOR *)d->m_18;
    nv = d->m_04;
    f = (FaceF53 *)d->m_1C;
    sz = nv * 8;
    c = o->m_10;
    if (sz < 0x378) {
        int *s = (int *)v;
        int *t = (int *)0x1F800000;
        int nf;

        same = D_800C8904 == (int)o;
        v = (SVECTOR *)0x1F800000;
        if (!same) {
            int i;

            D_800C8904 = (int)o;
            i = nv;
            do {
                int a = s[0];
                int b = s[1];

                s += 2;
                t[0] = a;
                t[1] = b;
                t += 2;
            } while (--i);
        }
        nf = d->m_00;
        if ((u32)(nf * 28 + sz) < 0x378) {
            Face28 *fs = (Face28 *)f;
            Face28 *ft;

            f = (FaceF53 *)(sz + 0x1F800000);
            ft = (Face28 *)f;
            if (!same) {
                int i = nf;

                do {
                    *ft++ = *fs++;
                } while (--i);
            }
        }
    }
    p = c;
    k = 25;
    while ((n = *p++)) {
        DrawF53 g = ((DrawF53 *)&D_800C8908)[n & 0x3F];

        n >>= 6;
        if (g) {
            g(f, v, n);
        }
        f = (FaceF53 *)((u8 *)f + n * 28);
        if (!--k) {
            break;
        }
    }
    GTE_SET_ZSF(z3, z4);
    if (D_800C8900 != 0x808080) {
        func_8007F21C(pk, D_800C8900);
    }
}

// The scratchpad's matrix: the camera's view times a model's
#define SCRATCH_MAT53 ((MATRIX *)0x1F8003E0)

// Matched in group 3ai by porting chunk_38's/chunk_64's eye-relative translation (VecSub40,
// VecSub64): pointer locals to the two translations and the six loads first, written out in
// the block (through an inline taking &d, &d stays in a register). The rotation from the
// scratchpad: each `lw` an asm of its own with the address as a constant operand (reload
// builds the address afresh per asm, alternating $t2/$t1), the words at 8 and 12 in one asm
// (one register for both). The asm stands in for a macro of the original; the C forms (one
// asm for all five, or the words read in C) keep $s2 or fold the address into the loads.
#define LW53(r, o, p) __asm__ volatile("lw $" #r ", " #o "(%0)" : : "r"(p) : "$2", "$3")
#define LW53_2(r, o, q, k, p) \
    __asm__ volatile("lw $" #r ", " #o "(%0)\n\tlw $" #q ", " #k "(%0)" : : "r"(p) : "$2", "$3")
#define CTC53(r, c) __asm__ volatile("ctc2 $" #r ", $" #c)
void func_8007C1B8(MATRIX *e, int scale) {
    Camera *c = gCamera;
    MATRIX *sm = SCRATCH_MAT53;
    Vec53 d;
    int x, y, z;

    MatMul(&c->m_view, e, sm);
    {
        Vec53 *mt = (Vec53 *)e->t;
        Vec53 *et = (Vec53 *)c->m_view.t;
        long ax = mt->x;
        long ay = mt->y;
        long az = mt->z;
        long bx = et->x;
        long by = et->y;
        long bz = et->z;

        ax -= bx;
        ay -= by;
        az -= bz;
        d.x = ax;
        d.y = ay;
        d.z = az;
    }
    VecRotateGte((Vector3 *)&d, (Vector3 *)SCRATCH_MAT53->t);
    if (scale == 0x80000) {
        x = sm->t[0] >> 5;
        y = sm->t[1] >> 5;
        z = sm->t[2] >> 5;
    } else {
        x = MULSHIFT(sm->t[0], scale, 24);
        y = MULSHIFT(sm->t[1], scale, 24);
        z = MULSHIFT(sm->t[2], scale, 24);
    }
    LW53(2, 0, SCRATCH_MAT53);
    LW53(3, 4, SCRATCH_MAT53);
    CTC53(2, 0);
    CTC53(3, 1);
    LW53_2(2, 8, 3, 12, SCRATCH_MAT53);
    CTC53(2, 2);
    LW53(2, 16, SCRATCH_MAT53);
    CTC53(3, 3);
    CTC53(2, 4);
    GTE_SET_TRANS(x, y, z);
}

void func_8007C354(int *model, MATRIX *e) {
    Obj53 *o = (Obj53 *)model;
    int sp;

    if (o->m_04->m_06 & 4) {
        Vec53 v;

        v.x = e->t[0];
        v.y = e->t[1];
        v.z = e->t[2];

        func_8007ED28(e, &v, o->m_04->m_18, o->m_04->m_28->m_20, o->m_04->m_04);
    }
    func_8007C1B8(e, o->m_08);
    sp = SetSp(0x1F8003F0);
    if (o->m_04->m_06 & 2) {
        D_800C8904 = 0;
        func_8007C780(o);
    } else {
        func_8007BFB0(o);
    }
    SetSp(sp);
}

void func_8007C428(Obj53 *o, MATRIX *e, int d) {
    int z3, z4, k, z;

    GTE_GET_ZSF(z3, z4);
    func_8007C1B8(e, d);
    k = (d >> 8) * gCamera->m_lens->m_14;
    z = gCamera->m_lens->m_1C << 16;
    GTE_SET_ZSF(z / (k * 3), z / (k * 4));
    func_8007BD1C(o->m_1C, o->m_18, o->m_00);
    GTE_SET_ZSF(z3, z4);
}

/* A model's flat quads (POLY_F4) behind a draw mode, as func_8007B3C0's with
 * one colour (halved for semi-transparent faces). */
void func_8007C4EC(FaceF53 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 12;

    if (used + n * 5 < gPacketSize) {
        u32 *p = p0;
        int mask;
        FaceF53 *g;
        u32 i;

        // the mask's halves around the face pointer's copy, as the original's:
        // the high half set first and hidden by OPAQUE, so CSE doesn't fold
        // the or into one constant (whose lui and ori GCC keeps together).
        // Combine puts the constant into the asm's input, so reload loads it
        // just before the asm: the OPAQUE goes before the copy to keep the
        // lui there
        mask = 0x7FC70000;
        OPAQUE(mask);
        g = f;
        mask |= 0xE000;
        i = g->m_00;
        u32 j = g->m_04;
        u_long *ot = gOt;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *d = v + (j & 0xFFFF);
        int len;
        SVECTOR *c;

        // the last vertex's offset computed in j's register, as the original's
        j >>= 16;
        j <<= 3;
        len = gOtBuffer->m_len;
        c = (SVECTOR *)((u8 *)v + j);

        for (; n != 0; n--) {
            int fl, z, m, s;
            int k;
            u32 *q;
            SVECTOR *e;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            e = d;
            GTE_RTPT_N();
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            d = v + (j & 0xFFFF);
            j >>= 16;
            j <<= 3;
            c = (SVECTOR *)((u8 *)v + j);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            q = p + 2;
            p[0] = 0x7000000;
            p[2] = 0;
            p[1] = (k & 0x60) + 0xE1000600;
            GTE_MFC2(s, 24);
            GTE_STSXY3(q, 8, 12, 16);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            {
                u32 col = f->m_08;

                p[3] = col;
                GTE_CFC2(m, 31);
                if (m & mask) {
                    continue;
                }
                GTE_SWC2(14, 20, q);
                if (s < 0) {
                    GTE_NCLIP();
                    GTE_MFC2(m, 24);
                    if (m > 0) {
                        if ((k >> 30) & 1) {
                            if (f->m_18 & 0x80) {
                                p[3] = (col >> 1) + 0x15000000;
                            }
                        } else {
                            continue;
                        }
                    }
                }
            }
            GTE_AVSZ4();
            {
                int oz;
                int bz = (int)((k << 19) & 0xC0000000) >> 25;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            if (z >= len - 5) {
                z = len - 6;
            }
            ADD_PRIM53(ot + z, p);
            p += 8;
        }
        gPacketNext = (u8 *)p;
    }
}

// A workaround, with the two register variables below: the first cull call through an inline
// that takes the codes' pointer as an argument and returns it. The original has the pointer's
// addiu in the call's delay slot, after the call's argument moves; called directly, the moves
// are emitted after every statement before the call, and the scheduler (all of priority 1, in
// luid order) puts the pointer first. The inline's moves come out ahead of the pointer's set.
static inline u16 *Begin53(Frustum *f, int n, u16 *r) {
    FrustumCullBegin(f, n);
    return r;
}

// The table's end is ot + (m * 4 - 1), so the count's register is the one stepped back.
void func_8007C780(Obj53 *o0) {
    // A workaround: the object's copy pinned to $v0 and the codes' pointer to $s2. Through the
    // inline, the returned pointer is a pseudo of its own that the loop's pointer doesn't share
    // (a saved register more), and the object's copy takes the pointer's register.
    register Obj53 *o asm("$2") = o0;
    int z3, z4, a, b, sh, n, m, c, k;
    Desc53 *d;
    register u16 *p asm("$18");
    int *ot;

    GTE_GET_ZSF(z3, z4);
    d = o->m_04;
    a = d->m_1C;
    b = d->m_18;
    p = Begin53((Frustum *)&gFrustumSmall, -1, o->m_10);
    FrustumSpheresVisible((Frustum *)&gFrustumSmall, d->m_28->m_10, d->m_28->m_0B,
                          (void *)0x1F800008, 16);
    FrustumCullEnd((Frustum *)&gFrustumSmall);
    n = d->m_28->m_0A;
    sh = 0;
    while (n) {
        n >>= 1;
        sh++;
    }
    m = 4 << sh;
    ot = (int *)gPacketNext;
    *(int *)0x1F800000 = sh + 2;
    gPacketNext = (u8 *)(ot + m * 4);
    *(int **)0x1F800004 = ot;
    ClearOTagR(ot, m * 4);
    {
        u32 *e = (u32 *)gOt + (gOtBuffer->m_len + gOtBuffer->m_margin);

        *ot = e[-6];
        e[-6] = (u32)(ot + (m * 4 - 1)) & 0xFFFFFF;
    }
    k = 25;
    c = d->m_28->m_0C;
    while ((n = *p++)) {
        Draw53 f = ((Draw53 *)&D_800C896C)[n & 0x3F];

        n >>= 6;
        if (f) {
            f(a, b, n, c);
        }
        a += n * 28;
        c += n * 2;
        if (!--k) {
            break;
        }
    }
    GTE_SET_ZSF(z3, z4);
}

/* A model's flat textured quads (POLY_FT4) seen from the camera's cell: a face
 * is drawn when its code's cell (its second byte) is visible in the
 * scratchpad's table, its UVs shifted down to a smaller mipmap by its depth
 * (when its flag 0x200 is set), its depth from its code's first byte.
 * What matched it: the face pointer a copy of the argument made after the
 * mask, the bias in the second flags' variable, the shift read before it, and
 * the table's index summed into it in one statement (all register choices). */
void func_8007C978(FaceF53 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int mask = 0x7FC7E000;
    FaceF53 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *d, *cc;
    u32 i, j;

    c -= 2;
    ot = *(u32 **)0x1F800004;
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    i = f->m_00;
    j = f->m_04;
    a = v + (i & 0xFFFF);
    b = v + (i >> 16);
    d = v + (j & 0xFFFF);
    j >>= 16;
    j <<= 3;
    cc = (SVECTOR *)((u8 *)v + j);
    for (; n != 0; n--) {
        int fl, m, lvl;
        u32 k;
        u32 col;
        u32 *q;
        FaceF53 *g;
        SVECTOR *e;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        e = d;
        GTE_RTPT_N();
        i = f->m_00;
        j = f->m_04;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        d = v + (j & 0xFFFF);
        j >>= 16;
        j <<= 3;
        cc = (SVECTOR *)((u8 *)v + j);
        GTE_CFC2(fl, 31);
        c += 2;
        if (fl & mask) {
            continue;
        }
        k = g->m_18;
        col = g->m_08;
        p[0] = 0x9000000;
        p[1] = col;
        q = p;
        GTE_AVSZ3_N();
        GTE_LWC2(0, 0, e);
        GTE_LWC2(1, 4, e);
        lvl = 0;
        if (k & 0x200) {
            GTE_MFC2(lvl, 7);
        }
        GTE_STSXY3(q, 8, 16, 24);
        GTE_RTPS_N();
        {
            int uv0 = g->m_0C;
            int uv1 = *(int *)&g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, uv3, msk, sh;

            GTE_CFC2(m, 31);
            GTE_SWC2(14, 32, q);
            lvl >>= 9;
            if (m & mask) {
                continue;
            }
            if (lvl >= 4) {
                lvl = 3;
            }
            clut = uv0 >> 16;
            uv0 >>= lvl;
            tp = uv1 >> 16;
            uv1 >>= lvl;
            uv2 >>= lvl;
            uv3 = uv2 >> 16;
            msk = (0xF0F0 >> lvl) | 0xF0F;
            uv0 &= msk;
            uv1 &= msk;
            uv2 &= msk;
            uv3 &= msk;
            ((u16 *)p)[11] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            sh = *(int *)0x1F800000;
            m = (int)((k << 19) & 0xC0000000) >> 30;
            ((u16 *)p)[10] = uv1;
            ((u16 *)p)[14] = uv3;
            ((u16 *)p)[18] = uv2;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM53(ot + m, p);
        }
        p += 10;
    }
    gPacketNext = (u8 *)p;
}

/* A model's flat textured triangles (POLY_FT3) seen from the camera's cell,
 * func_8007C978's loop with three vertices. Besides its shapes: the scratchpad
 * read through a pointer (its address is then one pseudo from the function's
 * start, which loses its register and is rebuilt in the loop as the
 * original's lui), the face pointer's copy declared at the top (so it, not
 * the face pointer, is CSE's name for the face and the loop makes no
 * pointers from it), and the first face's indices read twice. */
void func_8007CC3C(Face53 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    Face53 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *cc;
    u32 i;
    u32 j;
    Face53 *g = f;

    c -= 2;
    ot = (u32 *)spad[1];
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    a = v + (f->m_00 & 0xFFFF);
    b = v + (f->m_00 >> 16);
    cc = v + f->m_04;
    for (; n != 0; n--) {
        int fl, m, lvl;
        u32 k;
        u32 col;
        u32 *q;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        c += 2;
        GTE_RTPT_N();
        i = f->m_00;
        j = f->m_04;
        k = g->m_18;
        p[0] = 0x7000000;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        cc = v + j;
        q = p;
        GTE_CFC2(fl, 31);
        if (fl & mask) {
            continue;
        }
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, msk, sh;

            GTE_STSXY3(q, 8, 16, 24);
            GTE_AVSZ3_N();
            lvl = 0;
            col = g->m_08;
            p[1] = col;
            if (k & 0x200) {
                GTE_MFC2(lvl, 7);
            }
            lvl >>= 9;
            if (lvl >= 4) {
                lvl = 3;
            }
            clut = uv0 >> 16;
            uv0 >>= lvl;
            tp = uv1 >> 16;
            uv1 >>= lvl;
            uv2 >>= lvl;
            msk = (0xF0F0 >> lvl) | 0xF0F;
            uv0 &= msk;
            uv1 &= msk;
            uv2 &= msk;
            ((u16 *)p)[11] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            sh = spad[0];
            m = (int)((k << 19) & 0xC0000000) >> 30;
            ((u16 *)p)[10] = uv1;
            ((u16 *)p)[14] = uv2;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM53(ot + m, p);
        }
        p += 8;
    }
    gPacketNext = (u8 *)p;
}

/* A model's shaded textured triangles (POLY_GT3) seen from the camera's cell,
 * func_8007CC3C's loop with three colours and the mipmap always taken; the
 * packet's copy for the swc2s made after the flags' test (made before it, it
 * overlaps the flags and takes another register). */
void func_8007CEB4(FaceG53 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    FaceG53 *f = f0;
    u32 *p = (u32 *)gPacketNext;
    u32 *ot;
    SVECTOR *a, *b, *cc;
    u32 i;
    FaceG53 *g = f;

    c -= 2;
    ot = (u32 *)spad[1];
again:
    while (!vis[c[3]]) {
        f++;
        c += 2;
        if (--n == 0) {
            break;
        }
    }
    a = v + (f->m_00 & 0xFFFF);
    b = v + (f->m_00 >> 16);
    cc = v + f->m_04;
    for (; n != 0; n--) {
        int fl, m, lvl;
        u32 k;
        u32 *q;
        u32 *col;
        u32 c0, c1, c2;

        if (!vis[c[3]]) {
            goto again;
        }
        GTE_LDV3(a, b, cc);
        g = f;
        f = g + 1;
        c += 2;
        GTE_RTPT_N();
        i = f->m_00;
        k = g->m_18;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        cc = v + f->m_04;
        col = g->m_08;
        c0 = col[0];
        c1 = col[1];
        c2 = col[2];
        GTE_CFC2(fl, 31);
        if (fl & mask) {
            continue;
        }
        q = p;
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, msk, sh;

            p[0] = 0x9000000;
            p[1] = c0;
            p[4] = c1;
            p[7] = c2;
            GTE_STSXY3(q, 8, 20, 32);
            GTE_AVSZ3_N();
            GTE_MFC2(lvl, 7);
            lvl >>= 9;
            if (lvl >= 4) {
                lvl = 3;
            }
            clut = uv0 >> 16;
            uv0 >>= lvl;
            tp = uv1 >> 16;
            uv1 >>= lvl;
            uv2 >>= lvl;
            msk = (0xF0F0 >> lvl) | 0xF0F;
            uv0 &= msk;
            uv1 &= msk;
            uv2 &= msk;
            ((u16 *)p)[13] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            ((u16 *)p)[12] = uv1;
            ((u16 *)p)[18] = uv2;
            sh = spad[0];
            m = (int)((k << 19) & 0xC0000000) >> 30;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM53(ot + m, p);
        }
        p += 10;
    }
    gPacketNext = (u8 *)p;
}

/* The drawing functions by face kind and the UVs' and colour's words, this file's .data
 * (0x800C88FC); the tables defined under second names, read through the one-int
 * declarations above */
extern "C" {
void func_8007A6C4();
void func_8007A884();
void func_8007AA74();
void func_8007AC90();
void func_8007B164();
void func_8007AED0();
void func_8007D638();
void func_8007DBB8();
void func_8007D8B4();
void func_8007DE6C();
void func_8007E18C();
void func_8007E744();
void func_8007E408();
void func_8007E9E4();
void func_8007D434();
void func_8007D130();
}
int D_800C88FC = 0;
int D_800C8900 = 0x808080;
int D_800C8904 = 0;
void *D_800C8908_tab[25] __asm__("D_800C8908") = {0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  (void *)func_8007A6C4,
                                                  (void *)func_8007A884,
                                                  (void *)func_8007AA74,
                                                  (void *)func_8007AC90,
                                                  (void *)func_8007B164,
                                                  (void *)func_8007C4EC,
                                                  (void *)func_8007AED0,
                                                  (void *)func_8007B3C0,
                                                  (void *)func_8007BB24,
                                                  (void *)func_8007B664,
                                                  (void *)func_8007BD1C,
                                                  (void *)func_8007B870,
                                                  (void *)func_8007D638,
                                                  (void *)func_8007DBB8,
                                                  (void *)func_8007D8B4,
                                                  (void *)func_8007DE6C,
                                                  (void *)func_8007E18C,
                                                  (void *)func_8007E744,
                                                  (void *)func_8007E408,
                                                  (void *)func_8007E9E4};
void *D_800C896C_tab[25] __asm__("D_800C896C") = {0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  (void *)func_8007D434,
                                                  0,
                                                  0,
                                                  0,
                                                  (void *)func_8007CC3C,
                                                  (void *)func_8007CEB4,
                                                  (void *)func_8007C978,
                                                  (void *)func_8007D130,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  0};
