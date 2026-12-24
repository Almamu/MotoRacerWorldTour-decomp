#include "common.h"
#include "psyq.h"
#include "gte.h"

/* The game's code built with GCC 2.91.66 and -fmove-all-movables: the drawing
 * loops (docs/matching/issue-55-langimg-chunk54.md). func_8007F000 and
 * func_8007F21C, built with unsplit addresses, are in chunk_54b. */

extern "C" {
extern u8 *D_800C8C70; // the end of the primitives built this frame
}

// The GTE's operations as chunk_53's drawing loops issue them (chunk_53.cpp):
// one instruction per asm, no nops before rtpt, one before rtps
#define GTE_RTPT_N() __asm__ volatile(".word 0x4A280030")
#define GTE_RTPS_1() __asm__ volatile("nop\n\t.word 0x4A180001")
#define GTE_LDV3(a, b, c) \
    ({ \
        GTE_LWC2(0, 0, a); \
        GTE_LWC2(1, 4, a); \
        GTE_LWC2(2, 0, b); \
        GTE_LWC2(3, 4, b); \
        GTE_LWC2(4, 0, c); \
        GTE_LWC2(5, 4, c); \
    })
#define GTE_STSXY3(p, a, b, c) \
    ({ \
        GTE_SWC2(12, a, p); \
        GTE_SWC2(13, b, p); \
        GTE_SWC2(14, c, p); \
    })
#define ADD_PRIM54(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

#define GTE_RTPS_N() __asm__ volatile(".word 0x4A180001")
#define GTE_AVSZ3_N() __asm__ volatile(".word 0x4B58002D")

extern "C" {
// A shaded textured quad face: FaceF54 with its four colours through a pointer at 8
struct FaceQ54 {
    u32 m_00;
    u32 m_04;
    u32 *m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void func_8007D130(FaceQ54 *f, SVECTOR *v, int n, s8 *c);
}

/* A model's shaded textured quads (POLY_GT4) seen from the camera's cell, as
 * chunk_53's func_8007C978 with four colours (the last two swapped, as the
 * vertices). The UVs are copied into the packet first, then read again for the
 * mipmap. */
void func_8007D130(FaceQ54 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    FaceQ54 *f = f0;
    u32 *p = (u32 *)D_800C8C70;
    u32 *ot;
    SVECTOR *a, *b, *d, *cc;
    u32 i, j;
    FaceQ54 *g = f;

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
        u32 *q;
        u32 *col;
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
        k = g->m_18;
        GTE_CFC2(fl, 31);
        c += 2;
        if (fl & mask) {
            continue;
        }
        p[0] = 0xC000000;
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            u16 uv3 = g->m_14;
            u16 uv2 = g->m_16;

            q = p;
            p[3] = uv0;
            p[6] = uv1;
            *(u16 *)&p[12] = uv3;
            *(u16 *)&p[9] = uv2;
        }
        GTE_AVSZ3_N();
        GTE_LWC2(0, 0, e);
        GTE_LWC2(1, 4, e);
        lvl = 0;
        if (k & 0x200) {
            GTE_MFC2(lvl, 7);
        }
        GTE_STSXY3(q, 8, 20, 32);
        GTE_RTPS_N();
        col = g->m_08;
        {
            u32 c0 = col[0];
            u32 c1 = col[1];
            u32 c2 = col[2];
            u32 c3 = col[3];

            p[1] = c0;
            p[4] = c1;
            p[7] = c3;
            p[10] = c2;
        }
        {
            int uv0 = g->m_0C;
            int uv1 = g->m_10;
            int uv2 = *(int *)&g->m_14;
            int clut, tp, uv3, msk, sh;

            GTE_CFC2(m, 31);
            GTE_SWC2(14, 44, q);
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
            ((u16 *)p)[13] = tp;
            ((u16 *)p)[7] = clut;
            ((u16 *)p)[6] = uv0;
            sh = spad[0];
            m = (int)((k << 19) & 0xC0000000) >> 30;
            ((u16 *)p)[12] = uv1;
            ((u16 *)p)[18] = uv3;
            ((u16 *)p)[24] = uv2;
            m = ((m + 2) << sh) + c[0] * 4 + lvl;
            ADD_PRIM54(ot + m, p);
        }
        p += 13;
    }
    D_800C8C70 = (u8 *)p;
}

