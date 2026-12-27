#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/race.h"

/* The game's code built with GCC 2.91.66: a bike's model and its motion
 * (docs/matching/issue-44-langimg-chunk43.md). */

extern "C" {
// An entry's bike and its drawn model's parts, as chunk_43 reads them (race.h's RaceEntry holds
// the bike as its base, RaceEntryX, and the parts as a void *)
#define BIKE43(e) ((Model43 *)(e)->m_bike)
#define PARTS43(e) ((Parts43 *)(e)->m_anim.m_chans)
struct Model43;
struct Parts43;
struct St43;
struct VEnt43;
struct Hold43 {
    u8 m_00[0x52C];
    int m_52C;
};
struct Slot43 {
    u8 m_00[4];
    s8 m_04;
};
// A wheel's state on the floor: its cell, the one before, its point
struct St43 {
    Slot43 *m_00;
    Slot43 *m_04;
    Vector3 m_08;
};
// A vtable's entry
struct VEnt43 {
    short m_00; // this's offset
    short m_02;
    void *m_04;
};
// The parts of a bike's drawn model: their angles and offsets
struct Parts43 {
    u8 m_00[0xA94];
    SVECTOR m_A94;
    u8 m_A9C[0x8C];
    Vector3 m_B28;
    u8 m_B34[0x60];
    SVECTOR m_B94;
    u8 m_B9C[0x78];
    SVECTOR m_C14;
};
// A bike's model (chunk_35's Body35)
// The block at a model's 0x1B4 as func_80067650 copies it: words, two
// vectors among them
struct Ctr43 {
    int m_00[5];
    Vector3 m_14;
    int m_20[3];
    Vector3 m_2C;
    int m_38[13];
};
struct Model43 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x18];
    struct VEnt43 *m_50; // the vtable
    RaceEntry *m_54;
    u8 m_58[0xC];
    Vector3 m_64;
    SVECTOR m_70;
    u8 m_78[0x5C];
    int m_D4;
    u8 m_D8[0x10];
    int m_E8;
    u8 m_EC[4];
    short m_F0, m_F2;
    int m_F4;
    int m_F8;
    u8 m_FC[0xC];
    int m_108;
    int m_10C;
    int m_110;
    u8 m_114[4];
    int m_118; // the top speed
    Vector3 m_11C;
    u8 m_128[0x21];
    s8 m_149;
    s8 m_14A;
    u8 m_14B;
    s8 m_14C;
    s8 m_14D;
    u8 m_14E[0xA];
    s8 m_158;
    u8 m_159[0x43];
    int m_19C;
    int m_1A0;
    int m_1A4;
    u8 m_1A8[0xC];
    RacePos m_1B4; // its place on the track
    struct St43 *m_220;
    u8 m_224[0x8];
    struct St43 *m_22C;
    struct St43 *m_230;
    Vector3 m_234; // the wheels' points
    Vector3 m_240;
    int m_24C; // and their floors' heights
    int m_250;
    u8 m_254[0x24];
    int m_278;     // its speed
    Vector3 m_27C; // its velocity
    Vector3 m_288;
    int m_294;
    int m_298;
    int m_29C;
    int m_2A0;
    MATRIX m_2A4;
    MATRIX m_2C4;
    Vector3 m_2E4; // its direction
    u8 m_2F0[0x1C];
    Vector3 m_30C;
    Vector3 m_318;
    int m_324;     // the floor's height
    Vector3 m_328; // and its normal
    u8 m_334[0x8];
    int m_33C;
    u8 m_340[0xC];
    int m_34C;
    u8 m_350[0x8];
    int m_358;
    short m_35C;
    u8 m_35E[0x2];
    Vector3 m_360;
    int m_36C;
    u8 m_370[0x14];
    int m_384;
    u8 m_388[0x68];
    int m_3F0;
    int m_3F4;
    int m_3F8;
    int m_3FC;
    u8 m_400[0x10];
    int m_410;
    u8 m_414[0xC];
    int m_420;
    int m_424;
    u8 m_428[0x4];
    u32 m_42C;
    int m_430;
    u8 m_434[4];
    int m_438;
    int m_43C;
    int m_440;
    int m_444;
    int m_448;
    int m_44C;
    u8 m_450[0x4];
    int m_454;
    int m_458;
    int m_45C;
    u8 m_460[0x8];
    int m_468;
    int m_46C;
    u8 m_470[0x4];
    int m_474;
    u8 m_478[0x10];
    int m_488;
    int m_48C;
    int m_490;
    int m_494;
    struct Model43 *m_498;
};

extern int D_800CB448;
extern int gGameCheats;
void func_800643E4(Model43 *m);
void CobjetSetRotationXYZ(Model43 *m, SVECTOR *r, Vector3 *v);
void func_80063848(Model43 *d, Model43 *s);
void func_80064608(Model43 *m, int a);
void func_80067650(Model43 *d, Model43 *s, int a);
void func_800630D8(Model43 *m);

void func_80067230(Model43 *m, Vector3 *v, int a);

extern int D_800CB434, D_800CB43C;
extern int D_800CB42C, D_800CB430, D_800CB438, D_800CB440, D_800CB444, D_800CB458, D_800CB45C,
    D_800CB460;
