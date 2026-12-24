#include "common.h"

/* The game's code built with GCC 2.91.66: more of a bike's model
 * (docs/matching/issue-43-langimg-chunk42.md). */

extern "C" {
struct Vec42 {
    int x, y, z;
};
// A bike (chunk_09's Bike)
struct Model42;
struct Owner42 {
    u32 m_00; // its kind in bits 1-5
    u8 m_04[0x2C];
    struct Model42 *m_30;
    u8 m_34[0x10];
    s8 m_44; // its player's index
    u8 m_45[0x142];
    s8 m_187;
};
// A link to another bike (chunk_43's Link43)
struct Link42 {
    Owner42 *m_00;
};
// A bike's model (chunk_43's Model43)
struct Model42 {
    u8 m_00[0x54];
    struct Owner42 *m_54;
    u8 m_58[0xC];
    Vec42 m_64;
    u8 m_70[0x8];
    Vec42 m_78;
    u8 m_84[0x88];
    int m_10C;
    u8 m_110[0x3D];
    s8 m_14D;
    u8 m_14E[0xA];
    u8 m_158;
    u8 m_159[0xB];
    Vec42 m_164;
    int m_170;
    Vec42 m_174;
    int m_180;
    u8 m_184[8];
    int m_18C;
    u8 m_190[8];
    int m_198;
    Vec42 m_19C;
    Vec42 m_1A8;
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
    u8 m_218[0x54];
    Vec42 m_26C;
    int m_278;
    Vec42 m_27C;
    u8 m_288[0x4];
    int m_28C;
    u8 m_290[0x4];
    int m_294;
    int m_298;
    u8 m_29C[0x48];
    Vec42 m_2E4;
    Vec42 m_2F0;
    u8 m_2FC[0xC];
    int m_308;
    Vec42 m_30C;
    Vec42 m_318;
    u8 m_324[0x14];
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
    u8 m_360[0xC];
    int m_36C;
    int m_370;
    int m_374;
    u8 m_378[0x4];
    int m_37C;
    int m_380;
    u8 m_384[0x4];
    Vec42 m_388[8];
    int m_3E8;
    int m_3EC;
    int m_3F0;
    int m_3F4;
    int m_3F8;
    int m_3FC;
    int m_400;
    Vec42 m_404;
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
    u8 m_470[0x10];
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
    Owner42 *m_74;
    u8 m_78[0x4];
    int m_7C;
};

extern int D_800CB450, D_800CB454, D_800CB474;
int func_80065044(Model42 *o, int i, int j, int k, int s, int max, Tab42 *t);
void func_800650F8(Model42 *o, int *out, Tab42 *t);
void func_80068038(Model42 *m, int len);
void func_80098E9C(Vec42 *v);
// func_8009975C returns its destination, but this file's callers ignore it
void func_8009975C_v42(Vec42 *d, Vec42 *s, int k) __asm__("func_8009975C");
Vec42 *func_800996D4(Vec42 *d, int k, Vec42 *s);

extern int D_800CB42C;
Vec42 *func_80099718(Vec42 *d, Vec42 *s, int k);
Vec42 *func_8009975C(Vec42 *d, Vec42 *s, int k);
void func_80099898(Vec42 *out, Vec42 *a, Vec42 *b);

void func_800653F4(Model42 *m, int mask, Tab42 *t);
void func_800671EC(Model42 *m);
void func_80067230(Model42 *m, Vec42 *v, int f);
void func_800672F0(Model42 *m);
}

