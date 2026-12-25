#include "common.h"
#include "psyq.h"
#include "gte.h"

/* The game's code built with GCC 2.91.66 and -fmove-all-movables: the drawing
 * loops (docs/matching/issue-55-langimg-chunk54.md). The double-drawn loops,
 * built with -fno-gcse, are in chunk_54c; func_8007ED28, func_8007F000 and
 * func_8007F21C, built with unsplit addresses, are in chunk_54b. */

extern "C" {
extern u8 *gPacketNext; // the end of the primitives built this frame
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
    u32 *p = (u32 *)gPacketNext;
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
    gPacketNext = (u8 *)p;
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
    u32 *p = (u32 *)gPacketNext;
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
    gPacketNext = (u8 *)p;
}
