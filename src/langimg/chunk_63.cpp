#include "common.h"
#include "psyq.h"
#include "gte.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: an animation's bounds
 * (docs/matching/issue-64-langimg-chunk63.md). */

extern "C" {
struct Vec63 {
    long vx, vy, vz;
};
// A box: its lowest and highest corners
struct Box63 {
    Vec63 m_min;
    Vec63 m_max;
};
// A model's point (8 bytes)
struct Pt63 {
    short x, y, z, pad;
};
// A model's part: its points
struct Part63 {
    u8 m_00[0x14];
    u16 m_faceCount; // how many faces
    u8 m_16;         // how many points
    u8 m_17[3];
    u8 m_1A; // how many points, in threes
    u8 m_1B;
    short m_1C; // the first
    short m_1E; // where they're projected to, from 0x1F800000
    struct Face63 *m_faces;
};
// A textured face (0x1C bytes): its three or four points' offsets in the
// scratchpad (the fourth negative for a triangle), its UVs and its flags
struct Face63 {
    u32 m_00;
    int m_04;
    u32 m_08;
    int m_uv0Clut; // the first UV and the CLUT
    int m_uv1Page; // the second UV and the page
    u32 m_uv23;    // the third UV (and the fourth's, a quad's)
    u32 m_flags;   // flags: bits 14-16 and 22-24 index the depths' table, 11-12 a bias
};
// The model's other faces, in groups: how many, a channel and a mask
struct Grp63 {
    short m_count;
    s8 m_chan; // the channel
    s8 m_mask; // the mask
};
// A model (chunk_62's Model62)
struct Model63 {
    u8 m_00[0x14];
    Pt63 *m_points;
    u8 m_18[4];
    short m_shift; // its points' shift
    short m_1E;
    int m_size;  // its size
    s8 *m_order; // the channels, in drawing order
    u8 m_28[0x24];
    Face63 *m_faces; // the grouped faces
    u8 m_50[0x1C];
    int m_groupCount; // how many groups
    Grp63 *m_groups;
    u32 *m_normals; // the points' normals, 10 bits each
};
// A channel and a node of the tree (0x80 bytes, chunk_62's Chan62/Node62)
struct Node63 {
    struct Node63 *m_child; // its child
    u8 m_04[4];
    struct Node63 *m_next; // its sibling
    u8 m_0C[4];
    void *m_mat;
    u8 m_14[8];
    Vec63 m_pos;
    u8 m_28[0xE];
    u16 m_flags; // flags
    u8 m_38[4];
    Part63 *m_part;
    u8 m_40[0x40];
};
// An animation's channels (chunk_62's Anim62)
struct Anim63 {
    s8 m_count; // how many channels
    u8 m_01;
    u16 m_mask; // the channels' mask
    Model63 *m_model;
    Node63 *m_chans;
    u8 m_0C[0x18];
    short m_depthBias; // the depth's bias
    u8 m_26;
    s8 m_clutAdd; // added to the CLUTs' high bytes
    u32 m_color;  // the colour
    u8 m_2C[0xA];
    short m_drawn; // how many faces were drawn
};
// The camera (cobjet.h's Camera)
struct Lens63 {
    u8 m_00[0x14];
    int m_14;
    u8 m_18[4];
    int m_1C;
};
struct Cam63 {
    u8 m_00[0x40];
    MATRIX m_40;
    u8 m_60[0xDC];
    Lens63 *m_lens;
};
extern Cam63 *D_800C8864;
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
extern u8 *D_800C8C70;     // the next free GPU packet
extern u_long *D_800CBDC0; // the ordering table
void ClearOTagR(u_long *ot, int n);
// The model's own ordering table
struct Ot63 {
    u_long *m_00;
    u_long *m_04;
    int m_08;
    int m_0C;
    int m_10; // its nearest depth
};
// 32 bytes per channel, from AnimUseScratchMatrices's new[]
struct Buf63 {
    int m_00[8];
    Buf63() {
    }
};
// The channels' values at 0x10, kept while they point to the buffers
struct Save63 {
    void **m_saved;
    Buf63 *m_scratch;
};

void AnimLinkParents(Anim63 *a);
void AnimPoseMatrices(Anim63 *a, MATRIX *m);
void AnimTreePositions(Node63 *n);
void func_80098DD4(Vec63 *lo, Vec63 *v);
void func_80098E38(Vec63 *hi, Vec63 *v);
void func_80099DA0(Vec63 *out, Vec63 *v, int shift);
Vec63 *func_800997D0(Vec63 *v, Vec63 *a);

void AnimDrawKind1(Anim63 *a, MATRIX *m);
void AnimDrawKind1Lit(Anim63 *a, MATRIX *m);
Save63 *AnimUseScratchMatrices(Anim63 *a);
void AnimRestoreMatrices(Anim63 *a, Save63 *s);
void AnimPartBounds(Anim63 *a, Node63 *n, Box63 *b);
void AnimTreeBounds(Anim63 *a, Node63 *n, Box63 *b);
void AnimSubtreeBounds(Anim63 *a, int i, Vec63 *lo, Vec63 *hi, int pose);
void AnimChannelBounds(Anim63 *a, int i, Vec63 *lo, Vec63 *hi, int pose);
}

