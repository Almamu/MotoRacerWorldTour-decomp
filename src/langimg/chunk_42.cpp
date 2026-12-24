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
    u8 m_110[0x54];
    Vec42 m_164;
    int m_170;
    u8 m_174[0x24];
    int m_198;
    u8 m_19C[0x18];
    Link42 m_1B4;
    u8 m_1B8[0x24];
    int m_1DC;
    u8 m_1E0[0x14];
    int m_1F4;
    int m_1F8;
    int m_1FC;
    int m_200;
    u8 m_204[0xC];
    int m_210;
    int m_214;
    u8 m_218[0x60];
    int m_278;
    Vec42 m_27C;
    u8 m_288[0x4];
    int m_28C;
    u8 m_290[0x4];
    int m_294;
    u8 m_298[0x70];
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
    u8 m_3F0[0x4];
    int m_3F4;
    int m_3F8;
    int m_3FC;
    int m_400;
    u8 m_404[0x1C];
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

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_42", func_80065954);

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
