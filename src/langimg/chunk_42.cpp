#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/vecmath.h"
#include "langimg/race.h"

void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* The game's code built with GCC 2.91.66: more of a bike's model
 * (docs/matching/issue-43-langimg-chunk42.md). */

extern "C" {
// An entry's bike, as chunk_42 reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX)
#define BIKE42(e) ((Model42 *)(e)->m_bike)
struct Model42;
// A link to another bike (chunk_43's Link43)
struct Link42 {
    RaceEntry *m_00;
};
// A bike's model (chunk_43's Model43)
struct Model42 {
    u8 m_00[0x54];
    RaceEntry *m_54;
    s8 m_58;
    u8 m_59[0xB];
    Vector3 m_64;
    u8 m_70[0x8];
    Vector3 m_78;
    u8 m_84[0x88];
    int m_10C;
    u8 m_110[0x3D];
    s8 m_14D;
    u8 m_14E[0xA];
    s8 m_158;
    u8 m_159[0xB];
    Vector3 m_164;
    int m_170;
    Vector3 m_174;
    int m_180;
    u8 m_184[8];
    int m_18C;
    u8 m_190[8];
    int m_198;
    Vector3 m_19C;
    Vector3 m_1A8;
    Link42 m_1B4;
    u8 m_1B8[0x10];
    int m_1C8;
    u8 m_1CC[4];
    int m_1D0;
    u8 m_1D4[8];
    int m_1DC;
    u8 m_1E0[0x14];
    int m_1F4;
    int m_1F8;
    int m_1FC;
    int m_200;
    u8 m_204[0xC];
    int m_210;
    int m_214;
    u8 m_218[0x1C];
    Vector3 m_234; // the wheels' points
    Vector3 m_240;
    int m_24C; // and their floors' heights
    int m_250;
    u8 m_254[0x18];
    Vector3 m_26C;
    int m_278;
    Vector3 m_27C;
    Vector3 m_288;
    int m_294;
    int m_298;
    int m_29C;
    int m_2A0;
    MATRIX m_2A4;
    u8 m_2C4[0x20];
    Vector3 m_2E4;
    Vector3 m_2F0;
    Vector3 m_2FC;
    int m_308;
    Vector3 m_30C;
    Vector3 m_318;
    u8 m_324[0x4];
    Vector3 m_328; // the floor's normal
    u8 m_334[0x4];
    int m_338;
    int m_33C;
    int m_340;
    int m_344;
    int m_348;
    int m_34C;
    int m_350;
    int m_354;
    int m_358;
    short m_35C;
    short m_35E;
    Vector3 m_360;
    int m_36C;
    int m_370;
    int m_374;
    int m_378;
    int m_37C;
    int m_380;
    u8 m_384[0x4];
    Vector3 m_388[8];
    int m_3E8;
    int m_3EC;
    int m_3F0;
    int m_3F4;
    int m_3F8;
    int m_3FC;
    int m_400;
    Vector3 m_404;
    u8 m_410[0x10];
    int m_420;
    int m_424;
    int m_428;
    u8 m_42C[0x8];
    int m_434;
    u8 m_438[0x8];
    int m_440;
    int m_444;
    int m_448;
    int m_44C;
    u8 m_450[0x4];
    int m_454;
    u8 m_458[0x8];
    int m_460;
    int m_464;
    u8 m_468[0x4];
    int m_46C;
    int m_470;
    u8 m_474[0xC];
    int m_480;
    int m_484;
    u8 m_488[0x8];
    int m_490;
    int m_494;
    struct Model42 *m_498;
};
// The camera (chunk_43's Tab43)
struct Tab42 {
    u8 m_00[0x34];
    int m_34;
    u8 m_38[0x3C];
    RaceEntry *m_74;
    u8 m_78[0x4];
    int m_7C;
};

extern int D_800CB450, D_800CB454, D_800CB474;
int func_80065044(Model42 *o, int i, int j, int k, int s, int max, Tab42 *t);
void func_800650F8(Model42 *o, int *out, Tab42 *t);
void func_80068038(Model42 *m, int len);
// VecDivTo returns its destination, but this file's callers ignore it
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");

extern int D_800CB42C;

void func_800653F4(Model42 *m, int mask, Tab42 *t);
void func_800671EC(Model42 *m);
void func_80067230(Model42 *m, Vector3 *v, int f);
void func_800672F0(Model42 *m);
}