extern "C" {
// A quad face (0x1C bytes): its four vertices' indices, its colour, its flags
struct FaceF54 {
    u32 m_00;
    u32 m_04;
    u32 m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void func_8007D434(FaceF54 *f, SVECTOR *v, int n, s8 *c);
}

/* A model's flat quads (POLY_F4) seen from the camera's cell, as chunk_53's
 * func_8007C978 without the texture: the depth's bias only, no code. */
void func_8007D434(FaceF54 *f0, SVECTOR *v, int n, s8 *c) {
    s8 *vis = (s8 *)0x1F800008;
    int *spad = (int *)0x1F800000;
    int mask = 0x7FC7E000;
    FaceF54 *f = f0;
    u32 *p = (u32 *)D_800C8C70;
    u32 *ot;
    SVECTOR *a, *b, *d, *cc;
    u32 i, j;
    FaceF54 *g = f;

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
    i = f->m_00;
    j = f->m_04;
    a = v + (i & 0xFFFF);
    b = v + (i >> 16);
    d = v + (j & 0xFFFF);
    j >>= 16;
    j <<= 3;
    cc = (SVECTOR *)((u8 *)v + j);
    for (; n != 0; n--) {
        int fl, m, s;
        u32 k;
        u32 *q;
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
        k = g->m_18;
        a = v + (i & 0xFFFF);
        b = v + (i >> 16);
        d = v + (j & 0xFFFF);
        j >>= 16;
        j <<= 3;
        cc = (SVECTOR *)((u8 *)v + j);
        GTE_CFC2(fl, 31);
        if (fl & mask) {
            continue;
        }
        q = p;
        p[0] = 0x5000000;
        p[1] = g->m_08;
        GTE_MFC2(s, 24);
        GTE_STSXY3(q, 8, 12, 16);
        GTE_LWC2(0, 0, e);
        GTE_LWC2(1, 4, e);
        c += 2;
        GTE_RTPS_1();
        GTE_CFC2(m, 31);
        if (m & mask) {
            continue;
        }
        GTE_SWC2(14, 20, q);
        {
            int sh = spad[0];

            m = (int)((k << 19) & 0xC0000000) >> 30;
            m = (m + 2) << sh;
            ADD_PRIM54(ot + m, p);
        }
        p += 6;
    }
    D_800C8C70 = (u8 *)p;
}

extern "C" {
// A triangle face (0x1C bytes), as chunk_53's Face53
struct Face54 {
    u32 m_00;
    u16 m_04;
    u16 m_06;
    u32 m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
struct Ot54 {
    int m_00;
    int m_04;
    int m_08;
};
// The overlay's texture (D_800CBCA4): its CLUT at 2, its page at 6
struct Tex54b {
    u8 m_00[2];
    u16 m_02;
    u8 m_04[2];
    u16 m_06;
};
extern u8 *D_800C8C6C;
extern int D_800C8C78;
extern int D_800C88FC;
extern u32 *D_800CBDC0;
extern Ot54 *D_800CBDC4;
extern Tex54b *D_800CBCA4;
// A shaded triangle face (0x1C bytes): Face54 with its three colours through a pointer
struct FaceG54 {
    u32 m_00;
    u16 m_04;
    u16 m_06;
    u32 *m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void func_8007DBB8(FaceG54 *f, SVECTOR *v, int n);
// A shaded textured quad face (0x1C bytes): its four vertices' indices in pairs, its four
// colours through a pointer
struct FaceGQ54 {
    u32 m_00;
    u32 m_04;
    u32 *m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void func_8007DE6C(FaceGQ54 *f, SVECTOR *v, int n);
void func_8007E9E4(FaceGQ54 *f, SVECTOR *v, int n);
// A quad face (0x1C bytes): its four vertices' indices in pairs
struct Face4_54 {
    u32 m_00;
    u32 m_04;
    u32 m_08;
    int m_0C;
    int m_10;
    u16 m_14;
    u16 m_16;
    u32 m_18;
};
void func_8007D8B4(Face4_54 *f, SVECTOR *v, int n);
void func_8007E408(Face4_54 *f, SVECTOR *v, int n);
void func_8007E744(FaceG54 *f, SVECTOR *v, int n);
void func_8007D638(Face54 *f, SVECTOR *v, int n);
void func_8007E18C(Face54 *f, SVECTOR *v, int n);
}

#ifdef NON_MATCHING
/* A model's flat triangles (POLY_F3), each drawn twice as func_8007E18C's, a
 * face seen from behind kept when two-sided and its colour halved (plus 0x10
 * in the code byte: semi-transparent) with flag 0x80. Parked, 39 off, all
 * registers (0 out of place, the two empty delay slots included): the
 * original copies the second packet's pointer early (for its swc2s and the
 * second link) and the first's late; here the first's copy is early, which
 * moves the vertex pointers, the flags and both copies one register over.
 * Moving either copy's statement doesn't change it. */
void func_8007D638(Face54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 15;

    if (used + n * 4 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face54 *g = f;
        u32 i = g->m_00;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *c = v + g->m_04;
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, s;
            int k;
            u32 col;
            u32 *q;
            u32 *r;
            u32 *r2;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            r = p + 8;
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = c->pad;

                r2 = r;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[7] = pc;
            }
            i = g->m_00;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            q = p;
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            col = f->m_08;
            r[0] = 0x4000000;
            GTE_MFC2(s, 24);
            if (s < 0) {
                if ((k >> 30) & 1) {
                    if (k & 0x80) {
                        col = (col >> 1) + 0x10000000;
                    }
                } else {
                    continue;
                }
            }
            r2[1] = col;
            GTE_STSXY3(r2, 8, 12, 16);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_AVSZ3_N();
            {
                int oz;
                int bz;

                p[0] = 0x7000000;
                p[1] = 0x26808080;
                bz = (int)((k << 19) & 0xC0000000) >> 25;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                GTE_MFC2(oz, 7);
                z = bz + oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r2;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r + 5;
        }
        D_800C8C70 = (u8 *)p;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_54", func_8007D638);
#endif

#ifdef NON_MATCHING
// First draft, 131 off: the shape is the original's but GCC keeps v in $t9 (the original $s0) and
// hoists 0xC0000000 into a saved register (the original rebuilds it and the other tags in $s6, len
// - 5's spill register), which moves every register over.
/* A model's flat quads (POLY_F4), each drawn twice as func_8007D638's
 * triangles: culled when both halves face away unless two-sided, the colour
 * then halved (semi-transparent) with flag 0x80. */
void func_8007D8B4(Face4_54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 17;

    if (used + n * 5 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face4_54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
        SVECTOR *c = v + (g->m_04 & 0xFFFF);
        SVECTOR *d = v + (g->m_04 >> 16);
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, m, s;
            int k;
            u32 col;
            u32 *q;
            u32 *r;
            u32 *r2;
            u32 *r3;
            SVECTOR *e;

            GTE_LDV3(a, b, d);
            f = g;
            g = f + 1;
            e = c;
            GTE_RTPT_N();
            r = p + 10;
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = e->pad;
                u16 pd = d->pad;

                r2 = r;
                *(u16 *)&p[7] = pd;
                q = p;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[9] = pc;
            }
            i = g->m_00;
            j = g->m_04;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + (j & 0xFFFF);
            d = v + (j >> 16);
            r3 = r;
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            p[10] = 0x5000000;
            GTE_MFC2(s, 24);
            GTE_SWC2(12, 8, r3);
            GTE_SWC2(13, 12, r3);
            GTE_SWC2(14, 16, r3);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            col = f->m_08;
            r[1] = col;
            GTE_CFC2(m, 31);
            if (m & mask) {
                continue;
            }
            GTE_SWC2(14, 20, r3);
            GTE_SWC2(14, 32, q);
            if (s < 0) {
                GTE_NCLIP();
                GTE_MFC2(m, 24);
                if (m >= -12) {
                    if ((k >> 30) & 1) {
                        if (k & 0x80) {
                            r[1] = (col >> 1) + 0x14000000;
                        }
                    } else {
                        continue;
                    }
                }
            }
            GTE_AVSZ4();
            {
                int oz;

                p[0] = 0x9000000;
                z = (int)((k << 19) & 0xC0000000) >> 25;
                p[1] = 0x2E808080;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                GTE_MFC2(oz, 7);
                z += oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r2;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r + 6;
        }
        D_800C8C70 = (u8 *)p;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_54", func_8007D8B4);
#endif

#ifdef NON_MATCHING
// Registers only (9 off): the original keeps the second packet's copy (r2) apart from r to the end
// (p = r2 for the second link, then p = r + 7 from r); here CSE knows p, r and r2 equal there, so
// the second link's p is r's register and the end adds to p. The do { } while (0)s moved q, r and
// r2 to the original's registers (33 off before). No statement order or copy placement changes the
// end (sweep, permuter).
/* A model's shaded triangles (POLY_G3), each drawn twice as func_8007D638's
 * flat ones, the three colours through the face's pointer (all three halved
 * for a two-sided face seen from behind with flag 0x80). */
void func_8007DBB8(FaceG54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 15;

    if (used + n * 6 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceG54 *g = f;
        u32 i = g->m_00;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (i & 0xFFFF);
        SVECTOR *b = v + (i >> 16);
        SVECTOR *c = v + g->m_04;
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, s;
            int k;
            u32 *col;
            u32 c0, c1, c2;
            u32 *q;
            u32 *r;
            u32 *r2;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            q = p;
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = c->pad;

                r = p + 8;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[7] = pc;
            }
            do {
                i = g->m_00;
            } while (0);
            r2 = r;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            col = f->m_08;
            k = f->m_18;
            c0 = col[0];
            c1 = col[1];
            c2 = col[2];
            r[0] = 0x6000000;
            r[1] = c0;
            r[3] = c1;
            r[5] = c2;
            GTE_MFC2(s, 24);
            if (s < 0) {
                if ((k >> 30) & 1) {
                    if (k & 0x80) {
                        r[1] = (c0 >> 1) + 0x18000000;
                        r[3] = c1 >> 1;
                        r[5] = c2 >> 1;
                    }
                } else {
                    continue;
                }
            }
            GTE_STSXY3(r2, 8, 16, 24);
            do {
                GTE_STSXY3(q, 8, 16, 24);
            } while (0);
            GTE_AVSZ3_N();
            {
                int oz;

                z = (int)((k << 19) & 0xC0000000) >> 25;
                p[0] = 0x7000000;
                p[1] = 0x26808080;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                GTE_MFC2(oz, 7);
                z += oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r2;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r + 7;
        }
        D_800C8C70 = (u8 *)p;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_54", func_8007DBB8);
#endif

#ifdef NON_MATCHING
// First draft, 74 off: func_8007DBB8's end (p = r + 9 from r after p = r2) and the registers it
// moves, the second packet's pointer computed after the vertices' pads (the original's before).
/* A model's shaded quads (POLY_G4), each drawn twice as func_8007D8B4's flat
 * ones, the four colours through the face's pointer. */
void func_8007DE6C(FaceGQ54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 17;

    if (used + n * 8 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceGQ54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
        SVECTOR *c = v + (g->m_04 & 0xFFFF);
        SVECTOR *d = v + (g->m_04 >> 16);
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, m, s;
            int k;
            u32 *col;
            u32 c0, c1, c2, c3;
            u32 *q;
            u32 *r;
            u32 *r2;
            SVECTOR *e;

            GTE_LDV3(a, b, d);
            f = g;
            g = f + 1;
            e = c;
            GTE_RTPT_N();
            r = p + 10;
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = e->pad;
                u16 pd = d->pad;

                r2 = r;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[9] = pc;
                *(u16 *)&p[7] = pd;
            }
            i = g->m_00;
            j = g->m_04;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + (j & 0xFFFF);
            d = v + (j >> 16);
            q = p;
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            k = f->m_18;
            p[10] = 0x8000000;
            GTE_MFC2(s, 24);
            GTE_STSXY3(r2, 8, 16, 24);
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
            GTE_SWC2(14, 32, r2);
            GTE_SWC2(14, 32, q);
            if (s < 0) {
                GTE_NCLIP();
                GTE_MFC2(m, 24);
                if (m >= -12) {
                    if ((k >> 30) & 1) {
                        if (k & 0x80) {
                            c0 = (c0 >> 1) + 0x1C000000;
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

                z = (int)((k << 19) & 0xC0000000) >> 25;
                r2[1] = c0;
                r2[3] = c1;
                r2[5] = c3;
                r2[7] = c2;
                p[0] = 0x9000000;
                p[1] = 0x2E808080;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                GTE_MFC2(oz, 7);
                z += oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r2;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r + 9;
        }
        D_800C8C70 = (u8 *)p;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_54", func_8007DE6C);
#endif

/* A model's flat textured triangles (POLY_FT3), each drawn twice: the face's
 * own packet (culled when it faces away, unless two-sided) and under it a
 * semi-transparent POLY_FT3 with D_800CBCA4's CLUT and page, its UVs from the
 * vertices' pad words, both at the same clamped depth. */
void func_8007E18C(Face54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 15;

    if (used + n * 7 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face54 *g = f;
        u32 i;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
        SVECTOR *c = v + g->m_04;
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, s;
            u32 k;
            u32 col;
            u32 *q;
            u32 *r;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = c->pad;

                q = p;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[7] = pc;
            }
            i = g->m_00;
            r = p + 8;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            k = f->m_18;
            col = f->m_08;
            r[0] = 0x7000000;
            r[1] = col;
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv2 = f->m_14;

                r[3] = uv0;
                r[5] = uv1;
                *(u16 *)&r[7] = uv2;
            }
            if (!((k >> 30) & 1)) {
                GTE_MFC2(s, 24);
                if (s < 0) {
                    continue;
                }
            }
            GTE_STSXY3(r, 8, 16, 24);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_AVSZ3_N();
            {
                int oz;

                p[0] = 0x7000000;
                p[1] = 0x26808080;
                z = (int)((k << 19) & 0xC0000000) >> 25;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                GTE_MFC2(oz, 7);
                z += oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p += 8;
        }
        D_800C8C70 = (u8 *)p;
    }
}

#ifdef NON_MATCHING
// First draft, 169 off: the shape is the original's; registers and the spills differ (the original
// spills the texture page, the CLUT, len - 5 and the first nclip's result, keeping three copies of
// the second packet's pointer as func_8007DBB8's).
/* A model's flat textured quads (POLY_FT4), each drawn twice as func_8007E18C
 * draws its triangles: culled when both halves face away (unless two-sided). */
void func_8007E408(Face4_54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 17;

    if (used + n * 9 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face4_54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
        SVECTOR *c = v + (g->m_04 & 0xFFFF);
        SVECTOR *d = v + (g->m_04 >> 16);
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, m, s;
            u32 k;
            u32 *q;
            u32 *r;
            u32 *r2;
            u32 *r3;
            SVECTOR *e;

            GTE_LDV3(a, b, d);
            f = g;
            g = f + 1;
            e = c;
            GTE_RTPT_N();
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = e->pad;
                u16 pd = d->pad;

                q = p;
                r = p + 10;
                r2 = r;
                r3 = r;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[9] = pc;
                *(u16 *)&p[7] = pd;
            }
            i = g->m_00;
            j = g->m_04;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + (j & 0xFFFF);
            d = v + (j >> 16);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            k = f->m_18;
            p[10] = 0x9000000;
            r[1] = f->m_08;
            GTE_MFC2(s, 24);
            GTE_STSXY3(r3, 8, 16, 24);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_LWC2(0, 0, e);
            GTE_LWC2(1, 4, e);
            GTE_RTPS();
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv2 = f->m_14;
                u16 uv3 = f->m_16;

                r[3] = uv0;
                r[5] = uv1;
                *(u16 *)&r[9] = uv2;
                *(u16 *)&r[7] = uv3;
            }
            GTE_CFC2(m, 31);
            if (m & mask) {
                continue;
            }
            GTE_SWC2(14, 32, r3);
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

                p[0] = 0x9000000;
                p[1] = 0x2E808080;
                z = (int)((k << 19) & 0xC0000000) >> 25;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                GTE_MFC2(oz, 7);
                z += oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r2;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r + 10;
        }
        D_800C8C70 = (u8 *)p;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_54", func_8007E408);
#endif

/* A model's shaded textured triangles (POLY_GT3), each drawn twice as
 * func_8007E18C draws its flat ones: under it the overlay's semi-transparent
 * POLY_FT3. */
void func_8007E744(FaceG54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 17;

    if (used + n * 7 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceG54 *g = f;
        u32 i;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
        SVECTOR *c = v + g->m_04;
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, s;
            u32 k;
            u32 *col;
            u32 c0, c1, c2;
            u32 *q;
            u32 *r;

            GTE_LDV3(a, b, c);
            f = g;
            g = f + 1;
            GTE_RTPT_N();
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = c->pad;

                q = p;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[7] = pc;
            }
            i = g->m_00;
            r = p + 8;
            k = f->m_18;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + g->m_04;
            col = f->m_08;
            c0 = col[0];
            c1 = col[1];
            c2 = col[2];
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            r[0] = 0x9000000;
            r[1] = c0;
            r[4] = c1;
            r[7] = c2;
            if (!((k >> 30) & 1)) {
                GTE_MFC2(s, 24);
                if (s < 0) {
                    continue;
                }
            }
            GTE_SWC2(12, 8, r);
            GTE_SWC2(13, 20, r);
            GTE_SWC2(14, 32, r);
            GTE_STSXY3(q, 8, 16, 24);
            GTE_AVSZ3_N();
            {
                int oz;

                p[0] = 0x7000000;
                p[1] = 0x26808080;
                z = (int)((k << 19) & 0xC0000000) >> 25;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                {
                    int uv0 = D_800C88FC + f->m_0C;
                    int uv1 = f->m_10;
                    u16 uv2 = f->m_14;

                    r[3] = uv0;
                    r[6] = uv1;
                    *(u16 *)&r[9] = uv2;
                }
                GTE_MFC2(oz, 7);
                z += oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p += 10;
        }
        D_800C8C70 = (u8 *)p;
    }
}

#ifdef NON_MATCHING
// Registers only (16 off): func_8007DBB8's end (the original adds the next packet's offset to r,
// not to p after p = r2), and q, r and r2 one register over.
/* A model's shaded textured quads (POLY_GT4), each drawn twice as
 * func_8007E408 draws its flat ones, the four colours through the face's
 * pointer. */
void func_8007E9E4(FaceGQ54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)D_800C8C70;
    int used = (u8 *)p0 - D_800C8C6C + 20;

    if (used + n * 9 < D_800C8C78) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceGQ54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = D_800CBDC4->m_04;
        u32 *ot = D_800CBDC0;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
        SVECTOR *c = v + (g->m_04 & 0xFFFF);
        SVECTOR *d = v + (g->m_04 >> 16);
        u16 clut = t->m_02;
        u16 tp = t->m_06 + 0x20;

        for (; n != 0; n--) {
            int fl, z, m, s;
            u32 k;
            u32 *col;
            u32 c0, c1, c2, c3;
            u32 *q;
            u32 *r;
            u32 *r2;
            SVECTOR *e;

            GTE_LDV3(a, b, d);
            f = g;
            g = f + 1;
            e = c;
            GTE_RTPT_N();
            q = p;
            r = p + 10;
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = e->pad;
                u16 pd = d->pad;

                r2 = r;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[9] = pc;
                *(u16 *)&p[7] = pd;
            }
            i = g->m_00;
            j = g->m_04;
            a = v + (i & 0xFFFF);
            b = v + (i >> 16);
            c = v + (j & 0xFFFF);
            d = v + (j >> 16);
            GTE_CFC2(fl, 31);
            if (fl & mask) {
                continue;
            }
            GTE_NCLIP();
            k = f->m_18;
            p[10] = 0xC000000;
            {
                int uv0 = D_800C88FC + f->m_0C;
                int uv1 = f->m_10;
                u16 uv2 = f->m_14;
                u16 uv3 = f->m_16;

                r[3] = uv0;
                r[6] = uv1;
                *(u16 *)&r[12] = uv2;
                *(u16 *)&r[9] = uv3;
            }
            GTE_MFC2(s, 24);
            GTE_SWC2(12, 8, r2);
            GTE_SWC2(13, 20, r2);
            GTE_SWC2(14, 32, r2);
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
            GTE_SWC2(14, 44, r2);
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

                z = (int)((k << 19) & 0xC0000000) >> 25;
                r2[1] = c0;
                r2[4] = c1;
                r2[7] = c3;
                r2[10] = c2;
                p[0] = 0x9000000;
                p[1] = 0x2E808080;
                *(u16 *)((u8 *)p + 0xE) = clut;
                *(u16 *)((u8 *)p + 0x16) = tp;
                GTE_MFC2(oz, 7);
                z += oz;
            }
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r2;
            {
                int y = z;

                if (z >= len - 5) {
                    y = len - 6;
                }
                ADD_PRIM54(ot + y, p);
            }
            p = r + 13;
        }
        D_800C8C70 = (u8 *)p;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_54", func_8007E9E4);
#endif

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_54", func_8007ED28);
