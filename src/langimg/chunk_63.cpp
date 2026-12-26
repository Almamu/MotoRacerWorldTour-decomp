#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/anim.h"
#include "langimg/frame.h"
#include "langimg/vecmath.h"
#include "match.h"

/* The game's code built with GCC 2.91.66: an animation's bounds
 * (docs/matching/issue-64-langimg-chunk63.md). */

extern "C" {
// The environment map's texture (chunk_54c's Tex54b) and the light's colours
struct Tex63 {
    u8 m_00[2];
    u16 m_02;
    u8 m_04[2];
    u16 m_06;
};
extern Tex63 *D_800CBCA4;
extern int D_800CBCB8;
extern int D_800CBCBC;
extern int D_800CBCC0;
extern u16 D_800CBCCC;
extern u16 D_800CBCD0;
void ClearOTagR(u_long *ot, int n);
}

static inline void VecCopyL63(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec63(Vector3 *v, int x) {
    v->vx = v->vy = v->vz = x;
}

static inline void ZeroVec63(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// The identity, rows from the diagonal out
static inline void IdentMat63(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][2] = 0x1000;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

// The GTE's operations as this function issues them
#define GTE_LIR_N() __asm__ volatile(".word 0x4A4BE012")                 // mvmva 1, 1, 3, 3, 0
#define GTE_LV0_N() __asm__ volatile(".word 0x4A4A6012")                 // mvmva 1, 1, 0, 3, 0
#define GTE_LV1_N() __asm__ volatile(".word 0x4A4AE012")                 // mvmva 1, 1, 1, 3, 0
#define GTE_LIR_SF0() __asm__ volatile("nop\n\tnop\n\t.word 0x4A43E012") // mvmva 0, 1, 3, 3, 0
#define GTE_LV0BK_N() __asm__ volatile(".word 0x4A4A2012")               // mvmva 1, 1, 0, 1, 0
#define GTE_AVSZ3_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4B58002D")
#define GTE_NCLIP_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4B400006")
#define GTE_RTPT_N() __asm__ volatile(".word 0x4A280030")
#define ADD_PRIM63(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })

// A value split in 15-bit halves, its sign on both
#define SPLIT63(x, hi) \
    ({ \
        if (x < 0) { \
            x = -x; \
            hi = -(x >> 15); \
            x = -(x & 0x7FFF); \
        } else { \
            hi = x >> 15; \
            x &= 0x7FFF; \
        } \
    })

// Five depths in the scratchpad's table, from a matrix's last row
static inline void Tab63(s8 *t, int x) {
    t[0] = x * 2;
    t[1] = x;
    t[2] = 0;
    t[3] = -x;
    t[4] = -x * 2;
}

// The rotation: the light matrix times m, column by column (each variable
// reused as the original's registers are)
static inline void Mul63(int *m) {
    int a, b, c, d, e, f;

    a = m[0];
    b = m[1];
    c = m[3];
    GTE_MTC2(a, 9);
    GTE_MTC2(b >> 16, 10);
    GTE_MTC2(c, 11);
    a = (u32)a >> 16;
    c = (u32)c >> 16;
    GTE_LIR_N();
    d = m[2];
    GTE_MTC2(c, 1);
    a |= d << 16;
    GTE_MTC2(a, 0);
    GTE_MFC2(a, 9);
    GTE_MFC2(c, 10);
    GTE_MFC2(e, 11);
    GTE_LV0_N();
    d = (b & 0xFFFF) | (d & 0xFFFF0000);
    GTE_MTC2(d, 2);
    GTE_LWC2(3, 16, m);
    GTE_MFC2(b, 9);
    GTE_MFC2(d, 10);
    GTE_MFC2(f, 11);
    GTE_LV1_N();
    GTE_CTC2((a & 0xFFFF) | (b << 16), 0);
    GTE_CTC2((e & 0xFFFF) | (f << 16), 3);
    GTE_MFC2(a, 9);
    GTE_MFC2(b, 10);
    GTE_CTC2((a & 0xFFFF) | (c << 16), 1);
    GTE_MFC2(a, 11);
    GTE_CTC2((d & 0xFFFF) | (b << 16), 2);
    GTE_CTC2(a, 4);
}

// The translation: v by the light matrix plus the background colour, in two
// halves of 15 bits (the high one unscaled and shifted back by 3)
static inline void Tr63(Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;
    int xh, yh, zh;

    SPLIT63(x, xh);
    SPLIT63(y, yh);
    SPLIT63(z, zh);
    GTE_MTC2(xh, 9);
    GTE_MTC2(yh, 10);
    GTE_MTC2(zh, 11);
    GTE_LIR_SF0();
    GTE_MTC2((x & 0xFFFF) | (y << 16), 0);
    GTE_MTC2(z, 1);
    GTE_MFC2(xh, 25);
    GTE_MFC2(yh, 26);
    GTE_MFC2(zh, 27);
    GTE_LV0BK_N();
    xh <<= 3;
    yh <<= 3;
    zh <<= 3;
    GTE_MFC2(x, 25);
    GTE_MFC2(y, 26);
    GTE_MFC2(z, 27);
    x += xh;
    y += yh;
    z += zh;
    GTE_CTC2(x, 5);
    GTE_CTC2(y, 6);
    GTE_CTC2(z, 7);
}

#ifdef NON_MATCHING
/* gAnimDrawByKind[1]: a kind 1 model in its flat colour (chunk_40's
 * DrawShadow): the channels' faces and the model's grouped faces
 * projected with the light matrix times each channel's matrix as the
 * rotation, into an ordering table of their own linked into the main one at
 * the model's depth.
 *
 * NON_MATCHING: the size and the frame are the original's, 10 of 643
 * instructions differ aligned, all in the top block: its loads and stores
 * in another order (the registers are the original's), and s's address
 * set after the
 * ctc2s (bias -= 12 is then between them, as the original's; with both
 * before, the lens product and bias move one register). */
void AnimDrawKind1(Anim *a, MATRIX *m) {
    SVECTOR *pts;
    int zsf3, zsf4;
    AnimChannel *chans;
    int ng;
    int last;
    u_long *ot;
    int col;
    AnimModel *model;
    s8 *order;
    AnimFaceGroup *g;
    u8 *spad;
    int i;
    // sh: the clamped quotient; k: the model's shift, then the quotient's
    // copy (set in two blocks, so global pseudos: the scratchpad's base then
    // takes $a1, as the original's)
    int sh, sc, scale, size, w, d, bias, sz, otz, z0, r, k, near, ln;
    CameraLens *l;
    AnimOt sub;
    AnimOt *s;
    u_long *e;
    u_long *p;
    int cnt;
    // The division's constant, then the packet table: set twice, so sched1
    // keeps gPacketNext's load above the table's stores (a value set once is
    // sunk to its first use), and dead across the call, so it keeps $a0
    int c;
    int nf;
    AnimFace *f;

    GTE_CFC2(zsf3, 29);
    GTE_CFC2(zsf4, 30);
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    if (!m) {
        m = &gCamera->m_40;
    }
    GTE_SET_LIGHT_M(m);
    GTE_CTC2(m->t[0], 13);
    GTE_CTC2(m->t[1], 14);
    GTE_CTC2(m->t[2], 15);
    model = a->m_model;
    chans = a->m_chans;
    order = model->m_order;
    g = model->m_groups;
    // pts loaded above last - 1 (the do { } while (0) keeps them apart):
    // reload hands its spill registers out in rotation, insn by insn, so
    // pts takes $t5 and last $t8, as the original's
    ng = model->m_groupCount;
    pts = model->m_points;
    spad = (u8 *)0x1F800000;
    *(int *)(spad + 0x3F0) = a->m_color | 0x24000000;
    do {
        last = ng;
    } while (0);
    // The shift read into k and the count into c (each variable's later
    // value is the clamped quotient's copy and the division's constant):
    // they then take the original's $a2 and $a0, which sh and a plain
    // a->m_count don't. Only the block's order is left.
    k = model->m_shift;
    last -= 1;
    c = a->m_count;
    i = c + last;
    // The scale computed here and copied into its own variable where it's
    // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
    // scale lives past the depth clamp's branches.
    do {
        sc = 0x1000 << k;
    } while (0);
    *(int *)(spad + 0x3F4) = a->m_color | 0x2C000000;
    bias = -a->m_depthBias;
    // size is the face loop's packet size too (one variable, the original's
    // $t0 in both): the loop's references give it the priority to take $t0
    // before m does
    size = MULSHIFT(model->m_size, 0x1199, 12);
    l = gCamera->m_lens;
    scale = sc;
    w = (scale >> 8) * l->m_14;
    // The lens product in a variable of its own, the second quotient back
    // in it (local alloc ties them: the original's $v1), the first in d
    ln = l->m_1C << 16;
    d = ln / (w * 3);
    bias -= 12;
    ln = ln / (w * 4);
    GTE_CTC2(d, 29);
    GTE_CTC2(ln, 30);
    s = &sub;
    GTE_SET_RT_V(m);
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
    GTE_RTPS();
    GTE_MFC2(sz, 19);
    GTE_MTC2(sz, 17);
    GTE_MTC2(sz, 18);
    GTE_AVSZ3_W();
    GTE_MFC2(otz, 7);
    z0 = otz + bias;
    z0 = z0 < -0xBF ? -0xBF : (z0 > 0x7FA ? 0x7FA : z0);
    r = MULSHIFT(size, scale, 24);
    c = 0x100000;
    k = c / (r * 2);
    sh = 0x7FFF000 / (sz + r);
    if (k < sh) {
        sh = k;
    }
    k = sh;
    {
        int a3 = k / 3;
        int a4 = k / 4;

        GTE_CTC2(a3, 29);
        GTE_CTC2(a4, 30);
    }
    near = ((sz - r) * k) >> 12;
    s->m_08 = 0x100;
    s->m_0C = 0x80;
    c = (int)gPacketNext;
    s->m_00 = (u_long *)c;
    gPacketNext = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = gOt + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    cnt = 0;
    p = (u_long *)gPacketNext;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    ot = sub.m_04;
    col = a->m_clutAdd << 24;
    if (i != 0) {
        int lst = last;

        do {
            nf = 0;
            if (i >= ng) {
                AnimChannel *c = &chans[*order++];
                int fl = c->m_flags;
                int *cm;
                int n;

                if (fl & 0x30) {
                    goto faces;
                }
                if ((fl & a->m_mask) != a->m_mask) {
                    goto faces;
                }
                cm = (int *)c->m_mat;
                Mul63(cm);
                Tr63((Vector3 *)&cm[5]);
                GTE_CFC2(fl, 3);
                fl = (fl << 16) >> 23;
                Tab63((s8 *)0x1F8003D0, fl);
                GTE_CFC2(fl, 4);
                fl >>= 7;
                Tab63((s8 *)0x1F8003D5, fl);
                {
                    AnimPart *pt = c->m_part;

                    n = pt->m_1A;
                    if (n) {
                        SVECTOR *v = pts + pt->m_1C;
                        int *q = (int *)(0x1F800000 + pt->m_1E);
                        // x1 declared before z0_: their priorities tie,
                        // and the lower pseudo gets the earlier register
                        int x0, x1, z0_, z1;

                        GTE_LWC2(0, 0, v);
                        GTE_LWC2(1, 4, v);
                        GTE_LWC2(2, 8, v);
                        GTE_LWC2(3, 12, v);
                        goto start;
                        do {
                            GTE_MTC2(x0, 0);
                            GTE_MTC2(z0_, 1);
                            GTE_MTC2(x1, 2);
                            GTE_MTC2(z1, 3);
                        start:
                            GTE_LWC2(4, 16, v);
                            GTE_LWC2(5, 20, v);
                            v += 3;
                            n--;
                            GTE_RTPT_N();
                            x0 = *(int *)&v[0];
                            z0_ = v[0].vz;
                            x1 = *(int *)&v[1];
                            z1 = v[1].vz;
                            {
                                int fl_;

                                GTE_CFC2(fl_, 31);
                            }
                            GTE_SWC2(12, 0, q);
                            GTE_SWC2(17, 4, q);
                            GTE_SWC2(13, 8, q);
                            GTE_SWC2(18, 12, q);
                            GTE_SWC2(14, 16, q);
                            GTE_SWC2(19, 20, q);
                            q += 6;
                        } while (n);
                    }
                    nf = pt->m_faceCount;
                    f = pt->m_faces;
                }
            } else {
                if (i == lst) {
                    g = model->m_groups;
                    f = a->m_model->m_faces;
                }
                nf = g->m_count;
                if ((g->m_mask & (short)a->m_mask) != (short)a->m_mask) {
                    f += nf;
                    nf = 0;
                } else {
                    u16 *cm = (u16 *)chans[g->m_chan].m_mat;
                    int x;

                    x = (short)cm[6] >> 7;
                    Tab63((s8 *)0x1F8003D0, x);
                    x = (short)cm[8] >> 7;
                    Tab63((s8 *)0x1F8003D5, x);
                }
                g++;
            }
        faces: // the skipped channels go through the face loop's test with nf 0
        {
            u8 *sp = (u8 *)0x1F800000;

            for (; nf != 0; f++, nf--) {
                u8 *va;
                u8 *vb;
                u8 *vc;
                int i1;
                u_long *q;
                int ms;

                {
                    u32 e0 = f->m_00;
                    int e1 = f->m_04;

                    int a0 = e0 & 0xFFFF;
                    int a1 = e0 >> 16;
                    int a2 = e1 & 0xFFFF;

                    i1 = e1 >> 16;
                    va = sp + a0;
                    GTE_LWC2(12, 0, va);
                    vb = sp + a1;
                    GTE_LWC2(13, 0, vb);
                    vc = sp + a2;
                    GTE_LWC2(14, 0, vc);
                }
                if (i1 < 0) {
                    GTE_NCLIP();
                    q = p;
                    p[1] = *(int *)(spad + 0x3F0);
                    GTE_MFC2(ms, 24);
                    if (ms <= 0) {
                        continue;
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_AVSZ3_W();
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;
                        u16 e2 = f->m_uv23;

                        p[0] = 0x07000000;
                        e0 += col;
                        GTE_SWC2(12, 8, q);
                        GTE_SWC2(13, 16, q);
                        GTE_SWC2(14, 24, q);
                        size = 0x20;
                        p[3] = e0;
                        p[5] = e1;
                        ((u16 *)p)[14] = e2;
                    }
                } else {
                    u8 *vd;

                    GTE_NCLIP();
                    q = p;
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 32, q);
                    GTE_MFC2(ms, 24);
                    vd = sp + i1;
                    GTE_LWC2(13, 0, vd);
                    GTE_NCLIP_W();
                    p[1] = *(int *)(spad + 0x3F4);
                    if (ms <= 0) {
                        int ms2;

                        GTE_MFC2(ms2, 24);
                        if (ms2 >= 0) {
                            continue;
                        }
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_LWC2(16, 4, vd);
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;

                        p[0] = 0x09000000;
                        e0 += col;
                        p[3] = e0;
                        p[5] = e1;
                    }
                    GTE_SWC2(13, 24, q);
                    GTE_AVSZ4();
                    {
                        u32 uv = f->m_uv23;

                        size = 0x28;
                        ((u16 *)p)[18] = uv;
                        ((u16 *)p)[14] = uv >> 16;
                    }
                }
                {
                    int fl = f->m_flags;
                    int z, y;
                    // From sp, here: loop.c hoists them after 0x09000000
                    // and keeps them the adds' first operands
                    s8 *tab = (s8 *)(sp + 0x3D0);
                    s8 *tab5 = (s8 *)(sp + 0x3D5);

                    // The tables' sums into z (the original's $a3), then y
                    // twice: the subtraction's own register, then the mask
                    GTE_MFC2(z, 7);
                    z += tab[(fl >> 14) & 7];
                    z += tab5[(fl >> 22) & 7];
                    y = z + ((int)((fl << 19) & 0xC0000000) >> 27);
                    y = (y - sub.m_10) & 0x1FF;
                    ADD_PRIM63(ot + y, p);
                }
                p = (u_long *)((u8 *)p + size);
                cnt++;
            }
        }
        } while (--i >= 0);
    }
    a->m_drawn = cnt;
    gPacketNext = (u8 *)p;
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_63", AnimDrawKind1);
#endif

#ifdef NON_MATCHING
#define GTE_LCIR_W() __asm__ volatile("nop\n\tnop\n\t.word 0x4A4DE012") // mvmva 1, 2, 3, 3, 0
#define GTE_LCIR_N() __asm__ volatile(".word 0x4A4DE012")
#define GTE_RTPS_N() __asm__ volatile(".word 0x4A180001")
#define GTE_CC_N() __asm__ volatile(".word 0x4B38041C")

/* The animation drawn: AnimDrawKind1's loops with each channel's normals lit
 * (the light's colours times the channel's matrix as the colour matrix, cc)
 * into a colour per point, and each face drawn twice when its flags ask for
 * it: once with the environment map's UVs and the lit colours, then with its
 * own texture over it.
 *
 * NON_MATCHING: the frame is the original's, 850 instructions where the
 * original has 849, 86 differ aligned (95 before group X1
 * dropped the `do` around the model's shift, 87 to 86 with the model read
 * as a->m_model at each use, no local). Group D21, 86 to 59: m pinned to
 * the original's $s4 (60; the face loop's 0x07000000 then takes $s5), the
 * depth sum's z pinned to $a3 with the flags read before its mfc2 and the
 * two table adds as statements of their own (59). Left: the scratchpad's
 * stores at the top come out in another order (the original keeps them in
 * source order, the globals' loads moved up; without the `do` around the
 * 0x3E8 store everything floats up, 849 built but 81 aligned), the camera's
 * matrix built in $s4 (lui $s4, where the original loads through $v0), the
 * depth sum's last adds in $a3 where the original moves to $v1/$v0, and
 * AnimDrawKind1's s/bias order. Group D39, 59 to 57 and 849 built (the
 * original's count): D_800CBCCC read into a local before the colour stores,
 * and the depth's last terms summed in the link's index ((z + b - m_10) &
 * 0x1FF, b one shift statement). The sum still stays in $a3 where the
 * original's goes to $v1/$v0 (KEEP_LIVE(z) after the link gives the new
 * registers, but 67). At the top the original's sched2 floats each
 * global's load up to its register's last use: its registers, more than
 * its order, are what differ there. The
 * lens product, its quotients and the packet table are AnimDrawKind1's
 * C (the two originals are the same there). Group D45, 57 to 44: the top's
 * stores without the do and the local, D_800CBCA4->m_02 read right after
 * the 0x3EE store (both through the pointer, they keep their place after the
 * colour stores) and stored before the mtc2, and the 0x3EA store moved up:
 * the top block is the original's but for that read's register ($t0 for the
 * original's $a3, which the depth bias takes from it: local alloc's widened
 * range overlaps the bias's load) and the camera's matrix in $s4. Group D47, 44 to 34: the
 * camera read into a pseudo pinned to $v0, the negated bias in a variable set once (both it and
 * e2 take $a3; the top block is the original's), the quads' tags stored after the fourth lwc2.
 * Group D60, 34 to 32: the point loop's scratchpad pointer as offset + spad then - 8 after the
 * loads, and the triangle's tag in a local at the face loop's top. Group D62, 32 to 7: s set
 * before the quotients and kept live past the ctc2s (KEEP_LIVE_G), the triangle's copy of p a
 * block-local, the depth sum's last steps in a variable set twice. Left: the order of the depth
 * sum's first block (the original computes tab5's index and loads it before tab's; ours tab's
 * index first, whatever order the source gives the two reads). */
/* The scratchpad's words in the loops, read and written through a pointer
 * argument. As *(int *)0x1F8003DC the address is forced into a register when
 * the RTL is made, and -fmove-all-movables hoists it; through a variable
 * (spad + 0x3DC) the variable takes a saved register. Inlined, the argument
 * is replaced by the constant itself and the address stays a constant (lui
 * and lw, or sw through $at), as the original's. */
static inline int Lw63(int *p) {
    return *p;
}
static inline int Lh63(short *p) {
    return *p;
}
static inline u16 Lhu63(u16 *p) {
    return *p;
}
static inline void Sh63(short *p, int v) {
    *p = v;
}

void AnimDrawKind1Lit(Anim *a, MATRIX *m0) {
    register MATRIX *m asm("$20") = m0; // the original's $s4 (pin)
    SVECTOR *pts;
    int zsf3, zsf4;
    AnimChannel *chans;
    u32 *nrms;
    s8 *order;
    int ng;
    u_long *ot;
    int cnt;
    int col;
    u8 *spad;
    AnimFaceGroup *g;
    int i;
    int sh, sc, scale, size, w, d, bias, sz, otz, z0, r, k, k2, near, ln;
    CameraLens *l;
    AnimOt sub;
    AnimOt *s;
    u_long *e;
    u_long *p;
    int nf;
    AnimFace *f;
    int c; // the division's constant, then the packet table (as AnimDrawKind1)

    spad = (u8 *)0x1F800000;
    GTE_CFC2(zsf3, 29);
    GTE_CFC2(zsf4, 30);
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    if (!m) {
        // A workaround (group D47): the camera read into a pseudo pinned to the original's $v0
        // (with m pinned, GCC loads it into $s4 itself)
        register Camera *cam asm("$2") = gCamera;
        m = &cam->m_40;
    }
    GTE_SET_LIGHT_M(m);
    GTE_CTC2(m->t[0], 13);
    GTE_CTC2(m->t[1], 14);
    GTE_CTC2(m->t[2], 15);
    *(int *)0x1F8003F0 = a->m_color | 0x24000000;
    *(int *)0x1F8003F4 = a->m_color | 0x2C000000;
    *(int *)0x1F8003F8 = ((a->m_color & 0xFEFEFE) >> 1) | 0x26000000;
    *(int *)0x1F8003FC = ((a->m_color & 0xFEFEFE) >> 1) | 0x2E000000;
    *(short *)0x1F8003EE = D_800CBCA4->m_06 + 0x20;
    // Read here, after the 0x3EE store (the pointer may alias it) and before the others, as the
    // original's (group D45)
    u16 e2 = D_800CBCA4->m_02;
    *(short *)0x1F8003E8 = D_800CBCCC;
    // Before the 0x3DC and 0x3E0 stores: the four then come out in the original's order
    *(short *)0x1F8003EA = D_800CBCD0;
    *(int *)0x1F8003DC = D_800CBCB8;
    *(int *)0x1F8003E0 = D_800CBCBC;
    *(int *)0x1F8003E4 = D_800CBCC0;
    *(short *)0x1F8003EC = e2;
    GTE_MTC2(-1, 6);
    order = a->m_model->m_order;
    ng = a->m_model->m_groupCount;
    g = a->m_model->m_groups;
    {
        int t = ng - 1;

        i = a->m_count + t;
    }
    sh = a->m_model->m_shift;
    chans = a->m_chans;
    // The scale computed here and copied into its own variable where it's
    // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
    // scale lives past the depth clamp's branches.
    sc = 0x1000 << sh;
    // The negated bias in a variable of its own, set once and after sc's statement: sched1 then
    // keeps it below the other loads, the m_02 read's $a3 is free of it in local alloc, and both
    // take $a3 as the original's (group D47)
    int nb = -a->m_depthBias;
    nrms = a->m_model->m_normals;
    pts = a->m_model->m_points;
    // size is the face loop's packet size too, as AnimDrawKind1's
    size = MULSHIFT(a->m_model->m_size, 0x1199, 12);
    l = gCamera->m_lens;
    scale = sc;
    w = (scale >> 8) * l->m_14;
    // The lens product and its quotients as AnimDrawKind1's
    ln = l->m_1C << 16;
    // A workaround (group D62): s set before the quotients and kept live past the ctc2s by an
    // empty asm (no instruction; KEEP_LIVE is the same here). Set after the ctc2s its addiu came
    // after them; with the asm's use it is in the original's place, before the bias's addiu
    // (set here without the asm, 19 aligned for 7)
    s = &sub;
    d = ln / (w * 3);
    bias = nb - 12;
    ln = ln / (w * 4);
    GTE_CTC2(d, 29);
    GTE_CTC2(ln, 30);
    KEEP_LIVE_G(s);
    GTE_SET_RT_V(m);
    GTE_MTC2(0, 0);
    GTE_MTC2(0, 1);
    GTE_RTPS();
    GTE_MFC2(sz, 19);
    GTE_MTC2(sz, 17);
    GTE_MTC2(sz, 18);
    GTE_AVSZ3_W();
    GTE_MFC2(otz, 7);
    z0 = otz + bias;
    z0 = z0 < -0xBF ? -0xBF : (z0 > 0x7FA ? 0x7FA : z0);
    r = MULSHIFT(size, scale, 24);
    c = 0x100000;
    k = c / (r * 2);
    k2 = 0x7FFF000 / (sz + r);
    if (k < k2) {
        k2 = k;
    }
    k = k2;
    {
        int a3 = k / 3;
        int a4 = k / 4;

        GTE_CTC2(a3, 29);
        GTE_CTC2(a4, 30);
    }
    near = ((sz - r) * k) >> 12;
    s->m_08 = 0x100;
    s->m_0C = 0x80;
    c = (int)gPacketNext;
    s->m_00 = (u_long *)c;
    gPacketNext = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = gOt + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    cnt = 0;
    p = (u_long *)gPacketNext;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    ot = sub.m_04;
    col = a->m_clutAdd << 24;
    if (i != 0) {
        int lst = ng - 1;

        do {
            nf = 0;
            if (i >= ng) {
                AnimChannel *c = &chans[*order++];
                int fl = c->m_flags;
                int *cm;
                int n;

                if (fl & 0x30) {
                    goto faces;
                }
                if ((fl & a->m_mask) != a->m_mask) {
                    goto faces;
                }
                cm = (int *)c->m_mat;
                GTE_CTC2(m->t[0], 13);
                GTE_CTC2(m->t[1], 14);
                GTE_CTC2(m->t[2], 15);
                Mul63(cm);
                Tr63((Vector3 *)&cm[5]);
                GTE_CTC2(Lw63((int *)0x1F8003DC), 16);
                GTE_CTC2(Lw63((int *)0x1F8003E0), 17);
                GTE_CTC2(Lw63((int *)0x1F8003E4), 18);
                GTE_CTC2(0, 19);
                GTE_CTC2(0, 20);
                {
                    int x, y, z;
                    int u, v;

                    GTE_MTC2(((u16 *)cm)[0], 9);
                    GTE_MTC2(((u16 *)cm)[3], 10);
                    GTE_MTC2(((u16 *)cm)[6], 11);
                    GTE_LCIR_W();
                    x = (short)((u16 *)cm)[1];
                    y = (short)((u16 *)cm)[4];
                    z = (short)((u16 *)cm)[7];
                    GTE_MFC2(u, 9);
                    GTE_MFC2(v, 10);
                    GTE_MTC2(x, 9);
                    GTE_MTC2(y, 10);
                    GTE_MTC2(z, 11);
                    Sh63((short *)0x1F8003D0, u);
                    Sh63((short *)0x1F8003D6, v);
                    GTE_LCIR_N();
                    x = (short)((u16 *)cm)[2];
                    y = (short)((u16 *)cm)[5];
                    z = (short)((u16 *)cm)[8];
                    GTE_MFC2(u, 9);
                    GTE_MFC2(v, 10);
                    GTE_MTC2(x, 9);
                    GTE_MTC2(y, 10);
                    GTE_MTC2(z, 11);
                    Sh63((short *)0x1F8003D2, u);
                    Sh63((short *)0x1F8003D8, v);
                    GTE_LCIR_N();
                    GTE_MFC2(u, 9);
                    GTE_MFC2(v, 10);
                    Sh63((short *)0x1F8003D4, u);
                    Sh63((short *)0x1F8003DA, v);
                }
                GTE_CTC2(Lw63((int *)0x1F8003D0), 16);
                GTE_CTC2(Lw63((int *)0x1F8003D4), 17);
                GTE_CTC2(Lw63((int *)0x1F8003D8), 18);
                GTE_CTC2(Lhu63((u16 *)0x1F8003E8), 13);
                GTE_CTC2(Lhu63((u16 *)0x1F8003EA), 14);
                GTE_CTC2(0, 15);
                GTE_CFC2(fl, 3);
                fl = (fl << 16) >> 23;
                Tab63((s8 *)0x1F8003D0, fl);
                GTE_CFC2(fl, 4);
                fl >>= 7;
                Tab63((s8 *)0x1F8003D5, fl);
                n = c->m_part->m_pointCount;
                if (n) {
                    u32 *nv = nrms + c->m_part->m_1C;
                    SVECTOR *v = pts + c->m_part->m_1C;
                    // The offset first and the - 8 a statement of its own after the loads: the
                    // original's addu $a1, $a0, $t8 and addiu $a1 after the lwc2s (group D60)
                    u8 *q = (u8 *)(c->m_part->m_1E + (int)spad);
                    u32 mask;

                    GTE_LWC2(0, 0, v);
                    GTE_LWC2(1, 4, v);
                    q -= 8;
                    mask = 0xFF000000;
                    do {
                        u32 nw;
                        int x, y, z;
                        int rgb;

                        GTE_RTPS_N();
                        n--;
                        nw = *nv++;
                        x = nw << 24;
                        y = (nw << 16) & mask;
                        z = (nw << 8) & mask;
                        x >>= 22;
                        y >>= 22;
                        z >>= 22;
                        GTE_MTC2(x, 9);
                        GTE_MTC2(y, 10);
                        GTE_MTC2(z, 11);
                        v++;
                        q += 8;
                        GTE_CC_N();
                        GTE_LWC2(0, 0, v);
                        GTE_LWC2(1, 4, v);
                        GTE_SWC2(14, 0, q);
                        GTE_MFC2(rgb, 22);
                        GTE_SWC2(19, 4, q);
                        *(short *)(q + 6) = rgb;
                    } while (n);
                }
                nf = c->m_part->m_faceCount;
                f = c->m_part->m_faces;
            } else {
                if (i == lst) {
                    f = a->m_model->m_faces;
                }
                nf = g->m_count;
                if ((g->m_mask & (short)a->m_mask) != (short)a->m_mask) {
                    f += nf;
                    nf = 0;
                } else {
                    u16 *cm = (u16 *)chans[g->m_chan].m_mat;
                    int x;

                    x = (short)cm[6] >> 7;
                    Tab63((s8 *)0x1F8003D0, x);
                    x = (short)cm[8] >> 7;
                    Tab63((s8 *)0x1F8003D5, x);
                }
                g++;
            }
        faces: // the skipped channels go through the face loop's test with nf 0
        {
            u8 *sp = (u8 *)0x1F800000;

            for (; nf != 0; f++, nf--) {
                // The triangle's tag first: loop.c hoists it before the tables, between their
                // halves as the original (group D60)
                u_long t7 = 0x07000000;
                s8 *tab = (s8 *)0x1F8003D0;
                s8 *tab5 = (s8 *)0x1F8003D5;
                u32 i0 = f->m_00;
                int i1 = f->m_04;
                int o0 = i0 & 0xFFFF;
                int o1 = i0 >> 16;
                int o2 = i1 & 0xFFFF;
                int i3 = i1 >> 16;
                u8 *va = sp + o0;
                u8 *vb;
                u8 *vc;
                u_long *q;
                u_long *q2;
                int fl;
                int semi;
                register int z asm("$7"); // the depth's mfc2 into $a3 (pin)
                int b;

                GTE_LWC2(12, 0, va);
                vb = sp + o1;
                GTE_LWC2(13, 0, vb);
                vc = sp + o2;
                GTE_LWC2(14, 0, vc);
                semi = f->m_flags & 0x400;
                if (i3 < 0) {
                    int ms;

                    GTE_NCLIP();
                    q2 = p;
                    // The triangle's own copy of p, a block-local (group D62): through the
                    // function's q, shared with the quad, it took $a3 (the depth's pin) where the
                    // original's is in $a0
                    u_long *qt = p;
                    if (semi) {
                        q2 = p + 8;
                    }
                    p[1] = Lw63((int *)0x1F8003F8);
                    q2[1] = Lw63((int *)0x1F8003F0);
                    GTE_MFC2(ms, 24);
                    if (ms <= 0) {
                        continue;
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_SWC2(12, 8, qt);
                    GTE_SWC2(13, 16, qt);
                    GTE_SWC2(14, 24, qt);
                    GTE_SWC2(12, 8, q2);
                    GTE_SWC2(13, 16, q2);
                    GTE_SWC2(14, 24, q2);
                    GTE_AVSZ3();
                    p[0] = t7;
                    q2[0] = t7;
                    {
                        int c0 = *(short *)(va + 6);
                        int c1 = *(short *)(vb + 6);
                        int c2 = *(short *)(vc + 6);

                        ((short *)p)[6] = c0;
                        ((short *)p)[10] = c1;
                        ((short *)p)[14] = c2;
                    }
                    {
                        int u0 = Lh63((short *)0x1F8003EC);
                        int u1 = Lh63((short *)0x1F8003EE);

                        ((short *)p)[7] = u0;
                        ((short *)p)[11] = u1;
                    }
                    size = 0x20;
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;
                        u16 e2 = f->m_uv23;

                        e0 += col;
                        q2[3] = e0;
                        q2[5] = e1;
                        ((u16 *)q2)[14] = e2;
                    }
                } else {
                    u8 *vd;
                    int ms;

                    GTE_NCLIP();
                    q2 = p;
                    q = p;
                    if (semi) {
                        q2 = p + 10;
                    }
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 32, q);
                    GTE_SWC2(12, 8, q2);
                    GTE_SWC2(13, 16, q2);
                    GTE_SWC2(14, 32, q2);
                    GTE_MFC2(ms, 24);
                    vd = sp + i3;
                    GTE_LWC2(13, 0, vd);
                    GTE_NCLIP_W();
                    p[1] = Lw63((int *)0x1F8003FC);
                    q2[1] = Lw63((int *)0x1F8003F4);
                    if (ms <= 0) {
                        int ms2;

                        GTE_MFC2(ms2, 24);
                        if (ms2 >= 0) {
                            continue;
                        }
                    }
                    GTE_LWC2(17, 4, va);
                    GTE_LWC2(18, 4, vb);
                    GTE_LWC2(19, 4, vc);
                    GTE_LWC2(16, 4, vd);
                    // Both tags after the fourth point's load: one lui for the two (group D47)
                    p[0] = 0x09000000;
                    q2[0] = 0x09000000;
                    GTE_AVSZ4();
                    {
                        int c0 = *(short *)(va + 6);
                        int c1 = *(short *)(vb + 6);
                        int c2 = *(short *)(vc + 6);
                        int c3 = *(short *)(vd + 6);

                        ((short *)p)[6] = c0;
                        ((short *)p)[10] = c1;
                        ((short *)p)[18] = c2;
                        ((short *)p)[14] = c3;
                    }
                    GTE_SWC2(13, 24, q);
                    GTE_SWC2(13, 24, q2);
                    {
                        int u0 = Lh63((short *)0x1F8003EC);
                        int u1 = Lh63((short *)0x1F8003EE);

                        ((short *)p)[7] = u0;
                        ((short *)p)[11] = u1;
                    }
                    {
                        int e0 = f->m_uv0Clut;
                        int e1 = f->m_uv1Page;

                        e0 += col;
                        q2[3] = e0;
                        q2[5] = e1;
                    }
                    {
                        u32 uv = f->m_uv23;

                        size = 0x28;
                        ((u16 *)q2)[18] = uv;
                        ((u16 *)q2)[14] = uv >> 16;
                    }
                }
                fl = f->m_flags;
                do {
                    GTE_MFC2(z, 7);
                } while (0);
                z += tab[(fl >> 14) & 7];
                z += tab5[(fl >> 22) & 7];
                b = ((int)((fl << 19) & 0xC0000000)) >> 27;
                {
                    // The sum's last steps in a variable set twice (group D62, AnimDrawKind1's
                    // form): the original's $v1/$v0 for them, where in one expression they
                    // stayed in z's pinned $a3
                    int y = z + b;
                    y = (y - sub.m_10) & 0x1FF;
                    u_long *o = ot + y;

                    ADD_PRIM63(o, p);
                    p = (u_long *)((u8 *)p + size);
                    if (semi) {
                        ADD_PRIM63(o, p);
                        p = (u_long *)((u8 *)p + size);
                    }
                }
                cnt++;
            }
        }
        } while (--i >= 0);
    }
    gPacketNext = (u8 *)p;
    a->m_drawn = cnt;
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_63", AnimDrawKind1Lit);
#endif

AnimSavedMatrices *AnimUseScratchMatrices(Anim *a) {
    AnimSavedMatrices *s = new AnimSavedMatrices;
    AnimScratchMatrix *b = new AnimScratchMatrix[a->m_count];
    void **p = new void *[a->m_count];
    int i;

    s->m_saved = p;
    s->m_scratch = b;
    for (i = 0; i < a->m_count; i++) {
        *p++ = a->m_chans[i].m_mat;
        a->m_chans[i].m_mat = (MATRIX *)b++;
    }
    AnimLinkParents(a);
    return s;
}

void AnimRestoreMatrices(Anim *a, AnimSavedMatrices *s) {
    void **p = s->m_saved;
    int i;

    for (i = 0; i < a->m_count; i++) {
        a->m_chans[i].m_mat = (MATRIX *)*p++;
    }
    AnimLinkParents(a);
    if (s->m_saved) {
        delete[] s->m_saved;
        s->m_saved = 0;
    }
    if (s->m_scratch) {
        delete[] s->m_scratch;
        s->m_scratch = 0;
    }
    if (s) {
        delete s;
    }
}

void AnimPartBounds(Anim *a, AnimChannel *n, AnimBox *b) {
    AnimModel *m = a->m_model;
    AnimPart *p = n->m_part;
    int sh = m->m_shift;
    int k = p->m_pointCount;
    SVECTOR *e = &m->m_points[p->m_1C];
    sh = 12 - sh;

    if (k) {
        int i;
        Vector3 *hi = &b->m_max;

        SetVec63(&b->m_min, 0x7FFFFFFF);
        SetVec63(hi, 0x80000000);
        for (i = 0; i < k; i++) {
            Vector3 v;
            Vector3 *pv = &v;

            v.vx = e[i].vx << sh;
            v.vy = e[i].vy << sh;
            v.vz = e[i].vz << sh;
            VecMin(&b->m_min, pv);
            VecMax(hi, pv);
        }
    } else {
        ZeroVec63(&b->m_min);
        ZeroVec63(&b->m_max);
    }
}

void AnimTreeBounds(Anim *a, AnimChannel *n, AnimBox *out) {
    AnimBox b;
    AnimBox *pb = &b;
    Vector3 t;
    int sh = 12 - a->m_model->m_shift;

    AnimPartBounds(a, n, pb);
    VecShlTo(&t, &n->m_pos, sh);
    VecAdd(&pb->m_min, &t);
    VecAdd(&pb->m_max, &t);
    VecMin(&out->m_min, &pb->m_min);
    VecMax(&out->m_max, &pb->m_max);
    if (n->m_child) {
        AnimTreeBounds(a, n->m_child, out);
    }
    if (n->m_next) {
        AnimTreeBounds(a, n->m_next, out);
    }
}

void AnimSubtreeBounds(Anim *a, int i, Vector3 *lo, Vector3 *hi, int pose) {
    AnimBox b;
    AnimBox *pb = &b;
    AnimChannel *n = &a->m_chans[i];

    if (pose) {
        AnimSavedMatrices *s = AnimUseScratchMatrices(a);
        MATRIX m;

        IdentMat63(&m);
        AnimPoseMatrices(a, &m);
        AnimTreePositions(a->m_chans);
        AnimRestoreMatrices(a, s);
    }
    SetVec63(&pb->m_min, 0x7FFFFFFF);
    SetVec63(&pb->m_max, 0x80000000);
    AnimTreeBounds(a, n, pb);
    VecCopyL63(lo, &pb->m_min);
    VecCopyL63(hi, &b.m_max);
}

void AnimChannelBounds(Anim *a, int i, Vector3 *lo, Vector3 *hi, int pose) {
    AnimBox b;
    AnimBox *pb = &b;
    int sh = 12 - a->m_model->m_shift;

    AnimPartBounds(a, &a->m_chans[i], pb);
    if (pose) {
        AnimSavedMatrices *s = AnimUseScratchMatrices(a);
        MATRIX m;

        IdentMat63(&m);
        AnimPoseMatrices(a, &m);
        AnimTreePositions(a->m_chans);
        AnimRestoreMatrices(a, s);
    }
    {
        Vector3 t;
        Vector3 *pt = &t;

        VecShlTo(pt, &a->m_chans[i].m_pos, sh);
        VecAdd(&pb->m_min, pt);
        VecAdd(&pb->m_max, pt);
    }
    VecCopyL63(lo, &pb->m_min);
    VecCopyL63(hi, &b.m_max);
}