static inline void VecCopyL63(Vec63 *d, Vec63 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec63(Vec63 *v, int x) {
    v->vx = v->vy = v->vz = x;
}

static inline void ZeroVec63(Vec63 *v) {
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
static inline void Tr63(Vec63 *v) {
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
 * instructions differ aligned, all in the top block: a->m_count in $v1 for
 * $a0, sh in $v0 for $a2 and the block's loads and stores in another
 * order, and s's address set after the
 * ctc2s (bias -= 12 is then between them, as the original's; with both
 * before, the lens product and bias move one register). */
void AnimDrawKind1(Anim63 *a, MATRIX *m) {
    Pt63 *pts;
    int zsf3, zsf4;
    Node63 *chans;
    int ng;
    int last;
    u_long *ot;
    int col;
    Model63 *model;
    s8 *order;
    Grp63 *g;
    u8 *spad;
    int i;
    // sh: the model's shift, then the clamped quotient (set twice, so a
    // global pseudo: the scratchpad's base then takes $a1, as the original's)
    int sh, sc, scale, size, w, d, bias, sz, otz, z0, r, k, near, ln;
    Lens63 *l;
    Ot63 sub;
    Ot63 *s;
    u_long *e;
    u_long *p;
    int cnt;
    // The division's constant, then the packet table: set twice, so sched1
    // keeps D_800C8C70's load above the table's stores (a value set once is
    // sunk to its first use), and dead across the call, so it keeps $a0
    int c;
    int nf;
    Face63 *f;

    GTE_CFC2(zsf3, 29);
    GTE_CFC2(zsf4, 30);
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    if (!m) {
        m = &D_800C8864->m_40;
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
    sh = model->m_shift;
    last -= 1;
    i = a->m_count + last;
    // The scale computed here and copied into its own variable where it's
    // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
    // scale lives past the depth clamp's branches.
    do {
        sc = 0x1000 << sh;
    } while (0);
    *(int *)(spad + 0x3F4) = a->m_color | 0x2C000000;
    bias = -a->m_depthBias;
    // size is the face loop's packet size too (one variable, the original's
    // $t0 in both): the loop's references give it the priority to take $t0
    // before m does
    size = MULSHIFT(model->m_size, 0x1199, 12);
    l = D_800C8864->m_lens;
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
    c = (int)D_800C8C70;
    s->m_00 = (u_long *)c;
    D_800C8C70 = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = D_800CBDC0 + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    cnt = 0;
    p = (u_long *)D_800C8C70;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    ot = sub.m_04;
    col = a->m_clutAdd << 24;
    if (i != 0) {
        int lst = last;

        do {
            nf = 0;
            if (i >= ng) {
                Node63 *c = &chans[*order++];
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
                Tr63((Vec63 *)&cm[5]);
                GTE_CFC2(fl, 3);
                fl = (fl << 16) >> 23;
                Tab63((s8 *)0x1F8003D0, fl);
                GTE_CFC2(fl, 4);
                do {
                    fl >>= 7;
                    Tab63((s8 *)0x1F8003D5, fl);
                } while (0);
                {
                    Part63 *pt = c->m_part;

                    n = pt->m_1A;
                    if (n) {
                        Pt63 *v = pts + pt->m_1C;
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
                            z0_ = v[0].z;
                            x1 = *(int *)&v[1];
                            z1 = v[1].z;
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
    D_800C8C70 = (u8 *)p;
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
 * NON_MATCHING: the frame is the original's, 851 instructions where the
 * original has 849, 95 differ aligned. Left: m and the face loop's
 * 0x07000000 swap $s4/$s5, the scratchpad's stores at the top come out
 * in another order (the original keeps them in source order, the globals'
 * loads moved up), and AnimDrawKind1's s/bias order and depth sum. The
 * lens product, its quotients and the packet table are AnimDrawKind1's
 * C (the two originals are the same there). */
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

void AnimDrawKind1Lit(Anim63 *a, MATRIX *m) {
    Pt63 *pts;
    int zsf3, zsf4;
    Node63 *chans;
    u32 *nrms;
    s8 *order;
    int ng;
    u_long *ot;
    int cnt;
    int col;
    Model63 *model;
    u8 *spad;
    Grp63 *g;
    int i;
    int sh, sc, scale, size, w, d, bias, sz, otz, z0, r, k, k2, near, ln;
    Lens63 *l;
    Ot63 sub;
    Ot63 *s;
    u_long *e;
    u_long *p;
    int nf;
    Face63 *f;
    int c; // the division's constant, then the packet table (as AnimDrawKind1)

    spad = (u8 *)0x1F800000;
    GTE_CFC2(zsf3, 29);
    GTE_CFC2(zsf4, 30);
    GTE_CTC2(0, 27);
    GTE_CTC2(0, 28);
    if (!m) {
        m = &D_800C8864->m_40;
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
    do {
        *(short *)0x1F8003E8 = D_800CBCCC;
    } while (0);
    *(int *)0x1F8003DC = D_800CBCB8;
    *(int *)0x1F8003E0 = D_800CBCBC;
    *(short *)0x1F8003EA = D_800CBCD0;
    *(int *)0x1F8003E4 = D_800CBCC0;
    GTE_MTC2(-1, 6);
    model = a->m_model;
    *(short *)0x1F8003EC = D_800CBCA4->m_02;
    order = model->m_order;
    ng = model->m_groupCount;
    g = model->m_groups;
    {
        int t = ng - 1;

        i = a->m_count + t;
    }
    do {
        sh = model->m_shift;
    } while (0);
    chans = a->m_chans;
    bias = -a->m_depthBias;
    // The scale computed here and copied into its own variable where it's
    // first used (the original's addu $t2/$t1 there): CSE keeps the copy as
    // scale lives past the depth clamp's branches.
    sc = 0x1000 << sh;
    nrms = model->m_normals;
    pts = model->m_points;
    // size is the face loop's packet size too, as AnimDrawKind1's
    size = MULSHIFT(model->m_size, 0x1199, 12);
    l = D_800C8864->m_lens;
    scale = sc;
    w = (scale >> 8) * l->m_14;
    // The lens product and its quotients as AnimDrawKind1's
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
    c = (int)D_800C8C70;
    s->m_00 = (u_long *)c;
    D_800C8C70 = (u8 *)((u_long *)c + 0x200);
    ClearOTagR((u_long *)c, 0x200);
    e = D_800CBDC0 + z0;
    *s->m_00 = *e;
    *e = (u_long)(s->m_00 + 0x1FF) & 0xFFFFFF;
    cnt = 0;
    p = (u_long *)D_800C8C70;
    s->m_10 = near - 0x80;
    s->m_04 = s->m_00;
    ot = sub.m_04;
    col = a->m_clutAdd << 24;
    if (i != 0) {
        int lst = ng - 1;

        do {
            nf = 0;
            if (i >= ng) {
                Node63 *c = &chans[*order++];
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
                Tr63((Vec63 *)&cm[5]);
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
                n = c->m_part->m_16;
                if (n) {
                    u32 *nv = nrms + c->m_part->m_1C;
                    Pt63 *v = pts + c->m_part->m_1C;
                    u8 *q = spad + c->m_part->m_1E - 8;
                    u32 mask;

                    GTE_LWC2(0, 0, v);
                    GTE_LWC2(1, 4, v);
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
                int z, b;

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
                    q = p;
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
                    GTE_SWC2(12, 8, q);
                    GTE_SWC2(13, 16, q);
                    GTE_SWC2(14, 24, q);
                    GTE_SWC2(12, 8, q2);
                    GTE_SWC2(13, 16, q2);
                    GTE_SWC2(14, 24, q2);
                    GTE_AVSZ3();
                    p[0] = 0x07000000;
                    q2[0] = 0x07000000;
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
                    p[0] = 0x09000000;
                    GTE_LWC2(16, 4, vd);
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
                do {
                    GTE_MFC2(z, 7);
                } while (0);
                fl = f->m_flags;
                b = (fl << 19) & 0xC0000000;
                b >>= 27;
                z += tab[(fl >> 14) & 7] + tab5[(fl >> 22) & 7];
                z += b;
                z -= sub.m_10;
                {
                    u_long *o = ot + (z & 0x1FF);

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
    D_800C8C70 = (u8 *)p;
    a->m_drawn = cnt;
    GTE_CTC2(zsf3, 29);
    GTE_CTC2(zsf4, 30);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_63", AnimDrawKind1Lit);
#endif

Save63 *AnimUseScratchMatrices(Anim63 *a) {
    Save63 *s = new Save63;
    Buf63 *b = new Buf63[a->m_count];
    void **p = new void *[a->m_count];
    int i;

    s->m_saved = p;
    s->m_scratch = b;
    for (i = 0; i < a->m_count; i++) {
        *p++ = a->m_chans[i].m_mat;
        a->m_chans[i].m_mat = b++;
    }
    AnimLinkParents(a);
    return s;
}

void AnimRestoreMatrices(Anim63 *a, Save63 *s) {
    void **p = s->m_saved;
    int i;

    for (i = 0; i < a->m_count; i++) {
        a->m_chans[i].m_mat = *p++;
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

void AnimPartBounds(Anim63 *a, Node63 *n, Box63 *b) {
    Model63 *m = a->m_model;
    Part63 *p = n->m_part;
    int sh = m->m_shift;
    int k = p->m_16;
    Pt63 *e = &m->m_points[p->m_1C];
    sh = 12 - sh;

    if (k) {
        int i;
        Vec63 *hi = &b->m_max;

        SetVec63(&b->m_min, 0x7FFFFFFF);
        SetVec63(hi, 0x80000000);
        for (i = 0; i < k; i++) {
            Vec63 v;
            Vec63 *pv = &v;

            v.vx = e[i].x << sh;
            v.vy = e[i].y << sh;
            v.vz = e[i].z << sh;
            func_80098DD4(&b->m_min, pv);
            func_80098E38(hi, pv);
        }
    } else {
        ZeroVec63(&b->m_min);
        ZeroVec63(&b->m_max);
    }
}

void AnimTreeBounds(Anim63 *a, Node63 *n, Box63 *out) {
    Box63 b;
    Box63 *pb = &b;
    Vec63 t;
    int sh = 12 - a->m_model->m_shift;

    AnimPartBounds(a, n, pb);
    func_80099DA0(&t, &n->m_pos, sh);
    func_800997D0(&pb->m_min, &t);
    func_800997D0(&pb->m_max, &t);
    func_80098DD4(&out->m_min, &pb->m_min);
    func_80098E38(&out->m_max, &pb->m_max);
    if (n->m_child) {
        AnimTreeBounds(a, n->m_child, out);
    }
    if (n->m_next) {
        AnimTreeBounds(a, n->m_next, out);
    }
}

void AnimSubtreeBounds(Anim63 *a, int i, Vec63 *lo, Vec63 *hi, int pose) {
    Box63 b;
    Box63 *pb = &b;
    Node63 *n = &a->m_chans[i];

    if (pose) {
        Save63 *s = AnimUseScratchMatrices(a);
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

void AnimChannelBounds(Anim63 *a, int i, Vec63 *lo, Vec63 *hi, int pose) {
    Box63 b;
    Box63 *pb = &b;
    int sh = 12 - a->m_model->m_shift;

    AnimPartBounds(a, &a->m_chans[i], pb);
    if (pose) {
        Save63 *s = AnimUseScratchMatrices(a);
        MATRIX m;

        IdentMat63(&m);
        AnimPoseMatrices(a, &m);
        AnimTreePositions(a->m_chans);
        AnimRestoreMatrices(a, s);
    }
    {
        Vec63 t;
        Vec63 *pt = &t;

        func_80099DA0(pt, &a->m_chans[i].m_pos, sh);
        func_800997D0(&pb->m_min, pt);
        func_800997D0(&pb->m_max, pt);
    }
    VecCopyL63(lo, &pb->m_min);
    VecCopyL63(hi, &b.m_max);
}