void func_800681A4(Model43 *m, RaceEntry *b, void *o, Hold43 *h, Track *c);
int abs(int x);
void func_80068900(Model43 *m, Track *c);

void func_800673CC(Model43 *m);
void func_8006741C(Model43 *m, Vector3 n);
void func_800673DC(Model43 *m);
void func_80068038(Model43 *m, int len);
void func_800678C8(Model43 *m, Track *c);
int func_800692A8(Model43 *m, Track *t);
}

static inline void VecCopyL43(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void ZeroVec43(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void VecCopy43(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

void func_800673CC(Model43 *m) {
    m->m_54->m_188 = 1;
}

void func_800673DC(Model43 *m) {
    m->m_E8 = 0;
    func_800643E4(m);
    m->m_F0 = 0;
    m->m_F2 = 0;
    m->m_110 = 0;
    m->m_F4 = 0;
    func_800630D8(m);
}

void func_8006741C(Model43 *m, Vector3 n) {
    Vector3 h, d, r, t, u;
    int c, e, l;

    VecSetLength(&n, 12);
    h = m->m_27C;
    d = m->m_27C;
    VecSetLength(&d, 12);
    c = VecDotShift(&d, &n, 12);
    e = VecDotShift(&h, &n, 12);
    if (c < -4075) {
        Vector3 *pu = &u;
        Vector3 *pt = &t;

        VecNegTo(pu, &h);
        VecDivTo(pt, pu, 3);
    } else if (e > 0) {
        VecCopyL43(&r, &h);
        goto add;
    } else {
        VecCopyL43(&r, &n);
        VecMulFix(&r, e);
        VecSubTo(&t, &h, &r);
    }
    VecCopyL43(&r, &t);
add:
    t = n;
    VecAdd(&r, &t);
    l = VecLength(&r);
    if (m->m_118 < l) {
        l = m->m_118;
        VecSetLength(&r, 12);
        VecCopyL43(&r, VecMulFix(&r, l));
    }
    m->m_278 = l;
    VecCopy43(&m->m_27C, &r);
    m->m_F0 = 300;
    VecCopyL43(&m->m_2E4, &m->m_27C);
    VecSetLength(&m->m_2E4, 12);
    m->m_F2 = 0;
    func_80067230(m, &m->m_27C, 0);
}

// A matrix copied three words, two, then three at a time, each word its own
// variable (one reused for two words gets other registers)
static inline void MatCopy43(MATRIX *d, MATRIX *s) {
    int *q = (int *)s;
    int *p = (int *)d;
    int x0 = q[0];
    int x1 = q[1];
    int x2 = q[2];
    int x3, x4, x5, x6, x7;

    p[0] = x0;
    p[1] = x1;
    p[2] = x2;
    x3 = q[3];
    x4 = q[4];
    p[3] = x3;
    p[4] = x4;
    x5 = q[5];
    x6 = q[6];
    x7 = q[7];
    p[5] = x5;
    p[6] = x6;
    p[7] = x7;
}

void func_80067650(Model43 *d, Model43 *s, int a) {
    Ctr43 *cs = (Ctr43 *)&s->m_1B4;
    Ctr43 *cd = (Ctr43 *)&d->m_1B4;
    int v;

    VecCopyL43(&d->m_64, &s->m_64);
    d->m_70 = s->m_70;
    cd->m_00[0] = cs->m_00[0];
    cd->m_00[1] = cs->m_00[1];
    cd->m_00[2] = cs->m_00[2];
    cd->m_00[3] = cs->m_00[3];
    cd->m_00[4] = cs->m_00[4];
    VecCopyL43(&cd->m_14, &cs->m_14);
    cd->m_20[0] = cs->m_20[0];
    cd->m_20[1] = cs->m_20[1];
    cd->m_20[2] = cs->m_20[2];
    VecCopyL43(&cd->m_2C, &cs->m_2C);
    cd->m_38[0] = cs->m_38[0];
    cd->m_38[1] = cs->m_38[1];
    cd->m_38[2] = cs->m_38[2];
    cd->m_38[3] = cs->m_38[3];
    cd->m_38[4] = cs->m_38[4];
    cd->m_38[5] = cs->m_38[5];
    cd->m_38[6] = cs->m_38[6];
    cd->m_38[7] = cs->m_38[7];
    cd->m_38[8] = cs->m_38[8];
    cd->m_38[9] = cs->m_38[9];
    cd->m_38[10] = cs->m_38[10];
    cd->m_38[11] = cs->m_38[11];
    cd->m_38[12] = cs->m_38[12];
    CobjetSetRotationXYZ(d, &d->m_70, &d->m_64);
    func_80063848(d, s);
    func_80064608(d, a);
    func_800643E4(d);
    MatCopy43(d->m_34, &d->m_2A4);
    v = s->m_10C;
    d->m_110 = d->m_10C = d->m_278 = v;
    VecCopyL43(&d->m_27C, &s->m_11C);
    VecCopyL43(&d->m_288, &d->m_27C);
    ZeroVec43(&d->m_30C);
    ZeroVec43(&d->m_318);
}

#define KIND43(w) ((int)((w) << 26) >> 27)

extern "C" {
extern int D_800CB44C;
extern short gAcosTable[];      // angles by cosine
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void func_800631A4(Model43 *m);
void func_80063250(Model43 *m);
void func_80063398(Model43 *m);
}

// r turned about y (the 0x1000 stored through r)
static inline void RotY43(MATRIX *r, int l) {
    int c = gSinCosTable[l & 0xFFF][1];
    int s = gSinCosTable[l & 0xFFF][0];

    r->t[2] = 0;
    r->t[1] = 0;
    r->t[0] = 0;
    r->m[1][1] = 0x1000;
    r->m[1][0] = 0;
    r->m[0][1] = 0;
    r->m[2][1] = 0;
    r->m[1][2] = 0;
    r->m[0][2] = s;
    r->m[2][2] = c;
    r->m[0][0] = c;
    r->m[2][0] = -s;
}

static inline void MulT43(MATRIX *r, MATRIX *a, MATRIX *out) {
    MatMul(r, a, out);
    VecRotateGte((Vector3 *)&a->t, (Vector3 *)&out->t);
    VecAdd((Vector3 *)&out->t, (Vector3 *)&r->t);
}

static inline void TCopy43(MATRIX *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->t[0] = x;
    d->t[1] = y;
    d->t[2] = z;
}

static inline void SetV43(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// in turned by m into out, plus m's translation: through the inline the stack addresses are
// built before the input's stores (the arguments first), as the original
static inline void Xf43(MATRIX *m, Vector3 *in, Vector3 *out) {
    VecRotate(m, in, out);
    VecAdd(out, (Vector3 *)m->t);
}

/* Each bike of the run from this one: its lean from its turn, its drawn matrix and position, its
 * parts' angles, and whether it's slower than its section allows. */
void func_800678C8(Model43 *m, Track *c) {
    RaceEntry *own = m->m_54;

    do {
        if (m->m_158) {
            int a = m->m_2A0;
            int v;

            if (a <= 0x80) {
                if (a < -0x80) {
                    v = -1;
                } else {
                    v = 0;
                }
            } else {
                v = 1;
            }
            m->m_14C = v;
        } else {
            m->m_14C = 0;
        }
        if (D_800CB44C) {
            Vector3 t;
            int a, d;

            m->m_34 = &m->m_2C4;
            t.vx = m->m_19C + m->m_27C.vx;
            t.vy = 0;
            t.vz = m->m_1A4 + m->m_27C.vz;
            VecNormalize(&t);
            a = gAcosTable[(t.vz + 0x1000) >> 1];
            if (t.vx < 0) {
                a = -a;
            }
            d = a - m->m_29C;
            m->m_29C = a;
            if (!m->m_14D) {
                int l = m->m_424;
                int k = 0;

                if (!(m->m_494 & 0x100)) {
                    if (d < -0x18) {
                        k = -0x2AA;
                    } else if (d > 0x18) {
                        k = 0x2AA;
                    }
                    l = (l * 7 + k) / 8;
                } else {
                    l = (l << 10) >> 12;
                }
                if (m->m_3F0 != 2 && l) {
                    MATRIX r, out;

                    RotY43(&r, l);
                    MulT43(&r, &m->m_2A4, &out);
                    m->m_2C4 = out;
                } else {
                    m->m_2C4 = m->m_2A4;
                }
                m->m_424 = l;
                if (m->m_494 & 0x100) {
                    m->m_F8 = 0;
                } else {
                    m->m_F8 = l;
                }
                goto done;
            }
        }
        *m->m_34 = m->m_2A4;
    done:
        func_800631A4(m);
        VecCopyL43(&m->m_11C, &m->m_27C);
        {
            int v = m->m_278;

            m->m_108 = 1;
            m->m_10C = v;
            m->m_110 = v;
        }
        func_80063250(m);
        func_80063398(m);
        m->m_70.vx = -m->m_2E4.vy >> 2;
        m->m_70.vy = m->m_29C;
        m->m_70.vz = m->m_2A0;
        if (m->m_158) {
            m->m_64.vy = m->m_324;
        }
        {
            Vector3 p = m->m_64;

            if (!m->m_14D) {
                p.vy -= m->m_420;
            }
            TCopy43(m->m_34, &p);
            if (m->m_35C) {
                MATRIX r = m->m_2A4;
                Vector3 q = p;
                Vector3 o, s;

                r.t[2] = 0;
                r.t[1] = 0;
                r.t[0] = 0;
                // Workaround: the original's dead `slti $v0, $v0, 0x9` after the subu is a test
                // whose two arms jump2 cross-jumped; the same multiply in both arms gives it.
                {
                    int n = m->m_35C;
                    int d = 8 - n;

                    if (n < 9) {
                        d *= 50;
                    } else {
                        d *= 50;
                    }
                    SetV43(&s, 0, d, 0);
                }
                Xf43(&r, &s, &o);
                VecAdd(&q, &o);
                TCopy43(m->m_34, &q);
            }
            {
                SVECTOR a;

                a.vx = (m->m_D4 << 12) / 0x6488;
                a.vy = 0;
                a.vz = 0;
                PARTS43(m->m_54)->m_C14 = a;
            }
            {
                SVECTOR a;

                a.vx = (m->m_D4 << 12) / 0x6488;
                a.vy = 0;
                a.vz = 0;
                PARTS43(m->m_54)->m_B94 = a;
            }
            {
                Vector3 a;

                SetV43(&a, 0, 0, m->m_3F4);
                VecCopyL43(&PARTS43(m->m_54)->m_B28, &a);
            }
            {
                SVECTOR a;
                int x = m->m_3F8;

                a.vx = x;
                a.vy = 0;
                a.vz = 0;
                do {
                    PARTS43(m->m_54)->m_A94 = a;
                } while (0);
            }
        }
        m->m_14A = 0;
        {
            // m_468 is copied into b before the first test (then its load and m_46C's come first,
            // as the original's), and r0 holds it and then the first speed. A workaround: each
            // row's element addressed as bytes, row + (pt << 5), which gives the original's addu
            // operand order (row first) and the registers after it.
            int k;
            int r0, b, v, v2;

            r0 = m->m_468;
            k = m->m_46C;
            v = ((u8 *)c->m_lists[m->m_1B4.m_sec1].m_lines[m->m_1B4.m_lane] +
                 (m->m_1B4.m_pt1 << 5))[0xE]
                << 11;
            b = r0;
            if (b < v) {
                v = (k * ((v - b) >> 2) >> 10) + b;
            }
            // A workaround: $a0 clobbered while v is live, so global alloc doesn't give v the
            // $a0 of the row's byte it is shifted from (the original's v is in $v1).
            CLOBBER_REG("$4");
            r0 = v;
            if (m->m_3F0 == 7) {
                r0 <<= 1;
            }
            {
                v2 = ((u8 *)c->m_lists[m->m_1B4.m_sec2].m_lines[m->m_1B4.m_lane] +
                      (m->m_1B4.m_pt2 << 5))[0xE]
                     << 11;
                if (b < v2) {
                    v2 = (k * ((v2 - b) >> 2) >> 10) + b;
                }
                if (m->m_3F0 == 7) {
                    v2 <<= 1;
                }
                if (v2 < r0 && m->m_278 >= r0 - 0x14000) {
                    m->m_14A = 1;
                }
            }
        }
        m->m_149 = m->m_14A == 0;
        m = (Model43 *)m->m_1B4.m_next->m_bike;
    } while (KIND43(m->m_54->m_flags) == 2 && own != m->m_54);
}

void func_80068038(Model43 *m, int len) {
    int top;

    if (m->m_384) {
        int d = m->m_1B4.m_dist - m->m_1B4.m_lastDist;

        if (d >= 0 && d < m->m_48C) {
            m->m_490 = 6;
        } else {
            m->m_384 = 0;
        }
    }
    if (m->m_490 == 6) {
        top = m->m_488;
    } else if (m->m_494 & 0x202) {
        top = D_800CB448;
    } else {
        top = m->m_45C;
    }
    if (len / 2 > m->m_278) {
        int a = top * 4 / 3;

        m->m_33C = (-(a << 12) / len * m->m_278 >> 12) + a;
    } else {
        m->m_33C = ((-(top * 2) / 3 << 12) / len * m->m_278 >> 12) + top;
    }
    if (gGameCheats & 1) {
        m->m_33C /= 3;
    }
}

void func_800681A4(Model43 *m, RaceEntry *b, void *o, Hold43 *h, Track *c) {
    RaceEntry *own = m->m_54;
    Model43 *lead = ((Model43 *)c->m_74->m_bike);

    do {
        if (m->m_1B4.m_place != -1) {
            if (c->m_88) {
                m->m_490 = 4;
                m->m_498 = 0;
            } else if (m->m_490 == 6) {
                int d = m->m_1B4.m_dist - m->m_1B4.m_lastDist;

                if (d < 0) {
                    d += c->m_lapLength;
                }
                if (d >= m->m_48C) {
                    m->m_490 = 0;
                }
            } else {
                RaceEntry *nb = m->m_1B4.m_next;

                if (m->m_490 == 3) {
                    if (TrackGap(c, &m->m_1B4, &m->m_498->m_1B4) < 0) {
                        m->m_490 = 0;
                        m->m_498 = 0;
                    } else if (!func_800692A8(m, c)) {
                        m->m_490 = 5;
                    }
                } else if (KIND43(nb->m_flags) == 2 &&
                           (m->m_3F0 == 3 || m->m_3F0 == 7 || m->m_3F0 == 8)) {
                    Model43 *n = (Model43 *)nb->m_bike;

                    if (n->m_474 < m->m_474) {
                        int d = TrackGap(c, &m->m_1B4, &n->m_1B4);

                        if (d < D_800CB460 && d > 0) {
                            m->m_490 = 5;
                            m->m_498 = n;
                        }
                    }
                }
                if (m->m_490 == 5 && func_800692A8(m, c) &&
                    TrackGap(c, &m->m_1B4, &m->m_498->m_1B4) < D_800CB460) {
                    m->m_490 = 3;
                }
                if (m->m_490 != 3 && m->m_490 != 6 && m->m_490 != 5 && m->m_490 != 8) {
                    m->m_490 = 0;
                    m->m_498 = 0;
                    if (m->m_1B4.m_place < c->m_playerPlace || c->m_playerPlace == -1) {
                        if ((c->m_78 + 1 == m->m_474 || (c->m_78 == 0 && m->m_474 == 0)) &&
                            m->m_1B4.m_groupRank == c->m_groupSize[m->m_474] - 1 &&
                            D_800CB458 <
                                TrackGap(c, &lead->m_1B4, &c->m_groups[m->m_474][0]->m_pos)) {
                            if (m->m_438 > 0) {
                                m->m_490 = 1;
                                m->m_498 = lead;
                                m->m_438 -= gTimerFrameMs;
                            }
                        }
                    } else if (m->m_1B4.m_place == c->m_playerPlace + 1) {
                        m->m_490 = 2;
                        m->m_498 = lead;
                    }
                }
                if (m->m_490 == 0 && m->m_1B4.m_groupRank + 1 < c->m_groupSize[m->m_474]) {
                    m->m_490 = 2;
                    m->m_498 =
                        BIKE43(((Model43 *)c->m_groups[m->m_474][m->m_1B4.m_groupRank + 1])->m_54);
                }
                {
                    int k = c->m_80;

                    if (k == m->m_474) {
                        int i = m->m_1B4.m_groupRank;
                        int j = i + 1;

                        if (i == 0 && j < c->m_groupSize[k]) {
                            m->m_490 = 5;
                            m->m_498 = BIKE43(((Model43 *)c->m_groups[k][j])->m_54);
                        }
                    }
                }
            }
        }
        m->m_494 = 0;
        switch (m->m_490) {
        case 8:
            m->m_490 = 0;
            m->m_494 |= 8;
            break;
        case 6:
            m->m_494 |= 0x40;
            break;
        case 7:
            m->m_494 |= 0x200;
            break;
        case 4:
            m->m_494 |= 2;
            break;
        case 1:
            m->m_494 |= 1;
            break;
        case 2: {
            int d = TrackGap(c, &m->m_1B4, &m->m_498->m_1B4);

            if (D_800CB438 < d) {
                m->m_494 |= 2;
            } else if (KIND43(m->m_498->m_54->m_flags) == 1) {
                m->m_494 = 2;
            } else if (D_800CB430 < d) {
                m->m_494 |= 4;
            } else {
                m->m_494 |= 1;
            }
            break;
        }
        case 5: {
            int d = TrackGap(c, &m->m_1B4, &m->m_498->m_1B4);

            if (d <= D_800CB460) {
                if (D_800CB45C < d) {
                    m->m_494 |= 0x14;
                } else {
                    m->m_494 |= 0x18;
                }
                break;
            }
        }
        case 3:
            m->m_494 |= 0x12;
            break;
        }
        D_800CB42C = 0;
        m->m_430 = 0;
        if (c->m_playerPlace != -1) {
            int k = m->m_1B4.m_place - c->m_playerPlace;

            if (m->m_1B4.m_place < c->m_playerPlace) {
                k = c->m_playerPlace - m->m_1B4.m_place;
            }
            if (k == 1) {
                int d = TrackGap(c, &lead->m_1B4, &m->m_1B4);

                if (D_800CB440 < d && d < D_800CB444 && m->m_43C > 0) {
                    int lim;

                    m->m_43C -= gTimerFrameMs;
                    if (d > 0) {
                        lim = D_800CB444;
                    } else {
                        lim = D_800CB440;
                    }
                    m->m_430 = (lim - d) / (lim >> 12);
                }
                if (m->m_430 > D_800CB42C) {
                    D_800CB42C = m->m_430;
                }
            }
        }
        if (D_800CB42C) {
            m->m_490 = 7;
            m->m_498 = lead;
            m->m_494 |= 0x200;
        }
        m->m_42C = 0;
        if (m->m_220->m_00) {
            m->m_42C = m->m_220->m_00->m_04;
        }
        if (h->m_52C == 3) {
            u32 k = m->m_42C;

            if (k && k != 4 && k != 6 && k != 7) {
                m->m_494 |= 0x401;
            }
        } else if (h->m_52C == 1) {
            u32 k = m->m_42C;

            if (k && k != 6 && k != 7) {
                m->m_494 |= 1;
            }
        } else if (h->m_52C == 2) {
            u32 k = m->m_42C;

            if (k >= 2 && k != 6 && k != 7 && k != 4) {
                m->m_494 |= 1;
            } else if (k == 4) {
                m->m_494 |= 0x180;
            }
        }
        m = (Model43 *)m->m_1B4.m_next->m_bike;
    } while (KIND43(m->m_54->m_flags) == 2 && own != m->m_54);
}

// The first test inverted (its done = 1 placed last, as the original's), done = 1 before k = 0
// (not cross-jumped with it), the bit tests as == 0 (not xori; bit 0 tested as the while's entry,
// not in the if), and own on the left of the loop's test.
void func_80068900(Model43 *m, Track *c) {
    RaceEntry *own = m->m_54;

    do {
        int d;

        d = m->m_410 = TrackGap(c, &m->m_1B4, &((Model43 *)c->m_74->m_bike)->m_1B4);
        m->m_14D = (D_800CB43C < d) | (d < D_800CB434);
        m->m_454 = (gTimerFrameMs << 12) / 1000;
        m->m_458 = gTimerFrameMs;
        if (!m->m_14D) {
            int k = m->m_1B4.m_lane;
            Model43 *n = (Model43 *)m->m_1B4.m_next->m_bike;
            int done = 0;

            if ((u32)(m->m_3F0 - 1) >= 2) {
                if (m->m_490 == 2 || m->m_490 == 5) {
                    if (m->m_498 == n) {
                        k = n->m_1B4.m_lane;
                        done = 1;
                    }
                } else if ((u32)m->m_490 < 2) {
                    TrackLine **rows = c->m_lists[m->m_1B4.m_sec1].m_lines;

                    if (abs((rows[k][m->m_1B4.m_pt1].m_offset - rows[0][m->m_1B4.m_pt1].m_offset)
                            << 9) < 0x1000) {
                        done = 1;
                        k = 0;
                    }
                }
            } else {
                done = 1;
            }
            if (!done) {
                int j = n->m_1B4.m_lane;
                // Workarounds for the next model's mask: the row's index pinned to $v1, and the
                // lane kept live past its scaling, so local alloc doesn't tie the two (the
                // original's lane in $a2, the table and the scaled lane in $a0).
                register int p asm("$3") = n->m_1B4.m_pt1;
                int bits = c->m_lists[n->m_1B4.m_sec1].m_lines[j][p].m_0F;
                KEEP_LIVE(j);
                bits &= 0x3F;

                if (((bits >> k) & 1) == 0 && bits) {
                    k = 0;
                    while (((bits >> k) & 1) == 0) {
                        k++;
                    }
                }
            }
        }
        m = (Model43 *)m->m_1B4.m_next->m_bike;
    } while ((int)(m->m_54->m_flags << 26) >> 27 == 2 && own != m->m_54);
}

// The floor's cells (56 bytes each)
struct Cel43 {
    u8 m_00[0x38];
};
struct Grid43 {
    u8 m_00[4];
    Cel43 *m_04;
};
// The race's height maps: one by a cell kind's slot
struct Hmap43 {
    u8 *m_00[8];
    u8 m_20[8];
};
struct Own43 {
    u8 m_00[0xC64];
    Hmap43 *m_C64;
};
extern "C" {
int CollSurfaceFindFace(Grid43 *g, Vector3 *v, Slot43 *a, int exact);
int CollFaceHeight(Cel43 *c, Vector3 *v, Vector3 *n); // the floor's height there, its normal in n
int CollPosMove(St43 *s, Vector3 *v);
void func_80096E28(void *e, Vector3 *out, int shift);
// chunk_44's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_44(MATRIX *m, SVECTOR *a);
void func_80068B60(Model43 *m, Grid43 *g, Own43 *o);
}

#ifdef NON_MATCHING
// 157 aligned (group D14, from 162: the height map read through a pointer to the position). Left:
// the original hoists five stack addresses out of the loop and spills them (0xF0-0x104), reads
// the cell's kind with lb, and copies the cell into a second register (docs/matching).
// Group D34 (158 aligned, 443 -> 337 off by position, 466 built as the original): the frame and
// every slot the original's. The turn's matrices written in place (as Turn43, the inline, their
// slots were right but the blocks around them weren't), the first probe v in the loop body's
// scope, the wall's n, p declared in that order and n passed by value itself, and the wheels'
// x, w in a block after the turn. Left: in place, every stack address passed to a call is
// hoisted (the original hoists q.t, f.t, x, w and the wheels' n, and passes the rest fresh),
// 0x1000 is hoisted but loses its register ($fp) to the 1, and the cell's copy.
// Group D44 (158 -> 135 aligned, 464 built): f's block opened before the m_44C block, with
// f.t's pointer ft set there and passed to both VecAdds (see there). The other hoisted
// addresses are still ours, not the original's.
// Group D59 (135 -> 101 aligned, 465 built): the wheels' two blocks inside the x, w block, the
// second nested in the first, with n declared before v (n 0x78, v 0x88, n 0x98, v 0xA8: the
// original's slots), their n.vy stored through a pointer (the original's hoisted &n, spilled to
// 0x100 and 0x104), and both products through MulR43, so &r, &t, &q, &s, &f there are passed
// fresh and 0x1000 gets $fp. Left: &r, &t, &s and &q are still hoisted for the MatRotationSV_44s
// and the VecAdds (through RotSV43-style inlines too they're fresh, but the registers move,
// 133-157), and ft is no longer hoisted (the original's 0xF8). Then 101 -> 90 aligned (466
// built, the original's length): the ground test as m_64.vy > m_324, so vy is loaded first.
// Group D80b (90 -> 82 aligned): the translations through an accessor (MatT43), r.t inside AddT43,
// x's first two calls through XfT43 and its last two through px, w.vz through pw: x and w get
// the original's registers and slot (w $s4). Left: ft in $s0 (the original spills it to 0xF8)
// and &t, &s hoisted for their rotations (the original's are fresh), see docs/matching.
// Group D80c (82 -> 46 -> 52 aligned, 465 -> 466 built, 332 -> 134 off by position): the
// rotations through TRot43, f.t through MatT43 at both VecAdds (no variable), the floor's and
// first wheel's copy one c, the first wheel's cell set at f's top, the kind read first: every
// saved register and spill slot the original's. Left: pos's register for the height map (the
// original's $s2), the first wheel's cell = 0 (the original's at the turn's end) and its copy,
// the m_44C block's and the rotations' store order, and the x, w block's scheduling.

// A product and its translation's rotation, as an inline: the matrices' addresses passed in are
// substituted at each use, so each call gets them fresh (the original's), not one pseudo per
// address that CSE merges and loop.c hoists
static inline void MulR43(MATRIX *r, MATRIX *a, MATRIX *out) {
    MatMul(r, a, out);
    VecRotateGte((Vector3 *)&a->t, (Vector3 *)&out->t);
}
// w turned by f and moved by ft (D80b): x passed bare, so both calls get &x fresh, as the
// original's, while the caller's px for the next two calls is hoisted (the original's 0xFC)
static inline void XfT43(MATRIX *f, Vector3 *w, Vector3 *x, Vector3 *ft) {
    VecRotate(f, w, x);
    VecAdd(x, ft);
}
// qt plus r's translation, r's taken inside: the original's fresh r.t (D80b)
static inline void AddT43(Vector3 *qt, MATRIX *r) {
    VecAdd(qt, (Vector3 *)r->t);
}
// A matrix's translation through an accessor (D80b): written q.t in the caller, GCC first puts
// &q in a pseudo, and CSE then replaces every later sp+0x58 (the second product's &q, x's) with
// it, which loop.c hoists; the accessor's result is the translation's address alone
static inline Vector3 *MatT43(MATRIX *m) {
    return (Vector3 *)m->t;
}
// A rotation through a one-call inline (D80b, D80c): its matrix's address is substituted, so
// each call gets it fresh, as the original's, and loop.c hoists only the original's six addresses
static inline void TRot43(MATRIX *r, SVECTOR *e) {
    MatRotationSV_44(r, e);
}

/* Each bike of the run from this one: the floor under it and its wheels, its state on the
 * ground, its height from the race's height map, a hit wall's push, and its wheels' points from
 * its turned matrix. */
void func_80068B60(Model43 *m, Grid43 *g, Own43 *o) {
    RaceEntry *own = m->m_54;

    do {
        Vector3 v;
        // The floor's and the first wheel's cell copy, one variable for both (D80c): the copy is
        // then kept apart from the cell in both blocks, as the original's (c in $s2)
        Cel43 *c;

        {
            Cel43 *cell = 0;
            int k;

            v = m->m_64;
            k = CollSurfaceFindFace(g, &v, m->m_220->m_00, 0);
            if (k != -1) {
                cell = &g->m_04[k];
            }
            c = cell;
            if (!c) {
                Vector3 *n = &m->m_328;

                m->m_324 = 0;
                m->m_328.vx = 0;
                n->vy = 0x1000;
                n->vz = 0;
            } else {
                St43 *st;
                int y = CollFaceHeight(c, &v, &m->m_328);

                v.vy = y;
                m->m_324 = y;
                st = m->m_220;
                st->m_04 = st->m_00;
                st->m_00 = (Slot43 *)c;
                VecCopyL43(&st->m_08, &v);
                VecShr(&m->m_328, 14);
            }
        }
        if (m->m_3F0 == 3 || m->m_3F0 == 7 || m->m_3F0 == 8) {
            m->m_158 = 3;
        } else if (!m->m_3FC) {
            int was = m->m_158;

            // vy on the left: the original loads it first
            if (!(m->m_64.vy > m->m_324) || ((m->m_494 & 0x80) && was)) {
                m->m_158 = 3;
            } else {
                m->m_158 = 0;
            }
            m->m_34C = 0;
            m->m_358 = 0;
            if (was) {
                if (!m->m_158) {
                    m->m_34C = 1;
                }
            } else if (m->m_158) {
                m->m_358 = 1;
                m->m_35C = 16;
                VecCopyL43(&m->m_360, &m->m_2E4);
                m->m_294 = 0;
                m->m_288.vy = 0;
                m->m_44C = 1;
            }
        } else if (!(m->m_324 < m->m_64.vy)) {
            m->m_64.vy = m->m_324;
            m->m_294 = 1;
        }
        if (m->m_3FC == -2) {
            m->m_3FC = 0;
        }
        if (m->m_158) {
            Hmap43 *h;
            u8 *p;
            int d;
            int kind;

            if (m->m_36C) {
                m->m_36C = 0;
            }
            // The cell's kind read into a variable first (D80c): the original's lb, before the
            // height map's pointer (without the do, 464 built)
            kind = m->m_220->m_00->m_04;
            do {
                h = o->m_C64;
            } while (0);
            p = h->m_00[h->m_20[kind & 7] & 7];
            if (!p) {
                d = 0;
            } else {
                Vector3 *pos = &m->m_64;

                do {
                    d = (p[((pos->vx >> 9) & 0x3F) + ((pos->vz >> 3) & 0xFC0)] - 0x80) << 2;
                } while (0);
            }
            m->m_64.vy += d;
        }
        if (m->m_220) {
            Vector3 n, p;
            int k;

            VecCopyL43(&p, &m->m_64);
            k = CollPosMove(m->m_220, &p);
            if (k >= 0) {
                func_80096E28((u8 *)m->m_220->m_00 + (k * 4 + 0x1C), &n, 0x1A);
            }
            if (k != -1) {
                VEnt43 *e = &m->m_50[2];

                ((void (*)(void *, Vector3, int))e->m_04)((u8 *)m + e->m_00, n, 0x666);
                m->m_3FC = 0;
            }
        }
        {
            MATRIX f;
            // The first wheel's cell, set here (D80c): live across the turn, it ranks under the
            // copy and the wheel's other pseudos and takes the original's $s3, which moves w, v, g,
            // the 1 and 0x1000 to the original's $s4-$fp
            Cel43 *cell = 0;
            {
                int a = m->m_44C;
                int prev = m->m_440;

                if (a) {
                    if (a == 1) {
                        m->m_440 = 0x1000;
                    } else if (a == 2) {
                        m->m_440 = 0;
                    }
                }
                m->m_448 = m->m_444;
                m->m_444 = ((m->m_440 - prev) << 12) / m->m_454;
            }
            {
                // The model's matrix from its three angles (0x29C about y, then 0x298 about x, 0x2A0
                // about z), written in place: its locals then take the original's slots from 0x58
                {
                    MATRIX q, r;
                    SVECTOR e1;
                    MATRIX t;
                    SVECTOR e2;
                    MATRIX s;
                    SVECTOR e3;

                    e1.vx = 0;
                    {
                        int y = m->m_29C;

                        e1.vy = y;
                    }
                    e1.vz = 0;
                    TRot43(&r, &e1);
                    r.t[2] = r.t[1] = r.t[0] = 0;
                    {
                        int x = m->m_298;

                        e2.vx = x;
                    }
                    e2.vy = 0;
                    e2.vz = 0;
                    TRot43(&t, &e2);
                    t.t[2] = t.t[1] = t.t[0] = 0;
                    MulR43(&r, &t, &q);
                    AddT43(MatT43(&q), &r);
                    e3.vx = 0;
                    e3.vy = 0;
                    {
                        int z = m->m_2A0;

                        e3.vz = -z;
                    }
                    TRot43(&s, &e3);
                    s.t[2] = s.t[1] = s.t[0] = 0;
                    MulR43(&q, &s, &f);
                    // f.t through the accessor at both of its VecAdds, no variable (D80c): loop.c
                    // hoists and matches the two (the original's 0x3C spilled at 0xF8, its pseudo
                    // made after q.t's, so its slot is after q.t's 0xF4), and the VecRotateGte's
                    // f.t before them stays fresh
                    VecAdd(MatT43(&f), MatT43(&q));
                }
                {
                    Vector3 x, w;
                    Vector3 *px;
                    Vector3 *pw = &w;

                    // w.vz through pw, as the original's `sw $t1, 0x8($s4)` (D78, D80b)
                    w.vx = 0;
                    w.vy = 0;
                    pw->vz = 0xCF5;
                    XfT43(&f, &w, &x, MatT43(&f));
                    px = &x;
                    VecSubTo(&w, &m->m_64, px);
                    VecCopy43(&m->m_234, &w);
                    VecAddTo(&w, &m->m_64, px);
                    VecCopy43(&m->m_240, &w);
                    // The wheels' floors in x, w's block, the second wheel's nested in the first's,
                    // n before v: their locals then take the original's slots (0x78-0xB4)
                    {
                        Vector3 n, v;
                        int k;

                        v = m->m_234;
                        k = CollSurfaceFindFace(g, &v, m->m_22C->m_00, 0);
                        if (k != -1) {
                            cell = &g->m_04[k];
                        }
                        c = cell;
                        if (!c) {
                            // n.vy through a pointer: the original's hoisted &n
                            Vector3 *pn = &n;

                            n.vx = 0;
                            pn->vy = 0x1000;
                            n.vz = 0;
                            m->m_24C = 0;
                        } else {
                            St43 *st;
                            int y = CollFaceHeight(c, &v, &n);

                            v.vy = y;
                            m->m_24C = y;
                            st = m->m_22C;
                            st->m_04 = st->m_00;
                            st->m_00 = (Slot43 *)c;
                            VecCopyL43(&st->m_08, &v);
                        }

                        {
                            Cel43 *cell = 0;
                            Cel43 *c;
                            Vector3 n, v;
                            int k;

                            v = m->m_240;
                            k = CollSurfaceFindFace(g, &v, m->m_230->m_00, 0);
                            if (k != -1) {
                                cell = &g->m_04[k];
                            }
                            c = cell;
                            if (!c) {
                                Vector3 *pn = &n;

                                n.vx = 0;
                                pn->vy = 0x1000;
                                n.vz = 0;
                                m->m_250 = 0;
                            } else {
                                St43 *st;
                                int y = CollFaceHeight(c, &v, &n);

                                v.vy = y;
                                m->m_250 = y;
                                st = m->m_230;
                                st->m_04 = st->m_00;
                                st->m_00 = (Slot43 *)c;
                                VecCopyL43(&st->m_08, &v);
                            }
                        }
                    }
                }
            }
        }
        m = (Model43 *)m->m_1B4.m_next->m_bike;
    } while (KIND43(m->m_54->m_flags) == 2 && own != m->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_43", func_80068B60);
#endif

int func_800692A8(Model43 *m, Track *t) {
    return t->m_lists[m->m_1B4.m_sec1].m_lines[m->m_1B4.m_lane][m->m_1B4.m_pt1].m_0F != 0;
}
