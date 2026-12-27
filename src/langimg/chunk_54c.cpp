#include "common.h"
#include "match.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/frame.h"
#include "langimg/vecmath.h"

/* The drawing code's end (docs/source_files.md; its start is chunk_52a): the double-drawn loops
 * (the old chunk_54c), the lit sprites (the old chunk_54b) and DrawStaticInit, the file's static
 * initializer (was chunk_55's first function). Built with the game's flags and -fno-gcse,
 * which the old chunk_54c needs (chunk_52a changes with it). Its .sbss is the initializer's
 * count.
 * (docs/matching/issue-55-langimg-chunk54.md) */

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
// The overlay's texture (D_800CBCA4): its CLUT at 2, its page at 6
struct Tex54b {
    u8 m_00[2];
    u16 m_02;
    u8 m_04[2];
    u16 m_06;
};
extern int D_800C88FC;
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
void ModelDrawG3Env(FaceG54 *f, SVECTOR *v, int n);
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
void ModelDrawG4Env(FaceGQ54 *f, SVECTOR *v, int n);
void ModelDrawGT4Env(FaceGQ54 *f, SVECTOR *v, int n);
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
void ModelDrawF4Env(Face4_54 *f, SVECTOR *v, int n);
void ModelDrawFT4Env(Face4_54 *f, SVECTOR *v, int n);
void ModelDrawGT3Env(FaceG54 *f, SVECTOR *v, int n);
void ModelDrawF3Env(Face54 *f, SVECTOR *v, int n);
void ModelDrawFT3Env(Face54 *f, SVECTOR *v, int n);
}

/* A model's flat triangles (POLY_F3), each drawn twice as ModelDrawFT3Env's, a
 * face seen from behind kept when two-sided and its colour halved (plus 0x10
 * in the code byte: semi-transparent) with flag 0x80. */
void ModelDrawF3Env(Face54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 15;

    if (used + n * 4 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face54 *g = f;
        u32 i;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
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
        gPacketNext = (u8 *)p;
    }
}

/* A model's flat quads (POLY_F4), each drawn twice as ModelDrawF3Env's
 * triangles: culled when both halves face away unless two-sided, the colour
 * then halved (semi-transparent) with flag 0x80. */