static inline void VecCopyL42(Vec42 *d, Vec42 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

static inline void VecCopy42(Vec42 *d, Vec42 *s) {
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
}

static inline void VecZero42(Vec42 *v) {
    v->x = 0;
    v->y = 0;
    v->z = 0;
}

#define KIND42(w) ((int)((w) << 26) >> 27)

#ifdef NON_MATCHING
/* Each bike of the run from this one: its target speed from the track's sections (or the
 * leader's), then its speed towards it. */
void func_800653F4(Model42 *m, int mask, Tab42 *t) {
    Vec42 a, c, b;
    int two = 2;
    Owner42 *own = m->m_54;
    Vec42 *pa = &a, *pc = &c, *pb = &b;

    do {
        if (t->m_34) {
            int f = m->m_494;
            int s = 0;
            int bit;

            if (!(f & 8)) {
                int s1, s2;

                s1 = 0;
                s2 = 0;
                if ((f & 0x202) != two) {
                    int v;

                    s1 = func_80065044(m, m->m_1F4, m->m_1F8, m->m_210, m->m_46C, m->m_464, t);
                    v = func_80065044(m, m->m_1FC, m->m_200, m->m_210, m->m_46C, m->m_464, t);
                    s1 += (v - s1) * m->m_1DC >> 12;
                    f = m->m_494;
                }
                if (f & 0x202) {
                    int v;

                    s2 = func_80065044(m, m->m_1F4, m->m_1F8, m->m_210, D_800CB474, D_800CB450, t);
                    v = func_80065044(m, m->m_1FC, m->m_200, m->m_210, D_800CB474, D_800CB450, t);
                    s2 += (v - s2) * m->m_1DC >> 12;
                    f = m->m_494;
                }
                if (f & 0x200) {
                    int l = t->m_74->m_30->m_10C;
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
                if (f & 4) {
                    int l = m->m_498->m_10C;

                    if (l < s1) {
                        s1 = l;
                    }
                }
                if (f & 0x20) {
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
                    func_80098E9C(pa);
                    func_800996D4(pb, m->m_278, pa);
                    func_8009975C_v42(pc, pb, 0x1000);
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
        m = m->m_1B4.m_00->m_30;
    } while (KIND42(m->m_54->m_00) == two && own != m->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_42", func_800653F4);
#endif

#ifdef NON_MATCHING
extern "C" {
// A lane's record of a track's point (32 bytes)
struct Rec42 {
    u8 m_00[7];
    s8 m_07; // the speed, in 1/512ths
    u8 m_08[6];
    u8 m_0E; // the target speed
    u8 m_0F; // bit 7: a stop
    u8 m_10[0x10];
};
// A track's point (20 bytes)
struct Pt42 {
    Vec42 m_00;
    u8 m_0C[6];
    u8 m_12; // the room to the left and the right
    u8 m_13;
};
// A section of the track (20 bytes)
struct Sec42 {
    int m_00; // how many points
    Pt42 *m_04;
    Rec42 **m_08; // by lane
    u8 m_0C[4];
    int m_10; // where it joins the main section
};
struct Trk42 {
    u8 m_00[0x28];
    Sec42 *m_28;
};
struct Game42 {
    u8 m_00[0x3EC];
    Trk42 *m_3EC;
};

int func_8001B76C(Trk42 *t);
int func_8009923C(Vec42 *v);
void func_8009964C(Vec42 *v, int k);
void func_800997D0(Vec42 *v, Vec42 *a);
void func_80099834(Vec42 *v, Vec42 *a);
void func_800998D0(Vec42 *out, Vec42 *a, Vec42 *b);
int func_80099B88(Vec42 *a, Vec42 *b);
void func_80099D48(Vec42 *v, int s);
void func_80065954(Model42 *m, Game42 *g);
}

// The point after (s, pt) on the track: the section's end goes back to its start, or from a
// side section to where it joins the main one
#define NEXT42(secs, s, pt) \
    do { \
        Sec42 *e_ = &(secs)[s]; \
\
        if (++(pt) >= e_->m_00) { \
            (pt) = 0; \
            if (s) { \
                (pt) = e_->m_10; \
                (s) = 0; \
            } \
        } \
    } while (0)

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

// All its calls in the original's order, 654 of 662 instructions, the original's frame. Left:
// the point stepped on (NEXT42) is laid out differently where it is repeated for mode 2 and in
// the stop's search, and the registers that follow.
/* Each AI bike of the run from this one steered along its lane of the track: towards the
 * points ahead, its speed from their records, kept off the track's sides, then moved. */
void func_80065954(Model42 *m, Game42 *g) {
    Vec42 a, b, c, d, e, f;
    int big = 0x1388000;
    Owner42 *own = m->m_54;
    Vec42 *pd = &d;
    Vec42 *pa = &a, *pc = &c, *pb = &b, *pf = &f, *pe = &e;

    do {
        Trk42 *t = g->m_3EC;

        if (func_8001B76C(t)) {
            VecCopyL42(&m->m_2F0, &m->m_2E4);
            if (m->m_278 > 0) {
                int p2 = m->m_200;
                int frac = m->m_1DC;
                int lane = m->m_210;
                int pt = p2;
                int s;
                Sec42 *secs;
                int sn;
                int pn;

                if (m->m_3F0 == 2) {
                    Rec42 *r1 = &t->m_28[m->m_1F4].m_08[lane][m->m_1F8];
                    Rec42 *r2 = &t->m_28[m->m_1FC].m_08[lane][p2];

                    if (m->m_3FC) {
                        if (r2->m_0F & 0x80) {
                            m->m_3FC = -2;
                            m->m_358 = 0;
                            m->m_34C = 0;
                            m->m_36C = 1;
                            m->m_374 = m->m_298;
                        } else {
                            m->m_358 = 0;
                            m->m_34C = 0;
                        }
                    } else if (!(r2->m_0F & 0x80) && (r1->m_0F & 0x80) && m->m_400 != p2 &&
                               !(m->m_494 & 0x80) &&
                               m->m_10C >= ((((r2->m_0E - r1->m_0E) << 11) * frac >> 12) +
                                            (r1->m_0E << 11)) *
                                               3200 >>
                                   12) {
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
                s = m->m_1FC;
                VecCopyL42(&b, &t->m_28[s].m_04[pt].m_00);
                VecCopyL42(pa, &t->m_28[m->m_1F4].m_04[m->m_1F8].m_00);
                func_800998D0(pd, pa, &b);
                func_8009923C(pd);
                secs = t->m_28;
                NEXT42(secs, s, pt);
                if (m->m_3F0 == 2) {
                    NEXT42(secs, s, pt);
                    NEXT42(secs, s, pt);
                }
                if (m->m_3FC) {
                    while (!(secs[s].m_08[lane][pt].m_0F & 0x80)) {
                        NEXT42(secs, s, pt);
                    }
                }
                sn = s;
                pn = pt;
                NEXT42(secs, sn, pn);
                VecCopyL42(&b, &secs[s].m_04[pt].m_00);
                VecCopyL42(&c, &t->m_28[sn].m_04[pn].m_00);
                func_80099834(pc, pb);
                func_8009964C(pc, frac);
                func_80099D48(pc, 12);
                func_800997D0(pb, pc);
                if (!m->m_14D) {
                    int dot;
                    int h;
                    Pt42 *p;
                    int lo;
                    int hi;
                    Vec42 *p164;
                    Vec42 *p174;
                    int k;

                    VecCopyL42(pd, &t->m_28[m->m_1FC].m_04[m->m_200].m_00);
                    func_80099834(pd, &a);
                    func_8009964C(pd, frac);
                    func_80099D48(pd, 12);
                    func_800997D0(pd, &a);
                    e.x = m->m_1D0;
                    e.y = 0;
                    e.z = -m->m_1C8;
                    func_800998D0(pf, &m->m_64, pd);
                    dot = func_80099B88(&e, pf);
                    h = t->m_28[s].m_08[lane][pt].m_07 << 9;
                    h += ((t->m_28[sn].m_08[lane][pn].m_07 << 9) - h) * frac >> 12;
                    if (m->m_3F0 == 7) {
                        h = (h + m->m_348 * 7) >> 3;
                    } else if (m->m_3F0 == 2) {
                        h = (h + m->m_348 * 3) >> 2;
                    } else {
                        h = (h + m->m_348) >> 1;
                    }
                    m->m_348 = h;
                    p = &t->m_28[m->m_1F4].m_04[m->m_1F8];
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
                    func_8009964C(pe, m->m_170);
                    func_80099D48(pe, 12);
                    func_800997D0(&b, pe);
                    p164 = &m->m_164;
                    p174 = &m->m_174;
                    if (func_8009923C(p164) < func_8009923C(p174)) {
                        func_800997D0(p164, p174);
                        k = 1;
                    } else {
                        func_8009964C(p164, 7);
                        func_800997D0(p164, p174);
                        k = 3;
                    }
                    func_80099D48(p164, k);
                    func_800997D0(&b, p164);
                } else {
                    m->m_348 = 0;
                    VecZero42(&m->m_164);
                }
                VecCopyL42(&m->m_404, &b);
            }
            func_80099718(pb, &m->m_27C, m->m_454);
            func_8009975C(&a, pb, 0x1000);
            func_80099718(pc, &m->m_19C, m->m_454);
            func_8009975C(pb, pc, 0x1000);
            func_800997D0(&a, pb);
            DECAY42(m->m_19C.x, m->m_1A8.x);
            DECAY42(m->m_19C.y, m->m_1A8.y);
            DECAY42(m->m_19C.z, m->m_1A8.z);
            VecCopyL42(&m->m_26C, &m->m_78);
            VecCopyL42(&m->m_78, &m->m_64);
            func_800997D0(&m->m_64, &a);
        }
        m = m->m_1B4.m_00->m_30;
    } while (KIND42(m->m_54->m_00) == 2 && own != m->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_42", func_80065954);
#endif

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_42", func_800663AC);

void func_800671EC(Model42 *m) {
    int i;

    m->m_3E8 = 0;
    m->m_3EC = 0;
    for (i = 0; i < 8; i++) {
        m->m_388[i].x = 0;
        m->m_388[i].y = 0;
        m->m_388[i].z = 0;
    }
}

void func_80067230(Model42 *m, Vec42 *v, int f) {
    Vec42 b, a;

    VecCopyL42(&m->m_27C, v);
    func_80099718(&a, &m->m_27C, m->m_454);
    func_8009975C(&b, &a, 0x1000);
    func_80099898(&a, &m->m_78, &b);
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
    Vec42 *v;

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
    m->m_28C = 0;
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
