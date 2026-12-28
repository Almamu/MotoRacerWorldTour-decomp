#include "common.h"
#include "langimg/frustum.h"
#include "langimg/race.h"
#include "langimg/ui.h"
#include "langimg/particle.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/bike.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "match.h"
#include "langimg/cobjet.h"
#include "langimg/skidmark.h"
#include "langimg/loading.h"

/* The particles' and skid marks' file (docs/source_files.md), GCC 2.91.66, -G8, split
 * addresses, -fmove-all-movables: from chunk_06's ParticlesReset to PosFromVec_07, its
 * deferred inline (docs/matching/issue-7-langimg-chunk06.md, issue-8-langimg-chunk07.md). */

void ParticlesReset(Particles *p) {
    Particle *q;
    int i;

    p->m_next = 0;
    p->m_live = 0;
    p->m_drawn = 0;
    p->m_streaks = 0;
    i = 100;
    q = p->m_items;
    do {
        q->m_life = 0;
        q++;
    } while (--i);
    p->m_nlines = 0;
}

static inline void VecCopy06(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The particles' kinds and the next random fraction: the particles' .data (0x800C4994)
ParticleDef gParticleDefs[14] = {
    {0,
     38,
     1,
     0,
     1,
     409,
     0,
     -614,
     4096,
     409,
     819,
     20,
     30,
     {3072, 6553, 8192},
     {3072, 6553, 8192},
     2048,
     {1600, 2400},
     0,
     409,
     0,
     0x2E303030,
     0xA0A0A,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     1,
     409,
     0,
     -614,
     4096,
     409,
     819,
     20,
     30,
     {3072, 6553, 8192},
     {3072, 6553, 8192},
     2048,
     {1600, 2400},
     0,
     409,
     0,
     0x2E303030,
     0xA0A0A,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     1,
     819,
     0,
     -81,
     4096,
     2867,
     0,
     20,
     25,
     {1228, 6144, 7372},
     {1228, 6144, 7372},
     1228,
     {2000, 2600},
     0,
     409,
     0,
     0x2E6E7880,
     0x6E7880,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     1,
     819,
     0,
     -81,
     4096,
     2867,
     0,
     20,
     25,
     {1228, 6144, 7372},
     {1228, 6144, 7372},
     1228,
     {2000, 2600},
     0,
     409,
     0,
     0x2E6E7880,
     0x6E7880,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     40,
     0,
     0,
     1,
     819,
     0,
     81,
     4096,
     5734,
     1638,
     15,
     20,
     {2457, 5734, 12288},
     {2457, 5734, 12288},
     0,
     {1000, 3800},
     0,
     614,
     0,
     0x2E46465A,
     0x414156,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     40,
     0,
     0,
     10,
     819,
     0,
     81,
     4096,
     5734,
     1638,
     15,
     20,
     {2457, 5734, 12288},
     {2457, 5734, 12288},
     1228,
     {3500, 4000},
     0,
     614,
     0,
     0x2E46465A,
     0x414156,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     10,
     819,
     0,
     81,
     4096,
     5734,
     1638,
     15,
     20,
     {2457, 5734, 12288},
     {2457, 5734, 12288},
     0,
     {1000, 3800},
     0,
     614,
     0,
     0x2E46465A,
     0x414156,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     41,
     0,
     0,
     1,
     819,
     0,
     3317,
     4096,
     4096,
     409,
     6,
     6,
     {819, 4096, 0},
     {819, 4096, 0},
     3276,
     {1000, 1500},
     0,
     2048,
     0,
     0x2E646464,
     0x646464,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     42,
     0,
     0,
     4,
     409,
     0,
     3317,
     4096,
     4096,
     409,
     6,
     6,
     {819, 4096, 0},
     {819, 4096, 0},
     3276,
     {1000, 1500},
     0,
     2048,
     0,
     0x2E646464,
     0x646464,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     43,
     0,
     0,
     1,
     819,
     0,
     204,
     4096,
     4096,
     409,
     15,
     25,
     {2457, 4096, 8192},
     {2457, 4096, 0},
     3276,
     {1000, 1500},
     0,
     819,
     0,
     0x2E6E8080,
     0x6E8080,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     44,
     0,
     0,
     1,
     819,
     0,
     409,
     4096,
     2252,
     0,
     18,
     22,
     {2048, 4096, 8192},
     {2048, 4096, 0},
     0,
     {1500, 2000},
     0,
     1146,
     0,
     0x2C505050,
     0x3C3C3C,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     45,
     1,
     0,
     4,
     409,
     0,
     40181,
     4096,
     4096,
     0,
     2,
     2,
     {4096, 4096, 4096},
     {4096, 4096, 4096},
     0,
     {700, 700},
     0,
     409,
     0,
     0x2C090C12,
     0x90C12,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     2,
     409,
     0,
     -4505,
     4096,
     4096,
     0,
     2,
     30,
     {4096, 4096, 4096},
     {4096, 4096, 4096},
     0,
     {1000, 1200},
     0,
     0,
     0,
     0x2E3C1E1E,
     0x0,
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     4,
     409,
     0,
     40181,
     4096,
     4096,
     0,
     2,
     2,
     {4096, 4096, 4096},
     {4096, 4096, 4096},
     0,
     {700, 700},
     0,
     409,
     0,
     0x2C090C12,
     0x90C12,
     {0xFF, 0x7F, 0x0, 0x0}},
};
u16 gRandomFractionNext = 0;

// gRandomFractions as a small object (ParticlesEmit, group D79, as gParticleDefs in D53): the
// table's address hoisted out of the particle loop is one la into $s4, as the original's
extern short gRandomFractionsSmall __asm__("gRandomFractions");

static inline int Rand06(void) {
    return (&gRandomFractionsSmall)[(u8)gRandomFractionNext++];
}

static inline void Spread06(Vector3 *v, short k) {
    int x = (Rand06() * k >> 12) - k / 2;
    int y = (Rand06() * k >> 12) - k / 2;
    int z = (Rand06() * k >> 12) - k / 2;

    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// Each difference in a's own variable, set twice (ParticlesEmit's dir, group D57): set once, the
// six loads and three subtractions were births sched1 raised to just above their uses, between the
// stores; set twice they stay above them, all six loads first, as the original
static inline void VecSub06(Vector3 *d, Vector3 *a, Vector3 *b) {
    int x = a->vx;
    int y = a->vy;
    int z = a->vz;
    x -= b->vx;
    y -= b->vy;
    z -= b->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// d = a + b through a sum of its own (ParticlesEmit's speed, group D50: through the inline the
// call builds &q in a0; written in the loop's body, CSE gives it and the second sum's &q one
// pseudo, which loop hoists into a saved register). VecAddTo called as void (ParticlesEmit, group
// D102): its unused result no longer sets $v0, so dt's sign (sra 31), which dies in the call's
// delay slot, can take $v0 as the original's (local alloc stretches a life an insn past its end)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");
static inline void VecAddCopy06(Vector3 *d, Vector3 *a, Vector3 *b) {
    Vector3 q;

    VecAddToV(&q, a, b);
    VecCopy06(d, &q);
}

// VecCopyP06 with the first word read by the caller (ParticlesEmit's position, group D94)
static inline void VecCopyPX06(Vector3 *d, int x, Vector3 *s) {
    d->vx = x;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecCopyP06(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

// The copy's x pinned to $v1 (group D79): free, it took $v0 (local alloc's first pick, ahead of
// y); pinned, y takes $v0, z $a1 and &pos $v1 after x dies, as the original
static inline void VecCopyX06(Vector3 *d, Vector3 *s) {
    register int x asm("$3") = s->vx;

    d->vx = x;
    d->vy = s->vy;
    d->vz = s->vz;
}

// VecMulFix32 as this function's original saw it: returning nothing
// gParticleDefs as a small object (D55's lead, group D53): its address is built with one la
// (lui and addiu into one register) as the original's, where the array's split it in two
extern int gParticleDefsSmall __asm__("gParticleDefs");
void VecMulFix32V(Vector3 *v, int drag) __asm__("VecMulFix32");
/* Particles of a kind along a segment: a step apart, as many a step as
 * the strength gives, spread around it and moving at a velocity. */
void ParticlesEmit(Particles *ps, int kind, Vector3 *to, Vector3 *from, Vector3 *vel,
                   int strength) {
    Vector3 pos, dir, v, o, w, ow;
    // The kind's entry first and step, len and n declared where they are set (group D53): the
    // kind's offset is then a pseudo before theirs, and reload gives it the first spill slot
    // (0x80), then the step, len and n, as the original
    ParticleDef *pd = &((ParticleDef *)&gParticleDefsSmall)[kind];
    u32 t;
    int s;

    VecSub06(&dir, to, from);
    int step = pd->m_step;
    int len = VecLength(&dir);
    if (len) {
        VecNormalize(&dir);
    }
    VecMulFix32V(&dir, step);
    // one more reference for strength (no instruction): above pd in global alloc, $s2
    KEEP_LIVE(strength);
    VecCopyX06(&pos, from);
    {
        // three pseudos set once: sched1 puts each just above its use, below the copy
        int sg = strength >> 31;
        int u = strength ^ sg;

        s = u - sg;
    }
    // the clamp into c (the original's $v1, s in $v0): the copy is the else arm's, which reorg
    // takes into bnez's delay slot; OPAQUE keeps jump.c from setting c = s before the test
    int c;

    if (s >= 0x1000) {
        c = 0x1000;
        OPAQUE(c);
    } else {
        c = s;
    }
    int n = pd->m_rate * c >> 12;
    t = 0;
    do {
        int i;

        for (i = n; i; i--) {
            int dt;
            int k;
            // The slot's address in two steps (groups D81, D102): k * 96 + ps (an int sum, the
            // index first), then the 0x2584 added in place after the second sum, as the original's.
            // p set twice: CSE can't fold the 0x2584 into the stores' offsets, and the sum isn't a
            // birth (a set-once value sched1 sinks to its use), so it stays above the timer's load
            // and k * 96 in $v0 dies before the timer takes $v0
            Particle *p;
            // The second sum's &pos through a pointer set first in the inner loop (group D64): loop
            // hoists it to the inner loop's entry, after its test, and reload spills it there (0x90),
            // as the original; set at the outer loop's top, CSE shared it with the copy's &pos
            Vector3 *pp = &pos;
            ParticleDef *d = &((ParticleDef *)&gParticleDefsSmall)[kind];

            // dt first (its divisor's constant is hoisted before the table's), then k read before
            // the spread (group D102): egcs's anti_dependence lets a field load through a pointer
            // pass a plain global's store, so neither the load nor k * 96 waits for the spread's
            // gRandomFractionNext stores (read after one, true_dependence ties it to it)
            dt = (gTimerFrameMs << 12) / 1000;
            k = ps->m_next;
            Spread06(&o, d->m_spread);
            p = (Particle *)(k * 96 + (int)ps);
            VecAddCopy06(&v, vel, &o);
            VecMulShift(&v, dt * d->m_speed, 24);
            Spread06(&ow, d->m_posSpread);
            {
                Vector3 q;

                VecAddTo(&q, &ow, pp);
                // A workaround (group D94): q.vx and d->m_sprite read before the stores, as the
                // original's loads. p's base is unknown to alias analysis (the sum of the
                // argument and k * 96 has none), so d's load can't pass the store to p->m_def
                int qx = q.vx;
                u16 m02 = d->m_sprite;
                p = (Particle *)((u8 *)p + 0x2584);
                p->m_def = d;
                p->m_sprite = m02;
                VecCopyPX06(&p->m_pos, qx, &q);
                VecCopyP06(&p->m_vel, &v);
                p->m_life = d->m_life[0] + (Rand06() * (d->m_life[1] - d->m_life[0]) >> 12);
                VecCopy06(&w, &q);
            }
            p->m_scale = d->m_scaleMin + (Rand06() * (d->m_scaleMax - d->m_scaleMin) >> 12);
            p->m_colour = d->m_colour;
            p->m_fade = 0x40000 / p->m_life;
            {
                int m = d->m_mid ? d->m_mid : 1;
                // a and b: one ramp each, in $a0 and $a1 as the original (a pinned: free it takes
                // $a1 with b); each difference into the variable, then the subtraction
                register int a asm("$4");
                int b;

                a = d->m_a[1];
                a -= d->m_a[0];
                p->m_a.m_step[0] = a;
                p->m_a.m_shift[0] = 16;
                p->m_a.m_step[0] = (a << 16) / m;
                b = d->m_b[1];
                b -= d->m_b[0];
                p->m_b.m_step[0] = b;
                p->m_b.m_shift[0] = 16;
                p->m_b.m_step[0] = (b << 16) / m;
                // in two statements: in one, fold makes it mid != 0x1000 ? 0x1000 - mid : 0xFFF
                m = d->m_mid != 0x1000 ? d->m_mid : 1;
                m = 0x1000 - m;
                a = d->m_a[2];
                a -= d->m_a[1];
                p->m_a.m_step[1] = a;
                p->m_a.m_shift[1] = 16;
                p->m_a.m_step[1] = (a << 16) / m;
                b = d->m_b[2];
                b -= d->m_b[1];
                p->m_b.m_step[1] = b;
                p->m_b.m_shift[1] = 16;
                p->m_b.m_step[1] = (b << 16) / m;
            }
            if (++k == 100) {
                k = 0;
            }
            ps->m_next = k;
        }
        VecAdd(&pos, &dir);
        t += step;
    } while (t < (u32)len);
}

/* The particles' frame: moved, slowed, aged and faded; the live ones
 * counted. */
void ParticlesStep(Particles *ps) {
    int i = 100;
    Particle *p = ps->m_items;
    int dt = (gTimerFrameMs << 12) / 1000;
    int live = 0;

    do {
        int life = p->m_life;

        if (life) {
            if (dt < life) {
                int x = p->m_pos.vx;
                int y = p->m_pos.vy;
                int z = p->m_pos.vz;
                ParticleDef *d = p->m_def;

                p->m_prev.vx = x;
                p->m_prev.vy = y;
                p->m_prev.vz = z;
                {
                    int g = d->m_gravity * dt;
                    int vx = p->m_vel.vx;
                    int vy = p->m_vel.vy;
                    int vz = p->m_vel.vz;

                    x += vx;
                    y += vy;
                    z += vz;
                    p->m_pos.vx = x;
                    p->m_pos.vy = y;
                    p->m_pos.vz = z;
                    vy -= g >> 12;
                    p->m_vel.vy = vy;
                }
                VecMulFix32(&p->m_vel, d->m_drag);
                live++;
                p->m_alpha = 0x1000 - ((life * p->m_fade) >> 6);
                life -= dt;
            } else {
                life = 0;
            }
            p->m_life = life;
        }
        p++;
    } while (--i);
    ps->m_live = live;
}

/* The old chunk_07 */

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

/* Matched in group D103 after many rounds of register work (groups 1p-1am, D19-D98 in
 * docs/matching/issue-8-langimg-chunk07.md): the pins, do-whiles and reused variables
 * below each give one of the original's registers or orders; each comment names its
 * group. The particles have the original's $fp, cz and n are spilled and len and the OT
 * have $t8/$t9 as there. */

#define GTE_DPCS() __asm__ volatile("nop\n\tnop\n\t.word 0x4A780010")

/* The particles drawn as sprites (POLY_FT4, 9 words), through the camera:
 * the particle's sprite (gVrmTable, by m_sprite), sized by the depth cue
 * (m_scale, IR0 after rtps) and its two ramps, coloured by depth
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
    // Pinned to the original's $v0, with the matrix address below (a workaround, group D98:
    // local alloc tries a range two slots wider first, over which the matrix address still
    // holds $v0, and lens took $a1)
    register CameraLens *lens asm("$2");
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
    if (ps->m_streaks) {
        ParticlesDrawStreaks(ps);
        return;
    }
    // After the if (group D103): i's life one insn shorter (179), so with n's 154 it stays
    // ahead of n in global alloc's order. reorg still moves it into the branch's delay slot.
    i = 100;
    e = ps->m_items;
    cam = gCamera;
    // The matrix address pinned to $v0 as well (group D98; the do { } while (0) group D73
    // had around the rotation is no longer needed)
    {
        register MATRIX *mv asm("$2") = &cam->m_view;

        GTE_SET_ROT_VA(mv);
    }
    lens = cam->m_lens;
    k = lens->m_1C << 16;
    {
        // The Z scale factors in ParticlesDrawStreaks' shape (the `<< 11` first; groups D19 and
        // D81's pins on w and h are no longer needed since group D98)
        int w = lens->m_14;
        int h = w << 11;

        GTE_SET_ZSF(k / ((w << 12) + h), k / (w << 13));
    }
    len = gOtBuffer->m_len;
    cx = cam->m_pos.vx;
    ot = gOt;
    p = (u_long *)gPacketNext;
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    ot -= 50;
    GTE_CTC2(0, 5);
    GTE_CTC2(0, 6);
    GTE_CTC2(0, 7);
    GTE_CTC2(0, 28);
    // After the CTC2s, where the original stores the spilled n's 0. Its life (154 insns with
    // the barrier after the loop) keeps it after i in global alloc's order, so i takes $s3
    // and the sprite's words $s5-$s7 as in the original (groups D70, D98 and D103).
    n = 0;
    spr = (u8 **)gVrmTable;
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
        // A workaround (group D79): the ramps' c pinned to the original's $a3, so d takes
        // the original's $a2. w was pinned too until group D98: free again (it is also the
        // screen position, global), x's sign extension's temporary no longer ties to it
        int w;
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
            // The position's three loads first (group D98): cx's reload then follows them, as
            // the original's
            int ax = e->m_pos.vx;
            int ay = e->m_pos.vy;
            int az = e->m_pos.vz;

            ax -= cx;
            ay -= cy;
            az -= cz;

            ax >>= 5;
            ay >>= 5;
            az >>= 5;

            GTE_MTC2(XY(ax, ay), 0);
            GTE_MTC2(az, 1);
        }
        GTE_CTC2((u16)e->m_scale, 27);
        GTE_RTPS();
        d = e->m_def;
        dbl = d->m_double;
        if (last != e->m_sprite) {
            u8 *s = spr[e->m_sprite];

            do {
                last = e->m_sprite;
            } while (0);
            // m pinned to the original's $v0 (a workaround, group D81: free it takes $a0, last's
            // register, after last's store)
            register int m asm("$2") = d->m_blend << 21;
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
        p[0] = tag;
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
        register int col asm("$3") = d->m_farColour;
        GTE_LWC2(6, 0x34, d);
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
        lim = len - 5;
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
        // ($a3, global: x's temporary then takes $v0), the depth in z ($a2, where the OT's
        // z goes)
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
    // A workaround (group D103): an empty asm, which emits nothing, makes n's life one insn
    // longer (153 to 154), so its global-alloc priority (779) stays below i's (782)
    DELAY_SLOT_BARRIER();
    gPacketNext = (u8 *)p;
    ps->m_drawn = n;
}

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

/* Empty in the shipped game: the level loader (chunk_29) calls it once, after
 * the textures and before the sounds. Between the particles' and the skid
 * marks' functions, it may be either's: what it was for isn't known, so it
 * keeps its placeholder. */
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
    Frustum *r = (Frustum *)&gFrustumSmall; // small: its address one la into $s4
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

/* The old chunk_07b: SkidMarksDrawSeen */

/* (chunk_07's copy) GTE_SET_ROT_VA with each of its ten instructions an asm of its own,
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

/* Compiled, not hand-written (group D22): this draft gives the original's frame, its eleven
 * spill slots in the same places (0 to 0x28: the camera's position, len, the OT, the sprite's
 * three words, the two restart pointers, the z field's pointer) and its first 95 instructions
 * exactly, the $s6 spill register included, once built with split addresses: the original
 * splits gVrmTable[46]'s %hi and %lo into two registers, while SkidMarksCull before it needs
 * chunk_07's unsplit addresses, hence this chunk of its own (group D22b). 190 aligned as D22
 * left it; next read before its test (next's own register, $t2, as the original) 187; a greedy
 * sweep's do { } while (0)s, a split and swaps 110 (they move loop weights, not the original's
 * shape). Group D50: the mark's coordinates shifted in place, the node's address after them,
 * its m_16 read into z1, and pins for the packet ($a2), z1 and the two corners: 62 aligned
 * (tp now in $fp and the z field's pointer spilled, as the original). 281 instructions to 282.
 * Group D53: the packet advanced before the count's test (the original's add is in its delay
 * slot; the test's local then leaves $a3 to the node's pointer, and the packet takes $a2
 * unpinned), n's test in a do { } while (0), the constants in variables (pinned or left without
 * a register, see below) and size and xy0 pinned: 32 aligned, 282 instructions.
 * Group D57: the two constants' sets unraised (OPAQUE), size = 1 before the moves, and the
 * stores' and node sums' order from a search: 24 aligned.
 * Group D62: each arm's stores in the original's order (the gouraud arm's two colours, its two
 * codes, then the tag and the sprite's words; the flat arm's in packet order): 18 aligned.
 * Group D64: the node steps in variables set twice (the loads in the original's order), x's low
 * half and x1 kept live past their ors, and rtpt with one nop before it: 4 aligned.
 * Group D69 (matched): x's low half one global pseudo for both nodes, and dy kept live past its
 * andi (once at the first node, twice in the loop), so dy outranks it in global alloc, takes $v0,
 * and the low half takes $v1, as the original.
 * With the file's -fmove-all-movables: the restart a loop made of a goto, not for (;;) with
 * continue, so loop.c doesn't hoist the restart test's &p->m_marks out of it into a spill slot
 * (the original builds it at the test); n's test then needs no do { } while (0) to take $s0. */
// The skid marks' sprite: uv0 and clut, uv1 and tpage, uv2, uv3
struct SkidSprite {
    u32 m_00;
    u32 m_04;
    u16 m_08;
    u16 m_0A;
};
// The pool and the count of quads SkidMarksDrawSeen leaves after it
struct SkidMarksDrawn {
    SkidMarks m;
    int m_drawn; // 0x12CC
};

/* The marks seen drawn, newest first, each node a quad from the previous
 * node's two ends to its own (a gouraud one fading to black for the last),
 * 200 quads at most. */
// rtpt with one nop before it, as chunk_54's GTE_RTPS_1: the original has a nop between next's
// lh and the rtpt that nothing needs, and maspsx puts none before a .word (D64)
#define GTE_RTPT_1() __asm__ volatile("nop\n\t.word 0x4A280030")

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
    u_long *pk; // $a2, as the original, once advanced before the count's test (D53)
    int n;
    int i;
    SkidSprite *spr;
    // A workaround (D53): the first test's -32000 in a variable that gets no register, so
    // reload loads it into the spill register $s6 at the test, as the original (likely a
    // constant there that loop.c hoisted and global alloc left without a register)
    int none0 = SKID_NONE;

    cx = cam->m_pos.vx;
    cy = cam->m_pos.vy;
    cz = cam->m_pos.vz;
    cx >>= 5;
    cy >>= 5;
    cz >>= 5;
    GTE_SET_ROT_VA_SPLIT(&cam->m_view);
    GTE_SET_TRANS_0_SPLIT();
    do {
        lens = cam->m_lens;
    } while (0);
    k = lens->m_1C << 16;
    {
        int h = lens->m_14 << 11;
        GTE_SET_ZSF(k / ((lens->m_14 << 12) + h), k / (lens->m_14 << 13));
    }
    code = 0x2E202020;
    spr = (SkidSprite *)gVrmTable[46];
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
again:
    for (; i != 0; i--) {
        seen--;
        s--;
        int next;

        if (*(s8 *)seen != 0 && (next = s->m_first) != none0) {
            // pinned (D53): size, the node loop's -32000 and the gouraud quad's colour in the
            // original's $t0, $s5 and $s7 (free, size takes $t5 after next, x, y and z, and
            // the two constants rank below the z field's pointer, which then keeps $s5 where
            // the original's is spilled from $s6)
            register int size asm("$8") = 0;
            register int none asm("$21") = SKID_NONE;
            register u32 gt asm("$23") = 0x3E000000;
            // A workaround (D53): the two codes in variables that get no register, so they
            // are loaded into the spill register $s6 at their stores, as the original
            u32 c0 = 0xC000000;
            u32 c1 = 0x9000000;
            int x = s->m_10.x;
            int y = s->m_10.y;
            int z = s->m_10.z;
            SkidNode *nd;
            register u32 xy0 asm("$15"); // pinned (D53): the original's $t7 (free, $t8)
            u32 xy1;
            // The node's x and y steps, set at the first node and in the loop (D64): set twice,
            // sched1 doesn't raise their loads, so the three loads keep the source's order
            // (m_06, the pinned z1's m_16, m_0E), as the original
            int dx;
            int dy;
            // x's low half, set at the first node and in the loop (D69): one global pseudo, which
            // global alloc puts in $v1 once dy (kept live past it below) has taken $v0
            u32 lo;
            // pinned (D50): the original's $t1 (z1, also the m_16 loads' register), $s3 and
            // $s4 (the corners, ahead of the constants and the z field's pointer for the s
            // registers, so tp takes $fp and the z field's pointer is spilled, as the original)
            register int z1 asm("$9");
            register u32 sx0 asm("$19");
            register u32 sx1 asm("$20");

            // Shifted in place, then the node's address (D50: the original's order)
            x <<= 7;
            x -= cx;
            y <<= 7;
            y -= cy;
            z <<= 7;
            z -= cz;
            nd = &p->m_nodes[next];
            dx = nd->m_06;
            x += dx;
            z1 = nd->m_16; // loaded into z1, as the original's $t1
            dy = nd->m_0E;
            y += dy;
            z += z1;
            {
                // A workaround (D64): x's low half kept live past the or (an empty asm, no
                // code), so it doesn't take the pinned xy0's $t7 (dying in the or that sets
                // it); the same for x1 and its andi. And (D69) dy kept live past the andi, so
                // the two conflict and lo takes $v1 while dy keeps $v0, as the original (its
                // add comes after the andi there); the reads also weigh dy above lo in global
                // alloc (once here, twice in the loop: 4 aligned with one, 12 with none)
                lo = x & 0xFFFF;
                KEEP_LIVE(dy);
                xy0 = lo | (y << 16);
                KEEP_LIVE(lo);
            }
            {
                int x1 = (s8)nd->m_1E;
                x1 += x;
                z1 = (s8)nd->m_1F + z;
                xy1 = (x1 & 0xFFFF) | (y << 16);
                KEEP_LIVE(x1);
            }
            // A workaround (D57): each constant's register set a second time (an empty asm),
            // so sched1 doesn't raise its set (a hard register set once in the function is
            // a birth) to the end of the block; unraised, the two sets go first after size = 0,
            // as the original
            OPAQUE(none);
            OPAQUE(gt);
            do {
                GTE_MTC2(xy0, 0);
                GTE_MTC2(z, 1);
                GTE_MTC2(xy1, 2);
                GTE_MTC2(z1, 3);
                GTE_MTC2(xy1, 4);
                GTE_MTC2(z1, 5);
                next = nd->m_next;
                GTE_RTPT_1();
                nd += next;
                if (next != none) {
                    // The first node's sums again (D64)
                    dx = nd->m_06;
                    x += dx;
                    z1 = nd->m_16;
                    dy = nd->m_0E;
                    y += dy;
                    z += z1;
                    {
                        lo = x & 0xFFFF;
                        KEEP_LIVE(dy);
                        KEEP_LIVE(dy);
                        xy0 = lo | (y << 16);
                        KEEP_LIVE(lo);
                    }
                    {
                        int x1 = (s8)nd->m_1E;
                        x1 += x;
                        z1 = (s8)nd->m_1F + z;
                        xy1 = (x1 & 0xFFFF) | (y << 16);
                        KEEP_LIVE(x1);
                    }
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
                    // Each arm's stores in the original's order (D62; D57's search had found
                    // the node sums' order above): the spill register's reloads follow it
                    if (next == none) {
                        pk[1] = gt;
                        pk[4] = gt;
                        pk[7] = code;
                        pk[10] = code;
                        pk[0] = c0;
                        pk[3] = uv0;
                        pk[6] = tp;
                        pk[9] = uv2;
                        pk[12] = uv3;
                        GTE_SWC2(12, 8, pk);
                        GTE_SWC2(13, 20, pk);
                        size = 0x34;
                        pk[8] = sx0;
                        pk[11] = sx1;
                    } else {
                        pk[0] = c1;
                        pk[1] = code;
                        pk[3] = uv0;
                        pk[5] = tp;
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
                    // Advanced before the test (D53): the original's add is in the test's
                    // delay slot, so gPacketNext is past the last quad
                    pk = (u_long *)((u8 *)pk + size);
                    if (++n > 200) {
                        goto done;
                    }
                }
                // Before the moves (D57): reorg then takes it into the size test's delay slot
                size = 1;
                GTE_MFC2(sx0, 12);
                GTE_MFC2(sx1, 13);
            } while (next != none);
        }
    }
    if (s == p->m_marks && p->m_nextMark != 0) {
        i = 200 - p->m_nextMark;
        s = end;
        seen = seenEnd;
        goto again;
    }
done:
    ((SkidMarksDrawn *)p)->m_drawn = n;
    gPacketNext = (u8 *)pk;
}

/* The old chunk_07c */

extern "C" {
void PosFromVec_07(SVECTOR *out, Vector3 *in); // chunk_07's copy of anim.h's PosFromVec
}

/* particle.h's: the end of the particles' and skid marks' file (from chunk_06's
 * ParticlesReset), which RandomFractionsInit ends, so its uninitialized globals
 * (docs/data_map.md, ".bss"): in .sbss, in this order (gRandomFractions aligned
 * to 8); gParticles, over SBSS_MAX bytes, in .bss. */
int gRandomFractionsRefs;
short gRandomFractions[256];
Particles gParticles;

/* The random table, made by its first user (through the small alias, as ParticlesEmit's
 * Rand06: the loop's table address one la into $s0). */
void RandomFractionsInit(void) {
    u32 i;

    if (++gRandomFractionsRefs == 1) {
        for (i = 0; i < 256; i++) {
            (&gRandomFractionsSmall)[i] = (rand() << 12) / 32767;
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