static inline void VecCopyL42(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopy42(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

static inline void VecZero42(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

#define KIND42(w) ((int)((w) << 26) >> 27)

/* Each bike of the run from this one: its target speed from the track's sections (or the
 * leader's), then its speed towards it. */
void func_800653F4(Model42 *m, int mask, Tab42 *t) {
    Vector3 a, c, b;
    int two = 2;
    RaceEntry *own = m->m_54;
    Vector3 *pa = &a, *pc = &c, *pb = &b;

    do {
        if (t->m_34) {
            int s;
            int bit;

            if (m->m_494 & 8) {
                s = 0;
            } else {
                int s1, s2;

                s1 = 0;
                s2 = 0;
                if ((m->m_494 & 0x202) != two) {
                    int v;

                    s1 = func_80065044(m, m->m_1F4, m->m_1F8, m->m_210, m->m_46C, m->m_464, t);
                    v = func_80065044(m, m->m_1FC, m->m_200, m->m_210, m->m_46C, m->m_464, t);
                    s1 += (v - s1) * m->m_1DC >> 12;
                }
                if (m->m_494 & 0x202) {
                    int v;

                    s2 = func_80065044(m, m->m_1F4, m->m_1F8, m->m_210, D_800CB474, D_800CB450, t);
                    v = func_80065044(m, m->m_1FC, m->m_200, m->m_210, D_800CB474, D_800CB450, t);
                    s2 += (v - s2) * m->m_1DC >> 12;
                }
                if (m->m_494 & 0x200) {
                    int l = BIKE42(t->m_74)->m_10C;
                    int k = D_800CB42C >> 2;

                    if (s1 < l) {
                        if (m->m_214 < t->m_7C || t->m_7C == -1) {
                            l += m->m_484;
                        } else {
                            l += m->m_480;
                        }
                        s1 = (l * k + s1 * (0x400 - k)) >> 10;
                    }
                } else if (s1 < s2) {
                    s1 = s2;
                }
                if (m->m_494 & 4) {
                    int l = m->m_498->m_10C;

                    if (l < s1) {
                        s1 = l;
                    }
                }
                if (m->m_494 & 0x20) {
                    int l = m->m_498->m_10C + D_800CB454;

                    if (l < s1) {
                        s1 = l;
                    }
                }
                s = s1;
            }
            m->m_434 = s;
            bit = 1 << m->m_54->m_44;
            if (mask & bit) {
                if (m->m_494 & 0x400) {
                    if (0x19000 < m->m_278) {
                        m->m_278 -= (m->m_278 - 0x19000) >> 2;
                    } else {
                        m->m_278 = 0x19000;
                    }
                    m->m_434 = m->m_278;
                    a = m->m_27C;
                    VecNormalize(pa);
                    VecMulToK(pb, m->m_278, pa);
                    VecDivToV(pc, pb, 0x1000);
                    VecCopyL42(&m->m_27C, &c);
                } else if (!m->m_308) {
                    int k;
                    int d;

                    func_800650F8(m, &k, t);
                    d = s - m->m_278;
                    if (k >= 0) {
                        int c;

                        k = (m->m_340 + k) >> 1;
                        c = m->m_340;
                        if (k < c) {
                            int e = c - k;

                            if (e > 0x7000) {
                                e = 0x7000;
                            }
                            m->m_340 = c - e;
                        } else {
                            int e = k - c;

                            if (e > 0x7000) {
                                e = 0x7000;
                            }
                            m->m_340 = c + e;
                        }
                    } else {
                        m->m_340 = k;
                    }
                    if (m->m_278 < s) {
                        int a;

                        func_80068038(m, m->m_464);
                        a = m->m_460 + m->m_340;
                        m->m_278 += (((m->m_33C - a) * m->m_198 >> 12) + a) * m->m_454 / 4096;
                        if (s < m->m_278) {
                            m->m_278 = s;
                        }
                    } else {
                        int a = m->m_460 + m->m_340;

                        if (-d < 0x400) {
                            a >>= 2;
                        } else if (-d < 0x800) {
                            a >>= 1;
                        }
                        m->m_278 += a * m->m_454 / 4096;
                        if (m->m_278 < 0) {
                            m->m_278 = 0;
                        }
                    }
                }
            } else {
                m->m_278 += -(m->m_454 << 14) / 4096;
                if (m->m_278 < 0x1000) {
                    m->m_278 = 0;
                }
            }
        }
        m = BIKE42(m->m_1B4.m_00);
    } while (KIND42(m->m_54->m_flags) == two && own != m->m_54);
}

extern "C" {
struct Game42 {
    u8 m_00[0x3EC];
    Track *m_3EC;
};

void func_80065954(Model42 *m, Game42 *g);
}

// The point after (*s, *pt) on the track: the section's end goes back to its start, or from a
// side section to where it joins the main one. An inline, not a macro: each step's section
// address is then computed afresh from *s (sll, addu, sll, addu), where a macro's (s << 2) was
// one expression that PRE kept in a register of its own, set to 0 with s. secs[*s] read with no
// pointer to it: the address is then s * 20 + secs, as the original's (&secs[*s] gives secs first)
static inline void Next42(TrackGateList *secs, int *s, int *pt) {
    if (++*pt >= secs[*s].m_count) {
        *pt = 0;
        if (*s) {
            *pt = secs[*s].m_rejoin;
            *s = 0;
        }
    }
}

// Next42 for the stop search: the point stepped from a copy behind OPAQUE, as the original's
// (addu $a0, $s3 in the search's tests' delay slots, then addiu $s3, $a0, 1); without it the
// point is stepped in place
static inline void Next42c(TrackGateList *secs, int *s, int *pt) {
    TrackGateList *e = &secs[*s];
    int q = *pt;

    OPAQUE(q);
    *pt = q + 1;
    if (*pt >= e->m_count) {
        *pt = 0;
        if (*s) {
            *pt = e->m_rejoin;
            *s = 0;
        }
    }
}

// A drift eased back to 0 by d
#define DECAY42(v, d) \
    if ((v) > 0) { \
        if (((v) -= abs(d)) < 0) { \
            (v) = 0; \
        } \
    } else if ((v) < 0) { \
        if (((v) += abs(d)) > 0) { \
            (v) = 0; \
        } \
    }

#ifdef NON_MATCHING
// All its calls in the original's order, 661 of 662 instructions, the original's frame.
// 96 aligned, from 150 (group D41): the steps through the Next42 inline (above); the stop search
// as an if and a do-while (the original tests before the loop and at its bottom; a while was
// entered with a j to its bottom test), the loop reading t->m_lists (the original copies the
// table into $a2 for it, a hoisted load made a copy); r1's and r2's flags read once before mode
// 2's tests; the last step written out on &secs[s] (through Next42 on sn the section's address
// is sn's). Earlier (group D31): the point copied from p2 after mode 2's tests (the original
// keeps p2 in $t1 and copies it to pt's $s3 in both arms' delay slots), and the sections' table
// read after VecLength (the original reloads it there, into $t0, and steps on from s * 20 kept
// from the gate's load). Left: the last step's s << 2 is still shared with sn's (an extra
// addu $a3, $zero, $zero; OPAQUE(sn) after sn = s gives 662 instructions but 104 aligned), the
// original's s * 20 in $s5 and sn * 20 in $s2 (here the other way round), its copy of pt in $a0
// in the search's slots, and t and frac in $s4/$s6 (here $s5/$s7).
// Group D41b (64 aligned): big declared after pf, so its spill slot is 0x84 between pf's and
// pe's (the slots go by pseudo number), which also gives t $s4; the copy of the first gate
// into d written on &d (the original's stores off $sp), which leaves pd fewer uses than frac,
// so frac takes $s6 and pd $s7. Group D41c (45 aligned, 662 built): mode 2's bound in a
// local worked on in place (matches), the search's step from a copy of pt (Next42c), frac
// read before lane. Group D44 (8 aligned, 662 built): the do { } while (0) around b's copy
// dropped (inside a loop, its s * 20 counted twice and beat sn * 20 to $s2); the last step
// through Next42 on (sn, pn); Next42 reading secs[*s] with no pointer (s * 20 + secs, the
// original's operand order); sn's offset read before s's in the lane's height; p174 set after
// the first VecLength; and VecShr in each arm (cross-jumped to one jal, each arm setting
// $a0). Still left: the search's copy of pt (at the loop's bottom in the original, in both
// branches' slots; Next42c's operand order there too), and pa's copy into $t2 for the gates'
// copies (the original's first store at 0x10($sp)).
/* Each AI bike of the run from this one steered along its lane of the track: towards the
 * points ahead, its speed from their records, kept off the track's sides, then moved. */
int VecAddI(Vector3 *v, Vector3 *a) __asm__("VecAdd");
void func_80065954(Model42 *m, Game42 *g) {
    Vector3 a, b, c, d, e, f;
    RaceEntry *own = m->m_54;
    Vector3 *pd = &d;
    Vector3 *pa = &a, *pc = &c, *pb = &b, *pf = &f;
    int big = 0x1388000;
    Vector3 *pe = &e;

    do {
        Track *t = g->m_3EC;

        if (TrackHasGates(t)) {
            VecCopyL42(&m->m_2F0, &m->m_2E4);
            if (m->m_278 > 0) {
                int p2 = m->m_200;
                int frac = m->m_1DC;
                int lane = m->m_210;
                int pt; // copied from p2 after mode 2's tests (see above)
                int s;
                TrackGateList *secs;
                int sn;
                int pn;

                if (m->m_3F0 == 2) {
                    TrackLine *r1 = &t->m_lists[m->m_1F4].m_lines[lane][m->m_1F8];
                    TrackLine *r2 = &t->m_lists[m->m_1FC].m_lines[lane][p2];
                    int f1 = r1->m_0F;
                    int f2 = r2->m_0F;

                    if (m->m_3FC) {
                        if (f2 & 0x80) {
                            m->m_3FC = -2;
                            m->m_358 = 0;
                            m->m_34C = 0;
                            m->m_36C = 1;
                            m->m_374 = m->m_298;
                        } else {
                            m->m_358 = 0;
                            m->m_34C = 0;
                        }
                    } else if (!(f2 & 0x80) && (f1 & 0x80) && m->m_400 != p2 &&
                               !(m->m_494 & 0x80)) {
                        // The bound worked on in place in one local, as the original keeps
                        // it in r2's $a1; the * 3200 written as GCC splits it (* 25, << 7),
                        // so the shift's result lands there too
                        int lim = r2->m_0E;
                        int e1 = r1->m_0E;

                        lim -= e1;
                        lim <<= 11;
                        lim *= frac;
                        lim >>= 12;
                        lim += e1 << 11;
                        lim *= 25;
                        lim <<= 7;
                        lim >>= 12;

                        if (m->m_10C >= lim) {
                            m->m_34C = 1;
                            m->m_3FC = 1;
                            m->m_37C = 1;
                            m->m_380 = 1;
                            m->m_400 = p2;
                            m->m_158 = 0;
                            m->m_35C = 0;
                            m->m_44C = 2;
                        }
                    }
                }
                pt = p2;
                s = m->m_1FC;
                VecCopyL42(&b, &t->m_lists[s].m_gates[pt].m_pos);
                VecCopyL42(pa, &t->m_lists[m->m_1F4].m_gates[m->m_1F8].m_pos);
                VecSubToV(pd, pa, &b);
                VecLength(pd);
                secs = t->m_lists;
                Next42(secs, &s, &pt);
                if (m->m_3F0 == 2) {
                    Next42(secs, &s, &pt);
                    Next42(secs, &s, &pt);
                }
                if (m->m_3FC) {
                    if (!(secs[s].m_lines[lane][pt].m_0F & 0x80)) {
                        do {
                            Next42c(t->m_lists, &s, &pt);
                        } while (!(t->m_lists[s].m_lines[lane][pt].m_0F & 0x80));
                    }
                }
                sn = s;
                pn = pt;
                Next42(secs, &sn, &pn);
                VecCopyL42(&b, &secs[s].m_gates[pt].m_pos);
                VecCopyL42(&c, &t->m_lists[sn].m_gates[pn].m_pos);
                VecSub(pc, pb);
                VecMul(pc, frac);
                VecShr(pc, 12);
                VecAddI(pb, pc);
                if (!m->m_14D) {
                    int dot;
                    int h;
                    int hn;
                    TrackGate *p;
                    int lo;
                    int hi;
                    Vector3 *p164;
                    Vector3 *p174;
                    int l;

                    VecCopyL42(&d, &t->m_lists[m->m_1FC].m_gates[m->m_200].m_pos);
                    VecSub(pd, &a);
                    VecMul(pd, frac);
                    VecShr(pd, 12);
                    VecAddI(pd, &a);
                    e.vx = m->m_1D0;
                    e.vy = 0;
                    e.vz = -m->m_1C8;
                    VecSubToV(pf, &m->m_64, pd);
                    dot = VecDotFix(&e, pf);
                    hn = t->m_lists[sn].m_lines[lane][pn].m_offset;
                    h = t->m_lists[s].m_lines[lane][pt].m_offset;
                    hn <<= 9;
                    h <<= 9;
                    h += (hn - h) * frac >> 12;
                    if (m->m_3F0 == 7) {
                        h = (h + m->m_348 * 7);
                        h >>= 3;
                    } else if (m->m_3F0 == 2) {
                        h = (h + m->m_348 * 3);
                        h >>= 2;
                    } else {
                        h = (h + m->m_348);
                        h >>= 1;
                    }
                    m->m_348 = h;
                    p = &t->m_lists[m->m_1F4].m_gates[m->m_1F8];
                    lo = p->m_12 << 8;
                    hi = -(p->m_13 << 8);
                    if (dot < lo && hi < dot) {
                        int q1 = big / (dot - lo);
                        int q2 = big / (dot - hi);

                        h += q1 + q2;
                        m->m_180 -= q2;
                        m->m_18C -= q1;
                    }
                    if (!m->m_3FC) {
                        m->m_170 = (m->m_170 + h * 3) >> 2;
                    }
                    VecMul(pe, m->m_170);
                    VecShr(pe, 12);
                    VecAddI(&b, pe);
                    p164 = &m->m_164;
                    l = VecLength(p164);
                    p174 = &m->m_174;
                    if (l < VecLength(p174)) {
                        VecAddI(p164, p174);
                        VecShr(p164, 1);
                    } else {
                        VecMul(p164, 7);
                        VecAddI(p164, p174);
                        VecShr(p164, 3);
                    }
                    VecAddI(&b, p164);
                } else {
                    m->m_348 = 0;
                    VecZero42(&m->m_164);
                }
                VecCopyL42(&m->m_404, &b);
            }
            VecMulTo(pb, &m->m_27C, m->m_454);
            VecDivTo(&a, pb, 0x1000);
            VecMulTo(pc, &m->m_19C, m->m_454);
            VecDivTo(pb, pc, 0x1000);
            VecAddI(&a, pb);
            DECAY42(m->m_19C.vx, m->m_1A8.vx);
            DECAY42(m->m_19C.vy, m->m_1A8.vy);
            DECAY42(m->m_19C.vz, m->m_1A8.vz);
            VecCopyL42(&m->m_26C, &m->m_78);
            VecCopyL42(&m->m_78, &m->m_64);
            VecAddI(&m->m_64, &a);
        }
        m = BIKE42(m->m_1B4.m_00);
    } while (KIND42(m->m_54->m_flags) == 2 && own != m->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_42", func_80065954);
#endif

extern "C" {
// A rotation as a quaternion (chunk_67's Quat67)

extern short gAcosTable[];      // angles by cosine
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
extern short D_800BF3A2[][2];
void func_800663AC(Model42 *m, Game42 *g);
}

static inline void VecSet42(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The bike's pitch: the angle of its last move from the vertical
// &d through a pointer: the original keeps it in $s0 for both calls. The index in a local of
// its own: written in the subscript, GCSE's PRE shares the table's %hi with the m_34C block's
// lookups (set before that test); through i, the read builds the table in $t1 after the 0x800
// is added, as the original.
static inline int Pitch42(Model42 *m) {
    Vector3 d, e;
    Vector3 *pd = &d;
    int i;

    VecSubToV(pd, &m->m_64, &m->m_78);
    if (d.vy < 0) {
        d.vy >>= 1;
    }
    VecNormalize(pd);
    VecSet42(&e, 0, 0x1000, 0);
    i = ((d.vx * e.vx + d.vy * e.vy) / 4096 >> 1) + 0x800;
    return gAcosTable[i];
}

// r turned about z by the angle whose sine and cosine are sn and cs (the 0x1000 stored
// through r, as the original)
static inline void RotZ42(MATRIX *r, int sn, int cs) {
    r->m[2][2] = 0x1000;
    r->m[2][0] = 0;
    r->m[0][2] = 0;
    r->m[2][1] = 0;
    r->m[1][2] = 0;
    r->m[1][1] = cs;
    r->m[0][0] = cs;
    r->m[0][1] = -sn;
    r->m[1][0] = sn;
}

// a turned by r into out, the translations carried along
static inline void MulT42(MATRIX *a, MATRIX *r, MATRIX *out) {
    MatMul(a, r, out);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)out->t);
    VecAdd((Vector3 *)out->t, (Vector3 *)a->t);
}

// The destinations used once (pb, pc, pd below) set in pointers before the call ahead of theirs:
// written in the call, loop.c puts the address (a pseudo used once) back into its use and it is
// rebuilt with addiu; with a call between, it is left alone and shares the hoisted register.
/* Each bike of the run from this one: its direction turned towards the track's (its wheels'
 * floor when in the air), its velocity from its speed, and its matrix rebuilt from the direction
 * and its lean. */
void func_800663AC(Model42 *m, Game42 *g) {
    RaceEntry *own = m->m_54;

    do {
        Track *t = g->m_3EC;

        if (TrackHasGates(t)) {
            Vector3 a, b, c;

            a = m->m_404;
            VecSub(&a, &m->m_64);
            VecSetLength(&a, 12);
            if (m->m_35C) {
                // &b's pointer first: its hoisted register is set before &c's, as the original
                Vector3 *pb = &b;

                VecDivToV(&c, &m->m_360, 0x10);
                VecMulTo(pb, &c, m->m_35C);
                VecAdd(&a, pb);
                VecSetLength(&a, 12);
                m->m_35C--;
            }
            if (m->m_278 > 0) {
                if (m->m_158) {
                    Vector3 d;

                    if ((u32)(m->m_3F0 - 1) < 2) {
                        Vector3 u, w, f, s, n, up;

                        VecCopyL42(&u, &m->m_234);
                        u.vy = m->m_24C;
                        VecCopyL42(&w, &m->m_240);
                        w.vy = m->m_250;
                        VecSubToV(&s, &w, &u);
                        VecCopyL42(&f, &s);
                        VecSetLength(&f, 12);
                        VecSet42(&up, 0, 0x1000, 0);
                        VecCrossFix(&s, &f, &up);
                        VecCrossFix(&n, &s, &f);
                        VecCrossFix(&d, &a, &n);
                        VecCrossFix(&a, &n, &d);
                    } else {
                        VecCrossFix(&d, &a, &m->m_328);
                        VecCrossFix(&a, &m->m_328, &d);
                    }
                    VecSetLength(&a, 12);
                    if (m->m_3FC) {
                        b.vx = a.vx;
                        b.vz = a.vz;
                    } else {
                        b.vx = (m->m_2FC.vx * 3 + a.vx) / 4;
                        b.vz = (m->m_2FC.vz * 3 + a.vz) / 4;
                    }
                    if (m->m_35E > 0) {
                        m->m_35E--;
                        b.vy = (m->m_2FC.vy * 7 + a.vy) / 8;
                    } else if (m->m_358) {
                        b.vy = (m->m_2FC.vy + a.vy) / 2;
                    } else {
                        b.vy = (m->m_2FC.vy * 3 + a.vy) / 4;
                    }
                    VecSetLength(&b, 12);
                    if (!(m->m_494 & 0x40)) {
                        VecCopyL42(&m->m_2E4, &b);
                    }
                    VecCopyL42(&m->m_388[m->m_3E8], &m->m_27C);
                    m->m_3E8++;
                    m->m_3EC++;
                    m->m_3E8 %= 8;
                } else {
                    int r;

                    if (m->m_34C) {
                        int an;

                        if (!m->m_3FC) {
                            int n = m->m_3EC;
                            int best = m->m_388[0].vy;
                            int k = 0;
                            int i;

                            if (n > 8) {
                                n = 8;
                            }
                            for (i = 1; i < n; i++) {
                                if (best < m->m_388[i].vy) {
                                    best = m->m_388[i].vy;
                                    k = i;
                                }
                            }
                            VecCopyL42(&m->m_27C, &m->m_388[k]);
                            m->m_27C.vy = m->m_27C.vy * m->m_470 >> 12;
                        }
                        m->m_370 = m->m_27C.vy;
                        if (!m->m_27C.vy) {
                            m->m_370 = 1;
                        }
                        c = m->m_2FC;
                        c.vy = 0;
                        an = VecLength(&c);
                        if (an > 0x1000) {
                            an = 0x1000;
                        }
                        if (an < 0) {
                            an = 0;
                        }
                        an = gAcosTable[(an + 0x1000) >> 1];
                        m->m_374 = -an;
                        if (m->m_2FC.vy < 0) {
                            m->m_374 = an;
                        }
                        m->m_298 = m->m_374;
                        VecCopyL42(&c, &a);
                        c.vy = 0;
                        VecNormalize(&c);
                        an = gAcosTable[(c.vz + 0x1000) >> 1];
                        m->m_378 = an;
                        if (c.vx < 0) {
                            m->m_378 = -an;
                        }
                        func_800671EC(m);
                    }
                    c.vx = m->m_2A4.m[0][0];
                    c.vy = 0;
                    c.vz = m->m_2A4.m[2][0];
                    VecNormalize(&c);
                    r = Pitch42(m) - 0x400;
                    if (m->m_37C) {
                        // stored from v, then copied to r (the original's addu $s0, $v0)
                        int v = (m->m_298 * 3 + r) >> 2;

                        m->m_298 = v;
                        m->m_374 = v;
                        r = v;
                    }
                    if (m->m_380) {
                        int v = (m->m_29C * 7 + m->m_378) / 8;

                        m->m_29C = v;
                        if (v == m->m_378) {
                            m->m_380 = 0;
                        } else {
                            m->m_378 = v;
                        }
                    }
                    {
                        Quaternion q;
                        Vector3 h;

                        QuatFromAxis(&q, &c, (short)r); // the angle as a short (sll, sra)
                        h.vx = gSinCosTable[m->m_378 & 0xFFF][0];
                        h.vy = 0;
                        h.vz = D_800BF3A2[m->m_378 & 0xFFF][0];
                        if (!(m->m_494 & 0x40)) {
                            QuatRotate(&q, &m->m_2E4, &h);
                        }
                    }
                    m->m_298 = r;
                }
                if (m->m_278 > 0x1000) {
                    if (m->m_494 & 0x100) {
                        m->m_2A0 >>= 1;
                        if (m->m_2A0 == -1) {
                            m->m_2A0 = 0;
                        }
                    } else {
                        // the slope read alone and scaled in place (the original's lb and sll
                        // in one register)
                        int v = t->m_lists[m->m_1F4].m_lines[m->m_210][m->m_1F8].m_06;

                        v *= 8;
                        v = (m->m_2A0 * 2 + v) / 3;

                        if (m->m_424) {
                            int s = m->m_424 << 12;
                            int l = s >> 12;

                            if (m->m_3F0 == 2) {
                                l = s >> 13;
                            }
                            // one test, the original's two slts into one register
                            int past = v > 0 ? v < l : l < v;

                            if (past) {
                                v = l;
                            }
                        }
                        m->m_2A0 = v;
                    }
                }
            }
            if (m->m_308) {
                Vector3 d, e, w, f, s, o;
                Vector3 *pe;
                int k;

                b.vx = m->m_2FC.vz;
                b.vy = 0;
                b.vz = -m->m_2FC.vx;
                k = VecDotShift(&b, &m->m_27C, 12);
                VecSetLength(&b, 12);
                VecMulToK(&d, k, &b);
                VecDivToV(&c, &d, 0x1000);
                VecSubToV(&d, &m->m_27C, &c);
                if (m->m_58) {
                    DECAY42(k, 0x5C2);
                } else {
                    DECAY42(k, 0x199);
                }
                // &e in a register set before the call: the original's addiu in its delay slot
                pe = &e;
                VecMulToK(&w, k, &b);
                VecDivToV(pe, &w, 0x1000);
                VecCopyL42(&c, &e);
                if (abs(k) < 0x1000) {
                    m->m_308 = 0;
                }
                VecAddToV(&e, &d, &c);
                m->m_278 = VecLength(&e);
                w = e;
                VecSetLength(&w, 12);
                VecMulToK(&s, 0x20, &w);
                VecAddToV(&f, &s, &m->m_2E4);
                VecSetLength(&f, 12);
                VecMulToK(&o, m->m_278, &f);
                VecDivToV(&s, &o, 0x1000);
                VecCopyL42(&e, &s);
                VecCopyL42(&m->m_27C, &e);
            } else if (m->m_158 && !m->m_358) {
                Vector3 *pb = &b;

                VecMulTo(&c, &m->m_2E4, m->m_278 >> 2);
                VecDivToV(pb, &c, 0x400);
                VecCopyL42(&m->m_27C, &b);
            } else if (m->m_34C) {
                if (!(m->m_494 & 0x40)) {
                    Vector3 d;
                    Vector3 *pc = &c;

                    VecSubToV(&b, &m->m_64, &m->m_78);
                    VecNormalize(&b);
                    VecMulTo(&d, &b, m->m_278 >> 2);
                    VecDivToV(pc, &d, 0x400);
                    VecCopyL42(&m->m_288, &c);
                    m->m_27C.vx = m->m_288.vx;
                    m->m_27C.vz = m->m_288.vz;
                    if (m->m_3F0 == 2) {
                        m->m_288.vy = m->m_288.vy * 3 / 2;
                    }
                    m->m_294 = 0;
                } else {
                    m->m_288.vy = 0;
                }
            } else if (m->m_288.vy) {
                if (m->m_3F0 == 1) {
                    VecShr(&m->m_288, 2);
                    m->m_294 = 0;
                    m->m_27C.vy += m->m_288.vy;
                } else if (m->m_294) {
                    VecShr(&m->m_288, 1);
                    m->m_294 = 0;
                    m->m_27C.vy += m->m_288.vy;
                } else {
                    m->m_294 = 0;
                }
            }
            m->m_27C.vy -= m->m_454 * 0xEB32 / 4096;
            VecCopyL42(&m->m_2FC, &m->m_2E4);
            m->m_2A4.m[0][2] = m->m_2E4.vx;
            m->m_2A4.m[1][2] = m->m_2E4.vy;
            m->m_2A4.m[2][2] = m->m_2E4.vz;
            b.vx = m->m_2E4.vz;
            b.vy = 0;
            b.vz = -m->m_2E4.vx;
            VecNormalize(&b);
            m->m_2A4.m[0][0] = b.vx;
            m->m_2A4.m[1][0] = b.vy;
            m->m_2A4.m[2][0] = b.vz;
            {
                Vector3 d;

                // half the step from m_2E4 to m_2F0 (unused), written out: e's address then
                // shares the hoisted sp + 0x50, and its block ends so r takes its slot
                {
                    Vector3 *pd = &d;
                    Vector3 e;

                    VecAddToV(&e, &m->m_2F0, &m->m_2E4);
                    VecDivToV(pd, &e, 2);
                }
                VecCrossFix(&c, &m->m_2E4, &b);
                VecNormalize(&c);
                m->m_2A4.m[0][1] = c.vx;
                m->m_2A4.m[1][1] = c.vy;
                m->m_2A4.m[2][1] = c.vz;
                {
                    MATRIX r, out;
                    int i;
                    int sn, cs;

                    r.t[2] = 0;
                    r.t[1] = 0;
                    r.t[0] = 0;
                    {
                        int a = -m->m_2A0;

                        if (a > 650) {
                            a = 650;
                        } else if (a < -650) {
                            a = -650;
                        }
                    }
                    i = (-m->m_2A0 * 3 / 4) & 0xFFF;
                    cs = D_800BF3A2[i][0];
                    sn = gSinCosTable[i][0];
                    RotZ42(&r, sn, cs);
                    MulT42(&m->m_2A4, &r, &out);
                    m->m_2A4 = out;
                }
            }
        }
        m = BIKE42(m->m_1B4.m_00);
    } while (KIND42(m->m_54->m_flags) == 2 && own != m->m_54);
}

void func_800671EC(Model42 *m) {
    int i;

    m->m_3E8 = 0;
    m->m_3EC = 0;
    for (i = 0; i < 8; i++) {
        m->m_388[i].vx = 0;
        m->m_388[i].vy = 0;
        m->m_388[i].vz = 0;
    }
}

void func_80067230(Model42 *m, Vector3 *v, int f) {
    Vector3 b, a;

    VecCopyL42(&m->m_27C, v);
    VecMulTo(&a, &m->m_27C, m->m_454);
    VecDivTo(&b, &a, 0x1000);
    VecAddToV(&a, &m->m_78, &b);
    VecCopy42(&m->m_64, &a);
    m->m_308 = 1;
    if (f) {
        m->m_54->m_187 = -3;
    } else {
        m->m_35E = 25;
    }
}

/* The model's motion state reset. The two identical branches around the store of 25 (the
 * permuter's) are merged by cross-jumping, but end the scheduler's block there: without them GCC
 * sets 25 and -1 in $v1 before the stores through 0x318's address (19 off). 0x164's address is
 * taken right after the -1, as the original's. */
void func_800672F0(Model42 *m) {
    Vector3 *v;

    m->m_440 = 0x1000;
    m->m_44C = 0;
    m->m_444 = 0;
    m->m_448 = 0;
    m->m_278 = 0;
    VecZero42(&m->m_27C);
    VecZero42(&m->m_30C);
    VecZero42(&m->m_318);
    if (m) {
        m->m_35E = 25;
    } else {
        m->m_35E = 25;
    }
    m->m_400 = -1;
    v = &m->m_164;
    m->m_338 = 0;
    m->m_344 = 0;
    m->m_348 = 0;
    m->m_354 = 0;
    m->m_350 = 0;
    m->m_34C = 0;
    m->m_358 = 0;
    m->m_35C = 0;
    m->m_294 = 0;
    m->m_288.vy = 0;
    m->m_370 = 0;
    m->m_3F4 = 0;
    m->m_3F8 = 0;
    m->m_3FC = 0;
    m->m_340 = 0;
    m->m_33C = 0;
    m->m_374 = 0;
    m->m_420 = 0;
    m->m_424 = 0;
    m->m_428 = 0;
    m->m_36C = 0;
    m->m_37C = 0;
    m->m_380 = 0;
    D_800CB42C = 0;
    m->m_434 = 0;
    m->m_490 = 0;
    VecZero42(v);
    m->m_170 = 0;
    m->m_494 = 0;
}
