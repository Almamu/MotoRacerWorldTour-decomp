#include "common.h"
#include "match.h"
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
/* Registers (39 aligned since group D98: the height pinned to $v1 and loaded into it in
 * both arms, the second arm's age a block-local; both arms then match, and what is left
 * is the join's ws in $a3 (tied to the pinned w; the original's $v1, after the scale's
 * mflo) and sxy/sz after it, the prologue's lens/gOtBuffer registers and n's store.
 * 45 aligned since group D81: the tag and the second sprite's 0x200000 in
 * variables of their own, m and the Z scale's h pinned, the second arm's height summed
 * into its load's variable and scaled into scale; see the write-up. 59 aligned since group D79: the ramps' c and w pinned to $a3, so d takes
 * $a2, and the colour a variable of its own pinned to $v1. Left there: the height's
 * d->m_b load and sum in $v1 (ours $a0/$a2) and its scaled value in scale's $t2, the
 * first arm's last MULSHIFT's registers, m's $v0 and the 0x9000000 constant's.
 * 81 aligned, 95 by position since group D73: three more do-whiles and
 * the second sprite's corners in the original's order; 89 and 108 since group D70:
 * q0 a register of its own, the saved registers in the original's order; 98 and 147 since group D19,
 * the Z scale factors in ParticlesDrawStreaks' shape and a pin; 104 and 153
 * before; 105 and 269, one instruction long, before group 1z; 172 aligned before
 * group 1x's greedy sweep). The len's do-while holds the reads of cx, the OT and
 * the prims with it (alone it held back len's load, a nop more). The particles
 * have the original's $fp, cz is spilled and len and the OT have $t8/$t9 as
 * there. Left: d in $a3 where the original has $a2, the spilled n's 0 stored
 * before the loop's pointers are set up (n = 0 after the CTC2s puts it there but
 * gives n $s3 before i), the lens in $a1 (the original's $v0, which the matrix
 * address now takes), the colour's c and the ramps' w and h a register off
 * (w and d swapped) and the MULSHIFTs' reloads (docs/matching/
 * issue-8-langimg-chunk07.md, groups 1s, D70 and D73). */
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
    // Workarounds (group D73): the rotation's load in a do { } while (0), and the
    // sprite's tag and the far colour's load below; the matrix address then takes the
    // original's $v0 (89 to 81 aligned with the other two).
    do {
        GTE_SET_ROT_VA(&cam->m_view);
    } while (0);
    lens = cam->m_lens;
    k = lens->m_1C << 16;
    {
        // The Z scale factors in ParticlesDrawStreaks' shape (the `<< 11` first), with a
        // workaround: the lens's m_14 pinned to $a0, the original's (104 to 98 aligned, group D19).
        register int w asm("$4") = lens->m_14;
        // h pinned to the original's $a1 (a workaround, group D81: free it takes $a3)
        register int h asm("$5") = w << 11;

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
    // Here rather than after the CTC2s: n's longer life puts it after i in global
    // alloc's order, so i takes $s3 and the sprite's words $s5-$s7 as in the
    // original (group D70).
    n = 0;
    GTE_CTC2(0, 7);
    GTE_CTC2(0, 28);
    spr = D_800CC030;
    last = 0;
    for (; i != 0; e++, i--) {
        ParticleDef *d;
        int dbl;
        u_long *q, *p0, *q0;
        int scale, flag, age, y, z, lim;
        // The height pinned to the original's $v1 (a workaround, group D98): with $v1 taken
        // over the second arm's MULSHIFT, its result and temporary take the original's
        // $a0/$a2, and e (which the temporary's $a2 conflicts with) the original's $t0
        register int h asm("$3");
        // Workarounds (group D79): the ramps' c and w pinned to the original's $a3. Free,
        // w prefers $a2 (its sra's) and d, which conflicts with it, skipped $a2 for $a3
        // (prune_preferences); with both pinned d takes the original's $a2 (81 to 66
        // aligned, w alone 92)
        register int w asm("$7");
        register int c asm("$7");

        if (!e->m_life) {
            continue;
        }
        p0 = p;
        q = p + 10;
        q0 = q;
        // A workaround: the original keeps the copy in a register of its own
        // ($t3, the second sprite's corners stored through it, q in $t4); CSE
        // would fold it back into q (98 to 89 aligned, group D70).
        OPAQUE(q0);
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
            // m pinned to the original's $v0 (a workaround, group D81: free it takes $a0, last's
            // register, after last's store)
            register int m asm("$2") = d->m_04 << 21;
            uv0 = ((int *)s)[0];
            tp = ((int *)s)[1];
            uv2 = ((u16 *)s)[4];
            uv3 = ((u16 *)s)[5];
            tp |= m;
        }
        // The tag a variable of its own and the second sprite's 0x200000 too (group D81): the
        // tag takes the original's $v0 and the 0x200000 $t7, and the second sprite's tag is
        // stored before the sum (free, the constant took $v0 and the tag $t7; 59 to 47 aligned)
        int tag = 0x9000000;
        do {
            p[0] = tag;
        } while (0);
        p[3] = uv0;
        p[5] = tp;
        p[7] = uv2;
        p[9] = uv3;
        if (dbl) {
            int k2 = 0x200000;

            q[0] = tag;
            q[3] = uv0;
            q[5] = tp + k2;
            q[7] = uv2;
            q[9] = uv3;
        }
        GTE_CFC2(flag, 31);
        if (flag) {
            continue;
        }
        GTE_MFC2(scale, 8);
        // The colour a variable of its own, in the original's $v1 (a workaround, group D79:
        // pinned, 62 to 59 aligned with the shifts in this order; free it takes $v0)
        register int col asm("$3") = d->m_38;
        do {
            GTE_LWC2(6, 0x34, d);
        } while (0);
        {
            int fb = (col >> 12) & 0xFF0;
            int fg;
            int fr;

            // A workaround (group D98): fg's shift and fr in a do { } while (0) and fg's
            // mask after it, for the original's order (sra, sll, and fr's mask first)
            do {
                fg = col >> 4;
                fr = col << 4 & 0xFF0;
            } while (0);
            fg &= 0xFF0;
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
            w = scale * (d->m_a[0] + c) >> 15;
            // loaded into the pinned h, so the MULSHIFT's result takes $a0 (group D98)
            h = d->m_b[0];
            h += MULSHIFT(e->m_b.m_step[0], age, e->m_b.m_shift[0]);
        } else {
            // The age past the middle a block-local (group D98): local alloc gives it
            // $a1, so the last MULSHIFT's temporary (an earlyclobber, a1 an input dying
            // there) skips $a1 for the original's $a2
            int a2 = age - d->m_mid;

            c = MULSHIFT(e->m_a.m_step[1], a2, e->m_a.m_shift[1]);
            w = scale * (d->m_a[1] + c) >> 15;
            // the sum into the load's variable, and the scaled height into scale (group D81): the
            // step and shift take the original's $t7 and $s1, the scaled value scale's $t2
            h = d->m_b[1];
            h += MULSHIFT(e->m_b.m_step[1], a2, e->m_b.m_shift[1]);
        }
        // The variables reused (group D98), as the original's registers show: the product
        // and the half width in the pinned h ($v1), the screen position and its x in w
        // ($a3), the depth in z ($a2, where the OT's z goes)
        h = scale * h;
        scale = h >> 15;
        h = w >> 1;
        GTE_MFC2(w, 14);
        GTE_MFC2(z, 19);
        y = w >> 16;
        GTE_MTC2(z, 17);
        GTE_MTC2(z, 18);
        w = (short)w;
        GTE_AVSZ3();
        {
            int x0 = (w - h) & 0xFFFF;
            int y0 = (y - scale) << 16;
            int a = x0 | y0;
            int x1 = (w + h) & 0xFFFF;
            int b = x1 | y0;
            int y1 = y << 16;
            int cc = x1 | y1;
            int dd = x0 | y1;

            p[2] = a;
            p[4] = b;
            p[8] = cc;
            p[6] = dd;
            if (dbl) {
                q0[2] = a;
                q0[4] = b;
                q0[8] = cc;
                q0[6] = dd;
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