void ModelDrawF4Env(Face4_54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 17;

    if (used + n * 5 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face4_54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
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
            {
                u16 pa = a->pad;
                u16 pb = b->pad;
                u16 pc = e->pad;
                u16 pd = d->pad;

                q = p;
                r = p + 10;
                r2 = r;
                *(u16 *)&p[3] = pa;
                *(u16 *)&p[5] = pb;
                *(u16 *)&p[9] = pc;
                *(u16 *)&p[7] = pd;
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

                int bz;

                p[0] = 0x9000000;
                bz = (int)((k << 19) & 0xC0000000) >> 25;
                p[1] = 0x2E808080;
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
            p = r + 6;
        }
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded triangles (POLY_G3), each drawn twice as ModelDrawF3Env's
 * flat ones, the three colours through the face's pointer (all three halved
 * for a two-sided face seen from behind with flag 0x80). */
void ModelDrawG3Env(FaceG54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 15;

    if (used + n * 6 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceG54 *g = f;
        u32 i;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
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
            i = g->m_00;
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
            GTE_STSXY3(q, 8, 16, 24);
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
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded quads (POLY_G4), each drawn twice as ModelDrawF4Env's flat
 * ones, the four colours through the face's pointer. */
void ModelDrawG4Env(FaceGQ54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 17;

    if (used + n * 8 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceGQ54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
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
        gPacketNext = (u8 *)p;
    }
}

/* A model's flat textured triangles (POLY_FT3), each drawn twice: the face's
 * own packet (culled when it faces away, unless two-sided) and under it a
 * semi-transparent POLY_FT3 with D_800CBCA4's CLUT and page, its UVs from the
 * vertices' pad words, both at the same clamped depth. */
void ModelDrawFT3Env(Face54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 15;

    if (used + n * 7 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face54 *g = f;
        u32 i;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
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
        gPacketNext = (u8 *)p;
    }
}

/* A model's flat textured quads (POLY_FT4), each drawn twice as ModelDrawFT3Env
 * draws its triangles: culled when both halves face away (unless two-sided). */
void ModelDrawFT4Env(Face4_54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 17;

    if (used + n * 9 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        Face4_54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
        SVECTOR *a = v + (g->m_00 & 0xFFFF);
        SVECTOR *b = v + (g->m_00 >> 16);
        SVECTOR *c = v + (g->m_04 & 0xFFFF);
        SVECTOR *d = v + (g->m_04 >> 16);
        u16 tp = t->m_06 + 0x20;
        u16 clut = t->m_02;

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
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded textured triangles (POLY_GT3), each drawn twice as
 * ModelDrawFT3Env draws its flat ones: under it the overlay's semi-transparent
 * POLY_FT3. */
void ModelDrawGT3Env(FaceG54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 17;

    if (used + n * 7 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceG54 *g = f;
        u32 i;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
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
        gPacketNext = (u8 *)p;
    }
}

/* A model's shaded textured quads (POLY_GT4), each drawn twice as
 * ModelDrawFT4Env draws its flat ones, the four colours through the face's
 * pointer. */
void ModelDrawGT4Env(FaceGQ54 *f, SVECTOR *v, int n) {
    u32 *p0 = (u32 *)gPacketNext;
    int used = (u8 *)p0 - gPacketStart + 20;

    if (used + n * 9 < gPacketSize) {
        u32 *p = p0;
        int mask = 0x7FC7E000;
        FaceGQ54 *g = f;
        u32 i;
        u32 j;
        Tex54b *t = D_800CBCA4;
        int len = gOtBuffer->m_len;
        u_long *ot = gOt;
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
        gPacketNext = (u8 *)p;
    }
}

/* Was chunk_54b */

/* The lit sprites (docs/matching/issue-55-langimg-chunk54.md): they matched with unsplit
 * addresses first; split, their light's position is declared small (one la). */

extern "C" {
// A texture's corners (u and v at 0 and 1, 0xA and 0xB)
struct Tex54 {
    u8 m_00, m_01;
    u8 m_02[8];
    u8 m_0A, m_0B;
};
// A sprite facing the camera: its matrix at 0x18
struct Spr54 {
    u8 m_00[0x14];
    MATRIX *m_14; // the camera's
    MATRIX m_18;
};

extern Tex54 *D_800CBCA4_54b asm("D_800CBCA4");
extern Vector3 D_800CBCA8;
// D_800CBCA8 declared small (an int), so its address is one la, as the original has it
extern int D_800CBCA8Small asm("D_800CBCA8");

void ModelEnvMapUVs(MATRIX *e, Vector3 *v, SVECTOR *a, u32 *b, int n);
void EnvMapSetMatrix(Spr54 *o);
void ModelApplyColour(u8 *p, u32 c);
}

static inline void VecCopyL54(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec54(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The light colour matrix, from a matrix's first 5 words (through $v0 and $v1)
#define GTE_SET_LCM_V(m) \
    __asm__ volatile("lw $2, 0(%0)\n\tlw $3, 4(%0)\n\t" \
                     "ctc2 $2, $16\n\tctc2 $3, $17\n\t" \
                     "lw $2, 8(%0)\n\tlw $3, 12(%0)\n\tctc2 $2, $18\n\t" \
                     "lw $2, 16(%0)\n\tctc2 $3, $19\n\tctc2 $2, $20" \
                     : \
                     : "r"(m) \
                     : "$2", "$3")
// cc, one nop before it
#define GTE_CC_1() __asm__ volatile("nop\n\t.word 0x4B38041C")

/* A model's vertices lit facing the camera: EnvMapSetMatrix's sprite matrix (the
 * overlay's texture corners) as the light colour matrix, each vertex's packed
 * normal (three signed bytes) through cc, the colour in its pad. */
void ModelEnvMapUVs(MATRIX *e, Vector3 *v, SVECTOR *a, u32 *b, int n) {
    Tex54 *t = D_800CBCA4_54b;
    MATRIX r;
    MATRIX m;
    Vector3 d, f, c, w;
    int du, dv, x0, x1, x2, y0, y1, y2;
    Vector3 *tp;
    MATRIX *rp;

    VecSubTo(&w, v, (Vector3 *)&D_800CBCA8Small);
    VecCopyL54(&c, &w);
    VecSetLength64(&c, 12);
    SetVec54(&w, 0, -0x1000, 0);
    VecCrossFix(&d, &w, &c);
    VecNormalize(&d);
    VecCrossFix(&f, &c, &d);
    m.m[0][0] = d.vx;
    m.m[0][1] = d.vy;
    m.m[0][2] = d.vz;
    m.m[1][0] = f.vx;
    m.m[1][1] = f.vy;
    m.m[1][2] = f.vz;
    m.m[2][0] = 0;
    m.m[2][1] = 0;
    m.m[2][2] = 0;
    rp = &r;
    tp = (Vector3 *)r.t;
    VecRotate(&m, (Vector3 *)e->t, tp);
    VecAdd(tp, (Vector3 *)m.t);
    // the call in a block of its own, for the matrices' pointers' registers
    do {
        MatMulGte(e, rp);
    } while (0);
    du = t->m_0A - t->m_00;
    x0 = r.m[0][0] * du;
    x1 = r.m[0][1] * du;
    x2 = r.m[0][2] * du;
    dv = t->m_0B - t->m_01;
    y0 = r.m[1][0] * dv;
    y1 = r.m[1][1] * dv;
    y2 = r.m[1][2] * dv;
    r.m[0][0] = x0 >> 5;
    r.m[0][1] = x1 >> 5;
    r.m[0][2] = x2 >> 5;
    r.m[1][0] = y0 >> 5;
    r.m[1][1] = y1 >> 5;
    r.m[1][2] = y2 >> 5;
    {
        int u = (t->m_00 + t->m_0A) * 8;
        int w2 = (t->m_01 + t->m_0B) * 8;
        u32 k;
        int x, y, z;

        GTE_SET_LCM_V(rp);
        GTE_CTC2(u, 13);
        GTE_CTC2(w2, 14);
        GTE_CTC2(0, 15);
        GTE_MTC2(-1, 6);
        k = *b++;
        x = k << 24;
        y = (k << 16) & 0xFF000000;
        z = (k << 8) & 0xFF000000;
        x >>= 22;
        y >>= 22;
        z >>= 22;
        GTE_SET_IR(x, y, z);
        a--;
        do {
            int col;

            GTE_CC_1();
            k = *b++;
            a++;
            x = k << 24;
            y = (k << 16) & 0xFF000000;
            z = (k << 8) & 0xFF000000;
            x >>= 22;
            y >>= 22;
            z >>= 22;
            GTE_MFC2(col, 22);
            GTE_SET_IR(x, y, z);
            a->pad = col;
        } while (--n);
    }
}

void EnvMapSetMatrix(Spr54 *o) {
    Tex54 *t = D_800CBCA4_54b;

    if (t) {
        MATRIX m;
        Vector3 d, e, c, a, b;
        MATRIX *cam;
        int du, dv, x0, x1, x2, y0, y1, y2;
        Vector3 *tp;
        MATRIX *r;

        {
            int x = o->m_14->t[0];
            int y = o->m_14->t[1];
            int z = o->m_14->t[2];

            a.vx = x;
            a.vy = y;
            a.vz = z;
        }
        VecSubTo(&b, &a, (Vector3 *)&D_800CBCA8Small);
        VecCopyL54(&c, &b);
        VecSetLength64(&c, 12);
        SetVec54(&b, 0, -0x1000, 0);
        VecCrossFix(&d, &b, &c);
        VecNormalize(&d);
        VecCrossFix(&e, &c, &d);
        m.m[0][0] = d.vx;
        m.m[0][1] = d.vy;
        m.m[0][2] = d.vz;
        m.m[1][0] = e.vx;
        m.m[1][1] = e.vy;
        m.m[1][2] = e.vz;
        m.m[2][0] = 0;
        m.m[2][1] = 0;
        m.m[2][2] = 0;
        cam = o->m_14;
        tp = (Vector3 *)o->m_18.t;
        r = &o->m_18;
        VecRotate(&m, (Vector3 *)cam->t, tp);
        VecAdd(tp, (Vector3 *)m.t);
        MatMulGte(cam, r);
        du = t->m_0A - t->m_00;
        x0 = o->m_18.m[0][0] * du;
        x1 = o->m_18.m[0][1] * du;
        x2 = o->m_18.m[0][2] * du;
        dv = t->m_0B - t->m_01;
        y0 = o->m_18.m[1][0] * dv;
        y1 = o->m_18.m[1][1] * dv;
        y2 = o->m_18.m[1][2] * dv;
        o->m_18.m[0][0] = x0 >> 5;
        o->m_18.m[0][1] = x1 >> 5;
        o->m_18.m[0][2] = x2 >> 5;
        o->m_18.m[1][0] = y0 >> 5;
        o->m_18.m[1][1] = y1 >> 5;
        o->m_18.m[1][2] = y2 >> 5;
        {
            int u0 = t->m_00;
            int u1 = t->m_0A;
            int v0 = t->m_01;
            int v1 = t->m_0B;

            r->t[2] = 0;
            r->t[0] = (u0 + u1) * 8;
            r->t[1] = (v0 + v1) * 8;
        }
    }
}

/* The model's colour applied to the packets drawn since prim: each packet's
 * first colour depth-cued (DPCL, IR0 0) towards it, as 15 bits. */
void ModelApplyColour(u8 *prim, u32 c) {
    u8 *p = prim;
    u8 *end = gPacketNext;
    int z = 0;
    u32 k;

    GTE_MTC2(z, 8);
    {
        u32 r = (c >> 2) & 0x1F;
        u32 g = (c >> 5) & 0x3E0;

        // the last steps in a do { } while (0), as a macro's: it weighs
        // their registers for the allocator (the result in $a0, the blue
        // in the colour's own register)
        do {
            c >>= 8;
            c &= 0x7C00;
            k = r | g;
            k |= c;
        } while (0);
    }
    while (p < end) {
        int n = ((s8 *)p)[3];

        GTE_LWC2(6, 4, p);
        GTE_MTC2(k, 28);
        GTE_DPCL();
        GTE_SWC2(22, 4, p);
        p += n * 4 + 4;
    }
}

/* The drawing code's static initializer, its last function: a sentry's count kept, with
 * nothing to construct (was chunk_55's first function) */
extern "C" {
void DrawStaticInit(void);
extern int D_800CBC98;
}

void DrawStaticInit(void) {
    D_800CBC98++;
}

/* The file's .sbss (0x800CBC98-0x800CBCD8; docs/data_map.md, ".bss"): the count, then on 8 a
 * sprite's state (0x18 bytes: chunk_38's Spr40, passed to EnvMapSetMatrix; its texture
 * D_800CBCA4, its position D_800CBCA8 and its matrix D_800CBCB4 are read by names of their own)
 * and the words the lit drawing reads (chunk_62's AnimDrawKind1Lit). Read by this file's code and
 * by others', not the fonts' after it. */
int D_800CBC98;
extern "C" {
int D_800CBCA0_def[6] asm("D_800CBCA0");
int D_800CBCB8_def asm("D_800CBCB8");
int D_800CBCBC_def asm("D_800CBCBC");
int D_800CBCC0_def[3] asm("D_800CBCC0");
u16 D_800CBCCC_def asm("D_800CBCCC");
u16 D_800CBCD0_def[4] asm("D_800CBCD0");
}
__asm__(".globl D_800CBCA4, D_800CBCA8, D_800CBCAC, D_800CBCB0, D_800CBCB4");
SECOND_NAME("D_800CBCA4", "D_800CBCA0 + 4");
SECOND_NAME("D_800CBCA8", "D_800CBCA0 + 8");
SECOND_NAME("D_800CBCAC", "D_800CBCA0 + 0xC");
SECOND_NAME("D_800CBCB0", "D_800CBCA0 + 0x10");
SECOND_NAME("D_800CBCB4", "D_800CBCA0 + 0x14");
