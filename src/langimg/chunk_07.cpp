#include "common.h"
#include "langimg/frustum.h"
#include "langimg/race.h"
#include "langimg/cobjet.h"
#include "langimg/ui.h"
#include "langimg/particle.h"
#include "langimg/skidmark.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/vecmath.h"

/* The game's code built with GCC 2.91.66, -G8, unsplit addresses
 * (docs/matching/issue-8-langimg-chunk07.md). */

extern "C" {
// chunk_68's a - b (it returns dst), declared void where SkidMarksPlace
// calls it
void VecSubToV(Vector3 *dst, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void func_800200E4(void);
void PosFromVec_07(SVECTOR *out, Vector3 *in); // this chunk's copy of anim.h's PosFromVec
int func_800B6318(void);                       // rand
}

/* GTE_SET_ROT_VA with each of its ten instructions an asm of its own,
 * and GTE_SET_TRANS_0 as three GTE_CTC2s: the same code, but more insns
 * in the RTL, which lengthens the lives of the loop counters set before
 * them (ParticlesDrawStreaks's i, ParticlesDrawLines's count) and moves them below the
 * camera's position and the &m_prev.vz giv in global alloc's order, as in
 * the original (group 1ak, found by comparing the two twins) */
#define GTE_SET_ROT_VA_SPLIT(m) \
    __asm__ volatile("lw $3, 0(%0)" : : "r"(m) : "$3"); \
    __asm__ volatile("lw $4, 4(%0)" : : "r"(m) : "$4"); \
    __asm__ volatile("ctc2 $3, $0"); \
    __asm__ volatile("ctc2 $4, $1"); \
    __asm__ volatile("lw $3, 8(%0)" : : "r"(m) : "$3"); \
    __asm__ volatile("lw $4, 12(%0)" : : "r"(m) : "$4"); \
    __asm__ volatile("ctc2 $3, $2"); \
    __asm__ volatile("lw $3, 16(%0)" : : "r"(m) : "$3"); \
    __asm__ volatile("ctc2 $4, $3"); \
    __asm__ volatile("ctc2 $3, $4")
#define GTE_SET_TRANS_0_SPLIT() \
    GTE_CTC2(0, 5); \
    GTE_CTC2(0, 6); \
    GTE_CTC2(0, 7)

#ifdef NON_MATCHING
/* Registers (98 aligned, 147 by position since group D19, the Z scale factors in
 * ParticlesDrawStreaks' shape and a pin; 104 and 153 before; 105 and 269, one instruction
 * long, before group 1z; 172 aligned before group 1x's greedy sweep). The
 * len's do-while holds the reads of cx, the OT and the prims with it (alone
 * it held back len's load, a nop more). The particles have the original's $fp, cz is spilled and len
 * and the OT have $t8/$t9 as there; left: q0 is spilled (the original's
 * $t3, with the corners of the second sprite stored through it), so the
 * counter n keeps $s2 where the original spills it, and the MULSHIFTs'
 * reloads take other registers (docs/matching/issue-8-langimg-chunk07.md,
 * group 1s). */
extern "C" u8 *D_800CC030[]; // the sprites: uv0 and clut, uv1 and tpage, uv2, uv3

#define GTE_DPCS() __asm__ volatile("nop\n\tnop\n\t.word 0x4A780010")
#define GTE_RTPS_ONLY() __asm__ volatile(".word 0x4A180001")

/* The particles drawn as sprites (POLY_FT4, 9 words), through the camera:
 * the particle's sprite (D_800CC030, by m_28), sized by the depth cue
 * (m_58 the scale, IR0 after rtps) and its two ramps, coloured by depth
 * cueing its colour towards its far colour by its age. Drawn twice for
 * the particles that ask for it, the second with the next blend mode.
 * Lines (ParticlesDrawStreaks) if m_streaks is set; the count drawn in m_drawn. */
static inline int OtZ07(int z, int lim, int len) {
    if (z >= lim) {
        z = len - 6;
    }
    return z;
}

void ParticlesDraw(Particles *ps) {
    Camera *cam;
    CameraLens *lens;
    int k;
    u_long *ot;
    u_long *p;
    int len;
    int cx;
    int cy;
    int cz;
    int n;
    int last;
    Particle *e;
    int i;
    int uv0, tp, uv2, uv3;
    u8 **spr;

    ParticlesDrawLines(ps);
    i = 100;
    if (ps->m_streaks) {
        ParticlesDrawStreaks(ps);
        return;
    }
    e = ps->m_items;
    cam = gCamera;
    GTE_SET_ROT_VA(&cam->m_view);
    do {
        lens = cam->m_lens;
    } while (0);
    k = lens->m_1C << 16;
    {
        // The Z scale factors in ParticlesDrawStreaks' shape (the `<< 11` first), with a
        // workaround: the lens's m_14 pinned to $a0, the original's (104 to 98 aligned, group D19).
        register int w asm("$4") = lens->m_14;
        int h = w << 11;

        GTE_SET_ZSF(k / ((w << 12) + h), k / (w << 13));
    }
    do {
        len = gOtBuffer->m_len;
        cx = cam->m_pos.vx;
        ot = gOt;
        p = (u_long *)gPacketNext;
    } while (0);
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    ot -= 50;
    GTE_CTC2(0, 5);
    GTE_CTC2(0, 6);
    GTE_CTC2(0, 7);
    GTE_CTC2(0, 28);
    n = 0;
    spr = D_800CC030;
    last = 0;
    for (; i != 0; i--, e++) {
        ParticleDef *d;
        int dbl;
        u_long *q, *p0, *q0;
        int ws, scale, flag, c, age, w, h, sxy, sz, x, y, z, lim;

        if (!e->m_life) {
            continue;
        }
        p0 = p;
        q = p + 10;
        q0 = q;
        {
            int ax = e->m_pos.vx - cx;
            int ay = e->m_pos.vy - cy;
            int az = e->m_pos.vz - cz;

            ax >>= 5;
            ay >>= 5;
            az >>= 5;

            GTE_MTC2(XY(ax, ay), 0);
            GTE_MTC2(az, 1);
        }
        GTE_CTC2((u16)e->m_58, 27);
        GTE_RTPS();
        d = e->m_def;
        dbl = d->m_05;
        if (last != e->m_28) {
            u8 *s = spr[e->m_28];

            do {
                last = e->m_28;
            } while (0);
            uv0 = ((int *)s)[0];
            tp = ((int *)s)[1];
            uv2 = ((u16 *)s)[4];
            uv3 = ((u16 *)s)[5];
            tp |= d->m_04 << 21;
        }
        p[3] = uv0;
        p[5] = tp;
        p[0] = 0x9000000;
        do {
            p[7] = uv2;
        } while (0);
        p[9] = uv3;
        if (dbl) {
            q[0] = 0x9000000;
            q[3] = uv0;
            q[5] = tp + 0x200000;
            q[7] = uv2;
            q[9] = uv3;
        }
        GTE_CFC2(flag, 31);
        if (flag) {
            continue;
        }
        GTE_MFC2(scale, 8);
        c = d->m_38;
        GTE_LWC2(6, 0x34, d);
        {
            int fb = (c >> 12) & 0xFF0;
            int fr = (c << 4) & 0xFF0;
            int fg = (c >> 4) & 0xFF0;

            GTE_CTC2(fr, 21);
            GTE_CTC2(fg, 22);
            GTE_CTC2(fb, 23);
        }
        GTE_MTC2((u16)e->m_alpha, 8);
        GTE_DPCS();
        GTE_SWC2(22, 4, p0);
        do {
            lim = len - 5;
        } while (0);
        if (dbl) {
            GTE_SWC2(22, 4, q0);
        }
        age = e->m_alpha;
        if (age < d->m_mid) {
            c = MULSHIFT(e->m_a.m_step[0], age, e->m_a.m_shift[0]);
            h = d->m_b[0] + MULSHIFT(e->m_b.m_step[0], age, e->m_b.m_shift[0]);
            w = scale * (d->m_a[0] + c) >> 15;
        } else {
            age -= d->m_mid;
            c = MULSHIFT(e->m_a.m_step[1], age, e->m_a.m_shift[1]);
            w = scale * (d->m_a[1] + c) >> 15;
            h = d->m_b[1] + MULSHIFT(e->m_b.m_step[1], age, e->m_b.m_shift[1]);
        }
        h = scale * h >> 15;
        ws = w >> 1;
        GTE_MFC2(sxy, 14);
        GTE_MFC2(sz, 19);
        y = sxy >> 16;
        GTE_MTC2(sz, 17);
        GTE_MTC2(sz, 18);
        x = (short)sxy;
        GTE_AVSZ3();
        {
            int x0 = (x - ws) & 0xFFFF;
            int y0 = (y - h) << 16;
            int a = x0 | y0;
            int x1 = (x + ws) & 0xFFFF;
            int b = x1 | y0;
            int y1 = y << 16;
            int cc = x1 | y1;
            int dd = x0 | y1;

            p[2] = a;
            p[4] = b;
            p[8] = cc;
            p[6] = dd;
            if (dbl) {
                q[4] = b;
                q[8] = cc;
                q[6] = dd;
                q[2] = a;
            }
        }
        GTE_MFC2(z, 7);
        ADD_PRIM_E(ot + OtZ07(z, lim, len), p);
        p = q0;
        if (dbl) {
            ADD_PRIM_E(ot + OtZ07(z, lim, len), p);
            p = q + 10;
        }
        n++;
    }
    gPacketNext = (u8 *)p;
    ps->m_drawn = n;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_07", ParticlesDraw);
#endif

/* The particles drawn as lines (LINE_F2, white) from their position to
 * their last one, through the camera; the count drawn in m_drawn. Written
 * as its twin ParticlesDrawLines (the same code where the two originals are the
 * same); the count's li goes up among the prologue's stores. */
void ParticlesDrawStreaks(Particles *ps) {
    Camera *cam = gCamera;
    CameraLens *lens;
    int k;
    int code;
    int tag;
    u_long *ot;
    u_long *p;
    int len;
    int cx;
    int cy;
    int cz;
    int n;
    Particle *e;
    int i;

    i = 100;
    GTE_SET_ROT_VA_SPLIT(&cam->m_view);
    do {
        lens = cam->m_lens;
    } while (0);
    k = lens->m_1C << 16;
    {
        int h = lens->m_14 << 11;
        GTE_SET_ZSF(k / ((lens->m_14 << 12) + h), k / (lens->m_14 << 13));
    }
    code = 0x40FFFFFF;
    ot = gOt;
    p = (u_long *)gPacketNext;
    len = gOtBuffer->m_len;
    cx = cam->m_pos.vx;
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    ot -= 50;
    GTE_SET_TRANS_0_SPLIT();
    n = 0;
    tag = 0x3000000;
    e = ps->m_items;
    for (; i != 0; e++, i--) {
        u_long *q = p;
        int z;

        if (!e->m_life) {
            continue;
        }
        {
            int ax = e->m_pos.vx - cx;
            int ay = e->m_pos.vy - cy;
            int az = e->m_pos.vz - cz;
            int bx = e->m_prev.vx - cx;
            int by = e->m_prev.vy - cy;
            int bz = e->m_prev.vz - cz;
            int xy;

            do {
                ax >>= 5;
                ay >>= 5;
                az >>= 5;
            } while (0);
            bx >>= 5;
            by >>= 5;
            bz >>= 5;
            GTE_MTC2(XY(ax, ay), 0);
            GTE_MTC2(az, 1);
            xy = XY(bx, by);
            GTE_MTC2(xy, 2);
            GTE_MTC2(bz, 3);
            GTE_MTC2(xy, 4);
            GTE_MTC2(bz, 5);
        }
        GTE_RTPT();
        p[0] = tag;
        p[1] = code;
        {
            int flag;

            GTE_CFC2(flag, 31);
            if (flag) {
                continue;
            }
        }
        GTE_AVSZ3();
        GTE_SWC2(12, 8, q);
        GTE_SWC2(13, 12, q);
        GTE_MFC2(z, 7);
        if (z >= len - 5) {
            z = len - 6;
        }
        {
            u_long *o = ot + z;

            ADD_PRIM(o, p);
        }
        p += 4;
        n++;
    }
    ps->m_drawn = n;
    gPacketNext = (u8 *)p;
}

/* The lines queued for the frame drawn (LINE_F2, white) as ParticlesDrawStreaks
 * draws the particles, and the queue emptied. */
void ParticlesDrawLines(Particles *ps) {
    Camera *cam = gCamera;
    CameraLens *lens;
    int count = ps->m_nlines;
    int k;
    int code;
    int tag;
    u_long *ot;
    u_long *p;
    int len;
    int cx;
    int cy;
    int cz;
    Particle *e;

    GTE_SET_ROT_VA_SPLIT(&cam->m_view);
    do {
        lens = cam->m_lens;
    } while (0);
    k = lens->m_1C << 16;
    {
        int h = lens->m_14 << 11;
        GTE_SET_ZSF(k / ((lens->m_14 << 12) + h), k / (lens->m_14 << 13));
    }
    code = 0x40FFFFFF;
    len = gOtBuffer->m_len;
    p = (u_long *)gPacketNext;
    ot = gOt;
    cx = cam->m_pos.vx;
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    GTE_SET_TRANS_0_SPLIT();
    tag = 0x3000000;
    for (e = ps->m_lines; count != 0; e++, count--) {
        u_long *q = p;
        int z;

        {
            int ax = e->m_pos.vx - cx;
            int ay = e->m_pos.vy - cy;
            int az = e->m_pos.vz - cz;
            int bx = e->m_prev.vx - cx;
            int by = e->m_prev.vy - cy;
            int bz = e->m_prev.vz - cz;
            int xy;

            do {
                ax >>= 5;
                ay >>= 5;
                az >>= 5;
            } while (0);
            bx >>= 5;
            by >>= 5;
            bz >>= 5;
            GTE_MTC2(XY(ax, ay), 0);
            GTE_MTC2(az, 1);
            xy = XY(bx, by);
            GTE_MTC2(xy, 2);
            GTE_MTC2(bz, 3);
            GTE_MTC2(xy, 4);
            GTE_MTC2(bz, 5);
        }
        GTE_RTPT();
        p[0] = tag;
        p[1] = code;
        {
            int flag;

            GTE_CFC2(flag, 31);
            if (flag) {
                continue;
            }
        }
        GTE_AVSZ3();
        GTE_SWC2(12, 8, q);
        GTE_SWC2(13, 12, q);
        GTE_MFC2(z, 7);
        if (z >= len - 5) {
            z = len - 6;
        }
        {
            u_long *o = ot + z;

            ADD_PRIM(o, p);
        }
        p += 4;
    }
    ps->m_nlines = 0;
    gPacketNext = (u8 *)p;
}

void func_800200E4(void) {
}

void SkidNodeInit(SkidNode *n) {
    n->m_next = SKID_NONE;
    n->m_prev = SKID_NONE;
    n->m_mark = -1;
}

/* The node's next, or 0. */
SkidNode *SkidNodeNext(SkidNode *n) {
    SkidNode *r = 0;

    if (n->m_next != SKID_NONE) {
        r = n + n->m_next;
    }
    return r;
}

/* Links n after the node d away. */
void SkidNodeLink(SkidNode *n, int d) {
    n->m_prev = d;
    n[(short)d].m_next = -d;
}

/* Unlinks a node from its previous; returns its slot if it was its slot's
 * first, -1 otherwise. */
int SkidNodeUnlinkPrev(SkidNode *n) {
    int r = -1;

    if (n->m_mark != -1) {
        if (n->m_prev != SKID_NONE) {
            n[n->m_prev].m_next = SKID_NONE;
            n->m_prev = SKID_NONE;
        } else {
            r = n->m_mark;
        }
        n->m_mark = -1;
    }
    return r;
}

/* Unlinks a node from its next; returns the next, or 0. */
SkidNode *SkidNodeUnlinkNext(SkidNode *n) {
    SkidNode *r = 0;

    if (n->m_mark != -1) {
        if (n->m_next != SKID_NONE) {
            r = n + n->m_next;
            r->m_prev = SKID_NONE;
            n->m_next = SKID_NONE;
        }
        n->m_mark = -1;
    }
    return r;
}

void SkidMarkInit(SkidMark *s) {
    s->m_first = SKID_NONE;
}

int SkidMarkTakeFirst(SkidMark *s) {
    int r = s->m_first;

    s->m_first = SKID_NONE;
    return r;
}

void SkidMarksReset(SkidMarks *p) {
    int i;

    p->m_nextMark = 0;
    p->m_nextNode = 0;
    if (p->m_nodes) {
        for (i = 0; i < p->m_count; i++) {
            SkidNodeInit(&p->m_nodes[i]);
        }
    }
    for (i = 0; (u32)i < 200; i++) {
        SkidMarkInit(&p->m_marks[i]);
    }
}

/* Gives the pool its memory: as many nodes as fit, 1600 at most. Returns
 * what's left. */
int SkidMarksAlloc(SkidMarks *p, SkidNode *mem, u32 size) {
    int n = size / sizeof(SkidNode);

    if (n > 1600) {
        n = 1600;
    }
    p->m_count = n;
    p->m_nodes = mem;
    return size - (short)n * sizeof(SkidNode);
}

/* Empties a slot. */
void SkidMarksFreeMark(SkidMarks *p, int slot) {
    int i = SkidMarkTakeFirst(&p->m_marks[slot]);

    if (i != SKID_NONE) {
        SkidNode *n = &p->m_nodes[i];

        while ((n = SkidNodeUnlinkNext(n))) {
        }
    }
}

/* Takes a node out; its slot emptied if it was the first. */
void SkidMarksFreeNode(SkidMarks *p, int i) {
    int slot = SkidNodeUnlinkPrev(&p->m_nodes[i]);

    if (slot != -1) {
        SkidMarkTakeFirst(&p->m_marks[slot]);
    }
}

static inline void VecSet07(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecCopy07(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecFromAng07(Vector3 *d, SkidAngles *a) {
    int x = a->x;
    int y = a->y;
    int z = a->z;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A node's ends from a matrix and a width at a position; its slot's box
 * grown to them and its angles. */
static inline void Rot07(Vector3 *v) {
    VecRotateGte(v, v);
}

/* A node's two ends placed by the matrix, its slot's box grown to them, the
 * previous node turned towards it (VecSubTo called through a void
 * declaration, as this caller saw it). */
void SkidMarksPlace(SkidMarks *p, MATRIX *m, Vector3 *pos, int w, int slot) {
    Vector3 l, r, f, u, n, d, e, g, h, k, q, sv, t, x;
    SkidNode *nd;
    int sz, sx, sy;

    VecSet07(&l, -w / 2, 0, 0);
    r.vx = w / 2;
    r.vy = 0;
    r.vz = 0;
    VecRotate(m, &l, &l);
    Rot07(&r);
    VecAdd(&l, pos);
    VecAdd(&r, pos);
    VecSubToV(&e, &r, &l);
    VecCopy07(&f, &e);
    VecShrTo(&e, &l, 12);
    VecCopy07(&n, &e);
    VecShlTo(&e, &n, 12);
    VecCopy07(&d, &e);
    VecSubToV(&e, &l, &d);
    VecCopy07(&u, &e);
    {
        int s = p->m_marks[slot].m_0C;

        VecCopy07(&e, &p->m_marks[slot].m_pos);
        VecCopy07(&g, &p->m_marks[slot].m_pos);
        VecSubScalar(&e, s);
        VecAddScalar(&g, s);
    }
    VecMin(&e, &l);
    VecMax(&g, &l);
    VecMin(&e, &r);
    VecMax(&g, &r);
    {
        Vector3 *ph = &h;

        VecAddTo(&k, &e, &g);
        VecShrTo(ph, &k, 1);
    }
    VecCopy07(&p->m_marks[slot].m_pos, &h);
    sy = g.vy - e.vy;
    sx = g.vx - e.vx;
    if (sy < sx) {
        sy = sx;
    }
    sz = g.vz - e.vz;
    if (sz < sy) {
        sz = sy;
    }
    p->m_marks[slot].m_0C = sz >> 1;
    nd = SkidNodeNext(&p->m_nodes[p->m_nextNode]);
    if (nd) {
        int hx = nd->m_06;
        int hy = nd->m_0E;
        int hz = nd->m_16;

        h.vx = hx;
        h.vy = hy;
        h.vz = hz;
        VecFromAng07(&t, &p->m_marks[slot].m_10);
        VecShlTo(&sv, &t, 7);
        VecCopy07(&q, &sv);
        VecAdd(&q, &h);
        VecShrTo(&x, &l, 5);
        VecSubToV(&sv, &q, &x);
        VecCopy07(&h, &sv);
        nd->m_06 = h.vx;
        nd->m_0E = h.vy;
        nd->m_16 = h.vz;
    }
    PosFromVec_07((SVECTOR *)&h, &n);
    p->m_marks[slot].m_10 = *(SkidAngles *)&h;
    VecShr(&l, 5);
    VecShr(&u, 5);
    VecShr(&f, 5);
    p->m_nodes[p->m_nextNode].m_06 = u.vx;
    p->m_nodes[p->m_nextNode].m_0E = u.vy;
    p->m_nodes[p->m_nextNode].m_16 = u.vz;
    p->m_nodes[p->m_nextNode].m_1E = f.vx;
    p->m_nodes[p->m_nextNode].m_1F = f.vz;
}

void SkidMarksAdvance(SkidMarks *p) {
    if (++p->m_nextNode == p->m_count) {
        p->m_nextNode = 0;
    }
}

/* Copies a vector, read first (SkidMarksStart needs it as an inline) */
static inline void VecCopy(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* Adds a position at the cursors: a node and a slot. Returns the handle,
 * the node's index and the slot's. */
int SkidMarksStart(SkidMarks *p, int a, Vector3 *pos, int c) {
    int r;

    SkidMarksFreeNode(p, p->m_nextNode);
    SkidMarksFreeMark(p, p->m_nextMark);
    VecCopy(&p->m_marks[p->m_nextMark].m_pos, pos);
    p->m_marks[p->m_nextMark].m_0C = 0;
    SkidMarksPlace(p, (MATRIX *)a, pos, c, p->m_nextMark);
    p->m_nodes[p->m_nextNode].m_mark = p->m_nextMark;
    p->m_marks[p->m_nextMark].m_first = p->m_nextNode;
    r = (p->m_nextNode << 16) | p->m_nextMark;
    SkidMarksAdvance(p);
    if ((u16)++p->m_nextMark == 200) {
        p->m_nextMark = 0;
    }
    return r;
}

/* Adds a node to a handle's slot, linked to the handle's node. Returns
 * the new handle, or -1. */
int SkidMarksAdd(SkidMarks *p, int handle, int a, Vector3 *pos, int c) {
    if (handle != -1) {
        int i = handle >> 16;
        int slot = p->m_nodes[i].m_mark;

        if (slot != (handle & 0xFFFF)) {
            handle = -1;
        } else {
            SkidMarksFreeNode(p, p->m_nextNode);
            SkidNodeLink(&p->m_nodes[i], p->m_nextNode - i);
            p->m_nodes[p->m_nextNode].m_mark = slot;
            SkidMarksPlace(p, (MATRIX *)a, pos, c, slot);
            p->m_marks[slot].m_first = p->m_nextNode;
            handle = (p->m_nextNode << 16) | slot;
            SkidMarksAdvance(p);
            return handle;
        }
    }
    return handle;
}

/* The slots seen, in the scratchpad, then drawn. */
void SkidMarksDraw(SkidMarks *p) {
    SkidMarksCull(p, (u8 *)0x1F800000);
    SkidMarksDrawSeen(p, (u8 *)0x1F800000);
}

/* Which slots the camera sees: a sphere 1.5 times the slot's size, in
 * front of the camera and within the frustum's distance. */
void SkidMarksCull(SkidMarks *p, u8 *seen) {
    Frustum *r = &gFrustum;
    SkidMark *s = p->m_marks;
    int i = 200;
    int far = r->m_far >> 8;
    int cx = gCamera->m_pos.vx;
    int cy = gCamera->m_pos.vy;
    int cz = gCamera->m_pos.vz;

    FrustumCullBegin(r, 0);
    do {
        int v = 0;

        if (s->m_first != SKID_NONE) {
            int radius = s->m_0C;
            int x = s->m_pos.vx;
            int y = s->m_pos.vy;
            int z = s->m_pos.vz;
            int sx;
            int sy;
            int ok;

            x -= cx;
            y -= cy;
            z -= cz;
            radius += radius >> 1;
            radius >>= 8;
            sx = x >> 8;
            sy = y >> 8;
            z >>= 8;
            GTE_SET_IR(sx, sy, z);
            GTE_MVMVA_LIR();
            GTE_GET_MAC(sx, sy, z);
            ok = 0;
            if (sx < radius && sy < radius && z < radius) {
                int ny = -sy;

                ok = ny < far + radius;
            }
            v = ok;
        }
        *seen = v;
        s++;
        seen++;
    } while (--i);
    FrustumCullEnd(r);
}

#ifdef NON_MATCHING
/* Compiled, not hand-written (group D22): this draft gives the original's frame, its eleven
 * spill slots in the same places (0 to 0x28: the camera's position, len, the OT, the sprite's
 * three words, the two restart pointers, the z field's pointer) and its first 95 instructions
 * exactly, the $s6 spill register included, when compiled with -msplit-addresses: the original
 * splits D_800CC0E8's %hi and %lo into two registers, while SkidMarksCull before it needs the
 * chunk's unsplit addresses, so it was likely a file of its own (a chunk split away from
 * chunk_07 would need a re-split). 190 aligned split, 198 as built, 284 instructions to 282.
 * Left: global alloc's choices in the loops. The
 * original spills the z field's pointer and keeps 0x3E000000 in $s7 and -32000 in $s5 (set
 * per mark); here the pointer gets a register, the constant is rematerialised at its use, and
 * the mark's x and z and the node's quad corners take other registers. */
// The skid marks' sprite: uv0 and clut, uv1 and tpage, uv2, uv3
struct SkidSprite {
    u32 m_00;
    u32 m_04;
    u16 m_08;
    u16 m_0A;
};
extern "C" SkidSprite *D_800CC0E8[];
// The pool and the count of quads SkidMarksDrawSeen leaves after it
struct SkidMarksDrawn {
    SkidMarks m;
    int m_drawn; // 0x12CC
};

/* The marks seen drawn, newest first, each node a quad from the previous
 * node's two ends to its own (a gouraud one fading to black for the last),
 * 200 quads at most. */
void SkidMarksDrawSeen(SkidMarks *p, u8 *seen_) {
    register u8 *seen asm("$5") = seen_; // pinned: kept in $a1, as the original
    Camera *cam = gCamera;
    CameraLens *lens;
    int k;
    int cx;
    int cy;
    int cz;
    int len;
    u_long *ot;
    u32 uv0;
    u32 uv2;
    u32 uv3;
    SkidMark *end;
    u8 *seenEnd;
    SkidMark *s;
    u32 tp;
    register u32 code asm("$25"); // pinned: $t9, as the original
    u_long *pk;
    int n;
    int i;
    SkidSprite *spr;

    cx = cam->m_pos.vx;
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    cx >>= 5;
    cy >>= 5;
    cz >>= 5;
    GTE_SET_ROT_VA_SPLIT(&cam->m_view);
    GTE_SET_TRANS_0_SPLIT();
    lens = cam->m_lens;
    k = lens->m_1C << 16;
    {
        int h = lens->m_14 << 11;
        GTE_SET_ZSF(k / ((lens->m_14 << 12) + h), k / (lens->m_14 << 13));
    }
    code = 0x2E202020;
    spr = D_800CC0E8[0];
    s = &p->m_marks[200];
    ot = gOt;
    seen += 200;
    seenEnd = seen;
    end = s;
    ot -= 50;
    len = gOtBuffer->m_len;
    uv0 = spr->m_00;
    n = 0;
    uv2 = spr->m_08;
    i = 200;
    uv3 = spr->m_0A;
    pk = (u_long *)gPacketNext;
    tp = spr->m_04 | 0x400000;
    for (;;) {
        for (; i != 0; i--) {
            s--;
            seen--;
            if (*(s8 *)seen != 0 && s->m_first != SKID_NONE) {
                int next = s->m_first;
                int size = 0;
                u32 gt = 0x3E000000;
                int x = s->m_10.x;
                int y = s->m_10.y;
                int z = s->m_10.z;
                SkidNode *nd = &p->m_nodes[next];
                u32 xy0;
                u32 xy1;
                int z1;
                u32 sx0;
                u32 sx1;

                x = (x << 7) - cx;
                y = (y << 7) - cy;
                z = (z << 7) - cz;
                x += nd->m_06;
                y += nd->m_0E;
                z += nd->m_16;
                xy0 = (x & 0xFFFF) | (y << 16);
                {
                    int x1 = (s8)nd->m_1E + x;

                    z1 = (s8)nd->m_1F + z;
                    xy1 = (x1 & 0xFFFF) | (y << 16);
                }
                do {
                    GTE_MTC2(xy0, 0);
                    GTE_MTC2(z, 1);
                    GTE_MTC2(xy1, 2);
                    GTE_MTC2(z1, 3);
                    GTE_MTC2(xy1, 4);
                    GTE_MTC2(z1, 5);
                    next = nd->m_next;
                    GTE_RTPT_B();
                    nd += next;
                    if (next != SKID_NONE) {
                        x += nd->m_06;
                        y += nd->m_0E;
                        z += nd->m_16;
                        xy0 = (x & 0xFFFF) | (y << 16);
                        z1 = (s8)nd->m_1F + z;
                        xy1 = (((s8)nd->m_1E + x) & 0xFFFF) | (y << 16);
                    }
                    {
                        int flag;

                        GTE_CFC2(flag, 31);
                        if (flag) {
                            size = 0;
                            continue;
                        }
                    }
                    if (size) {
                        int lim;
                        int oz;

                        GTE_AVSZ3();
                        lim = len - 5;
                        if (next == SKID_NONE) {
                            pk[0] = 0xC000000;
                            pk[1] = gt;
                            pk[3] = uv0;
                            pk[4] = gt;
                            pk[6] = tp;
                            pk[7] = code;
                            pk[9] = uv2;
                            pk[10] = code;
                            pk[12] = uv3;
                            GTE_SWC2(12, 8, pk);
                            GTE_SWC2(13, 20, pk);
                            size = 0x34;
                            pk[8] = sx0;
                            pk[11] = sx1;
                        } else {
                            pk[0] = 0x9000000;
                            pk[1] = code;
                            pk[5] = tp;
                            pk[3] = uv0;
                            pk[7] = uv2;
                            pk[9] = uv3;
                            GTE_SWC2(12, 8, pk);
                            GTE_SWC2(13, 16, pk);
                            size = 0x28;
                            pk[6] = sx0;
                            pk[8] = sx1;
                        }
                        GTE_MFC2(oz, 7);
                        if (oz >= lim) {
                            oz = len - 6;
                        }
                        ADD_PRIM(ot + oz, pk);
                        if (++n > 200) {
                            goto done;
                        }
                        pk = (u_long *)((u8 *)pk + size);
                    }
                    size = 1;
                    GTE_MFC2(sx0, 12);
                    GTE_MFC2(sx1, 13);
                } while (next != SKID_NONE);
            }
        }
        if (s == p->m_marks && p->m_nextMark != 0) {
            i = 200 - p->m_nextMark;
            s = end;
            seen = seenEnd;
            continue;
        }
        break;
    }
done:
    ((SkidMarksDrawn *)p)->m_drawn = n;
    gPacketNext = (u8 *)pk;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_07", SkidMarksDrawSeen);
#endif

/* The random table, made by its first user. */
void RandomFractionsInit(void) {
    u32 i;

    if (++gRandomFractionsRefs == 1) {
        for (i = 0; i < 256; i++) {
            gRandomFractions[i] = (func_800B6318() << 12) / 32767;
        }
    }
}

void PosFromVec_07(SVECTOR *out, Vector3 *in) {
    short *s = (short *)in;
    int x = s[0];
    int y = s[2];
    int z = s[4];

    out->vx = x;
    out->vy = y;
    out->vz = z;
}
