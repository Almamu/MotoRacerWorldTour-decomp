#include "common.h"
#include "psyq.h"

/* The game's code built with GCC 2.91.66: a bike's model and its motion
 * (docs/matching/issue-44-langimg-chunk43.md). */

extern "C" {
// A bike (chunk_09's Bike): its kind in bits 1-5
struct Model43;
struct Parts43;
struct St43;
struct VEnt43;
struct Owner43 {
    u32 m_00;
    u8 m_04[0x2C];
    struct Model43 *m_30;
    u8 m_34[0x154];
    u8 m_188;
    u8 m_189[0x1A7];
    struct Parts43 *m_330;
};
// A row of a table (32 bytes)
struct Row43 {
    u8 m_00[7];
    s8 m_07;
    u8 m_08[6];
    u8 m_0E; // its height, in 2048ths
    u8 m_0F;
    u8 m_10[0x10];
};
// A table's entry (20 bytes)
struct Ent43 {
    u8 m_00[8];
    Row43 **m_08;
    u8 m_0C[8];
};
struct Bike43 {
    u32 m_00; // its kind in bits 1-5
    u8 m_04[0x2C];
    struct Model43 *m_30;
};
// A link to another bike (0x40 bytes)
struct Link43 {
    Bike43 *m_00;
    u8 m_04[0x3C];
};
// The camera (chunk_35's Cam35)
struct Tab43 {
    u8 m_00[0x28];
    Ent43 *m_28;
    int m_2C;
    u8 m_30[0x44];
    Bike43 *m_74;
    int m_78, m_7C, m_80;
    u8 m_84[4];
    int m_88;
    u8 m_8C[4];
    int m_90[7];
    struct Model43 *m_AC[4][5];
};
struct Hold43 {
    u8 m_00[0x52C];
    int m_52C;
};
struct Slot43 {
    u8 m_00[4];
    s8 m_04;
};
struct Vec43 {
    int x, y, z;
};
// A wheel's state on the floor: its cell, the one before, its point
struct St43 {
    Slot43 *m_00;
    Slot43 *m_04;
    Vec43 m_08;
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
    Vec43 m_B28;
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
    Vec43 m_14;
    int m_20[3];
    Vec43 m_2C;
    int m_38[13];
};
struct Model43 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x18];
    struct VEnt43 *m_50; // the vtable
    Owner43 *m_54;
    u8 m_58[0xC];
    Vec43 m_64;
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
    Vec43 m_11C;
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
    Link43 m_1B4;
    int m_1F4;
    int m_1F8;
    int m_1FC;
    int m_200;
    int m_204, m_208;
    u8 m_20C[4];
    int m_210;
    int m_214;
    int m_218;
    u8 m_21C[4];
    struct St43 *m_220;
    u8 m_224[0x8];
    struct St43 *m_22C;
    struct St43 *m_230;
    Vec43 m_234; // the wheels' points
    Vec43 m_240;
    int m_24C; // and their floors' heights
    int m_250;
    u8 m_254[0x24];
    int m_278;   // its speed
    Vec43 m_27C; // its velocity
    Vec43 m_288;
    int m_294;
    int m_298;
    int m_29C;
    int m_2A0;
    MATRIX m_2A4;
    MATRIX m_2C4;
    Vec43 m_2E4; // its direction
    u8 m_2F0[0x1C];
    Vec43 m_30C;
    Vec43 m_318;
    int m_324;   // the floor's height
    Vec43 m_328; // and its normal
    u8 m_334[0x8];
    int m_33C;
    u8 m_340[0xC];
    int m_34C;
    u8 m_350[0x8];
    int m_358;
    short m_35C;
    u8 m_35E[0x2];
    Vec43 m_360;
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
extern int D_800D5FD4;
void func_800643E4(Model43 *m);
void func_80016268(Model43 *m, SVECTOR *r, Vec43 *v);
void func_80063848(Model43 *d, Model43 *s);
void func_80064608(Model43 *m, int a);
void func_80067650(Model43 *d, Model43 *s, int a);
void func_800630D8(Model43 *m);

void func_80098F94(Vec43 *v, int shift);
int func_80099C20(Vec43 *a, Vec43 *b, int shift); // a dot product
Vec43 *func_800997A4(Vec43 *a, Vec43 *b);
Vec43 *func_8009975C(Vec43 *d, Vec43 *s, int k);
Vec43 *func_800995C4(Vec43 *v, int len);
Vec43 *func_800998D0(Vec43 *out, Vec43 *a, Vec43 *b);
Vec43 *func_800997D0(Vec43 *v, Vec43 *a);
int func_8009923C(Vec43 *v);
void func_80067230(Model43 *m, Vec43 *v, int a);

extern int D_800CB434, D_800CB43C;
extern int D_800CB42C, D_800CB430, D_800CB438, D_800CB440, D_800CB444, D_800CB458, D_800CB45C,
    D_800CB460;
void func_800681A4(Model43 *m, Bike43 *b, void *o, Hold43 *h, Tab43 *c);
extern int D_800D6100;
int func_8001D018(Tab43 *c, Link43 *a, Link43 *b);
int abs(int x);
void func_80068900(Model43 *m, Tab43 *c);

void func_800673CC(Model43 *m);
void func_8006741C(Model43 *m, Vec43 n);
void func_800673DC(Model43 *m);
void func_80068038(Model43 *m, int len);
void func_800678C8(Model43 *m, Tab43 *c);
int func_800692A8(Model43 *m, Tab43 *t);
}

static inline void VecCopyL43(Vec43 *d, Vec43 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

static inline void ZeroVec43(Vec43 *v) {
    v->x = 0;
    v->y = 0;
    v->z = 0;
}

static inline void VecCopy43(Vec43 *d, Vec43 *s) {
    d->x = s->x;
    d->y = s->y;
    d->z = s->z;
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

void func_8006741C(Model43 *m, Vec43 n) {
    Vec43 h, d, r, t, u;
    int c, e, l;

    func_80098F94(&n, 12);
    h = m->m_27C;
    d = m->m_27C;
    func_80098F94(&d, 12);
    c = func_80099C20(&d, &n, 12);
    e = func_80099C20(&h, &n, 12);
    if (c < -4075) {
        Vec43 *pu = &u;
        Vec43 *pt = &t;

        func_800997A4(pu, &h);
        func_8009975C(pt, pu, 3);
    } else if (e > 0) {
        VecCopyL43(&r, &h);
        goto add;
    } else {
        VecCopyL43(&r, &n);
        func_800995C4(&r, e);
        func_800998D0(&t, &h, &r);
    }
    VecCopyL43(&r, &t);
add:
    t = n;
    func_800997D0(&r, &t);
    l = func_8009923C(&r);
    if (m->m_118 < l) {
        l = m->m_118;
        func_80098F94(&r, 12);
        VecCopyL43(&r, func_800995C4(&r, l));
    }
    m->m_278 = l;
    VecCopy43(&m->m_27C, &r);
    m->m_F0 = 300;
    VecCopyL43(&m->m_2E4, &m->m_27C);
    func_80098F94(&m->m_2E4, 12);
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
    func_80016268(d, &d->m_70, &d->m_64);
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
void func_80098E9C(Vec43 *v);
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out); // a product, returns out
void func_8009887C(Vec43 *v, Vec43 *out);
Vec43 *func_80098768(MATRIX *m, Vec43 *v, Vec43 *out);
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
    func_80098674(r, a, out);
    func_8009887C((Vec43 *)&a->t, (Vec43 *)&out->t);
    func_800997D0((Vec43 *)&out->t, (Vec43 *)&r->t);
}

static inline void TCopy43(MATRIX *d, Vec43 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->t[0] = x;
    d->t[1] = y;
    d->t[2] = z;
}

static inline void SetV43(Vec43 *v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// in turned by m into out, plus m's translation: through the inline the stack addresses are
// built before the input's stores (the arguments first), as the original
static inline void Xf43(MATRIX *m, Vec43 *in, Vec43 *out) {
    func_80098768(m, in, out);
    func_800997D0(out, (Vec43 *)m->t);
}

#ifdef NON_MATCHING
/* Each bike of the run from this one: its lean from its turn, its drawn matrix and position, its
 * parts' angles, and whether it's slower than its section allows. 31 aligned (473 of the 476
 * instructions): the last block loads m_210 and m_46C after the row's pointer (the original loads
 * them first and keeps m_468 in two registers, $a1 then $a2), so three instructions fewer. */
void func_800678C8(Model43 *m, Tab43 *c) {
    Owner43 *own = m->m_54;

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
            Vec43 t;
            int a, d;

            m->m_34 = &m->m_2C4;
            t.x = m->m_19C + m->m_27C.x;
            t.y = 0;
            t.z = m->m_1A4 + m->m_27C.z;
            func_80098E9C(&t);
            a = gAcosTable[(t.z + 0x1000) >> 1];
            if (t.x < 0) {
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
        m->m_70.vx = -m->m_2E4.y >> 2;
        m->m_70.vy = m->m_29C;
        m->m_70.vz = m->m_2A0;
        if (m->m_158) {
            m->m_64.y = m->m_324;
        }
        {
            Vec43 p = m->m_64;

            if (!m->m_14D) {
                p.y -= m->m_420;
            }
            TCopy43(m->m_34, &p);
            if (m->m_35C) {
                MATRIX r = m->m_2A4;
                Vec43 q = p;
                Vec43 o, s;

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
                func_800997D0(&q, &o);
                TCopy43(m->m_34, &q);
            }
            {
                SVECTOR a;

                a.vx = (m->m_D4 << 12) / 0x6488;
                a.vy = 0;
                a.vz = 0;
                m->m_54->m_330->m_C14 = a;
            }
            {
                SVECTOR a;

                a.vx = (m->m_D4 << 12) / 0x6488;
                a.vy = 0;
                a.vz = 0;
                m->m_54->m_330->m_B94 = a;
            }
            {
                Vec43 a;

                SetV43(&a, 0, 0, m->m_3F4);
                VecCopyL43(&m->m_54->m_330->m_B28, &a);
            }
            {
                SVECTOR a;
                int x = m->m_3F8;

                a.vx = x;
                a.vy = 0;
                a.vz = 0;
                do {
                    m->m_54->m_330->m_A94 = a;
                } while (0);
            }
        }
        m->m_14A = 0;
        {
            Row43 **rows0 = c->m_28[m->m_1F4].m_08;
            int b = m->m_468;
            int k = m->m_46C;
            int v = rows0[m->m_210][m->m_1F8].m_0E << 11;
            int r0, r1;

            if (b < v) {
                v = (k * ((v - b) >> 2) >> 10) + b;
            }
            r0 = v;
            if (m->m_3F0 == 7) {
                r0 <<= 1;
            }
            v = c->m_28[m->m_1FC].m_08[m->m_210][m->m_200].m_0E;
            v <<= 11;
            if (b < v) {
                v = (k * ((v - b) >> 2) >> 10) + b;
            }
            r1 = v;
            if (m->m_3F0 == 7) {
                r1 <<= 1;
            }
            if (r1 < r0 && m->m_278 >= r0 - 0x14000) {
                m->m_14A = 1;
            }
        }
        m->m_149 = m->m_14A == 0;
        m = m->m_1B4.m_00->m_30;
    } while (KIND43(m->m_54->m_00) == 2 && own != m->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_43", func_800678C8);
#endif

void func_80068038(Model43 *m, int len) {
    int top;

    if (m->m_384) {
        int d = m->m_208 - m->m_204;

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
    if (D_800D5FD4 & 1) {
        m->m_33C /= 3;
    }
}

void func_800681A4(Model43 *m, Bike43 *b, void *o, Hold43 *h, Tab43 *c) {
    Owner43 *own = m->m_54;
    Model43 *lead = c->m_74->m_30;

    do {
        if (m->m_214 != -1) {
            if (c->m_88) {
                m->m_490 = 4;
                m->m_498 = 0;
            } else if (m->m_490 == 6) {
                int d = m->m_208 - m->m_204;

                if (d < 0) {
                    d += c->m_2C;
                }
                if (d >= m->m_48C) {
                    m->m_490 = 0;
                }
            } else {
                Bike43 *nb = m->m_1B4.m_00;

                if (m->m_490 == 3) {
                    if (func_8001D018(c, &m->m_1B4, &m->m_498->m_1B4) < 0) {
                        m->m_490 = 0;
                        m->m_498 = 0;
                    } else if (!func_800692A8(m, c)) {
                        m->m_490 = 5;
                    }
                } else if (KIND43(nb->m_00) == 2 &&
                           (m->m_3F0 == 3 || m->m_3F0 == 7 || m->m_3F0 == 8)) {
                    Model43 *n = nb->m_30;

                    if (n->m_474 < m->m_474) {
                        int d = func_8001D018(c, &m->m_1B4, &n->m_1B4);

                        if (d < D_800CB460 && d > 0) {
                            m->m_490 = 5;
                            m->m_498 = n;
                        }
                    }
                }
                if (m->m_490 == 5 && func_800692A8(m, c) &&
                    func_8001D018(c, &m->m_1B4, &m->m_498->m_1B4) < D_800CB460) {
                    m->m_490 = 3;
                }
                if (m->m_490 != 3 && m->m_490 != 6 && m->m_490 != 5 && m->m_490 != 8) {
                    m->m_490 = 0;
                    m->m_498 = 0;
                    if (m->m_214 < c->m_7C || c->m_7C == -1) {
                        if ((c->m_78 + 1 == m->m_474 || (c->m_78 == 0 && m->m_474 == 0)) &&
                            m->m_218 == c->m_90[m->m_474] - 1 &&
                            D_800CB458 <
                                func_8001D018(c, &lead->m_1B4, &c->m_AC[m->m_474][0]->m_1B4)) {
                            if (m->m_438 > 0) {
                                m->m_490 = 1;
                                m->m_498 = lead;
                                m->m_438 -= D_800D6100;
                            }
                        }
                    } else if (m->m_214 == c->m_7C + 1) {
                        m->m_490 = 2;
                        m->m_498 = lead;
                    }
                }
                if (m->m_490 == 0 && m->m_218 + 1 < c->m_90[m->m_474]) {
                    m->m_490 = 2;
                    m->m_498 = c->m_AC[m->m_474][m->m_218 + 1]->m_54->m_30;
                }
                {
                    int k = c->m_80;

                    if (k == m->m_474) {
                        int i = m->m_218;
                        int j = i + 1;

                        if (i == 0 && j < c->m_90[k]) {
                            m->m_490 = 5;
                            m->m_498 = c->m_AC[k][j]->m_54->m_30;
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
            int d = func_8001D018(c, &m->m_1B4, &m->m_498->m_1B4);

            if (D_800CB438 < d) {
                m->m_494 |= 2;
            } else if (KIND43(m->m_498->m_54->m_00) == 1) {
                m->m_494 = 2;
            } else if (D_800CB430 < d) {
                m->m_494 |= 4;
            } else {
                m->m_494 |= 1;
            }
            break;
        }
        case 5: {
            int d = func_8001D018(c, &m->m_1B4, &m->m_498->m_1B4);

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
        if (c->m_7C != -1) {
            int k = m->m_214 - c->m_7C;

            if (m->m_214 < c->m_7C) {
                k = c->m_7C - m->m_214;
            }
            if (k == 1) {
                int d = func_8001D018(c, &lead->m_1B4, &m->m_1B4);

                if (D_800CB440 < d && d < D_800CB444 && m->m_43C > 0) {
                    int lim;

                    m->m_43C -= D_800D6100;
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
        m = m->m_1B4.m_00->m_30;
    } while (KIND43(m->m_54->m_00) == 2 && own != m->m_54);
}

#ifdef NON_MATCHING
// 6 off: the next model's mask is loaded with $a1 and $a0 for the table and the index where
// the original has $a0 and $a2. The first test inverted (its done = 1 placed last, as the
// original's), done = 1 before k = 0 (not cross-jumped with it), the bit tests as == 0 (not
// xori; bit 0 tested as the while's entry, not in the if), and own on the left of the loop's test.
void func_80068900(Model43 *m, Tab43 *c) {
    Owner43 *own = m->m_54;

    do {
        int d;

        d = m->m_410 = func_8001D018(c, &m->m_1B4, &c->m_74->m_30->m_1B4);
        m->m_14D = (D_800CB43C < d) | (d < D_800CB434);
        m->m_454 = (D_800D6100 << 12) / 1000;
        m->m_458 = D_800D6100;
        if (!m->m_14D) {
            int k = m->m_210;
            Model43 *n = m->m_1B4.m_00->m_30;
            int done = 0;

            if ((u32)(m->m_3F0 - 1) >= 2) {
                if (m->m_490 == 2 || m->m_490 == 5) {
                    if (m->m_498 == n) {
                        k = n->m_210;
                        done = 1;
                    }
                } else if ((u32)m->m_490 < 2) {
                    Row43 **rows = c->m_28[m->m_1F4].m_08;

                    if (abs((rows[k][m->m_1F8].m_07 - rows[0][m->m_1F8].m_07) << 9) < 0x1000) {
                        done = 1;
                        k = 0;
                    }
                }
            } else {
                done = 1;
            }
            if (!done) {
                int bits = c->m_28[n->m_1F4].m_08[n->m_210][n->m_1F8].m_0F;
                bits &= 0x3F;

                if (((bits >> k) & 1) == 0 && bits) {
                    k = 0;
                    while (((bits >> k) & 1) == 0) {
                        k++;
                    }
                }
            }
        }
        m = m->m_1B4.m_00->m_30;
    } while ((int)(m->m_54->m_00 << 26) >> 27 == 2 && own != m->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_43", func_80068900);
#endif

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
int func_8001A6AC(Grid43 *g, Vec43 *v, Slot43 *a, int exact);
int func_8001AFF4(Cel43 *c, Vec43 *v, Vec43 *n); // the floor's height there, its normal in n
int func_8001B350(St43 *s, Vec43 *v);
void func_80096E28(void *e, Vec43 *out, int shift);
void func_80099D48(Vec43 *v, int shift);
void func_8006973C(MATRIX *m, SVECTOR *a);
void func_80068B60(Model43 *m, Grid43 *g, Own43 *o);
}

// The model's matrix from its three angles (0x29C about y, then 0x298 about x, 0x2A0 about z)
static inline void Turn43(Model43 *m, MATRIX *f) {
    MATRIX q, r;
    SVECTOR e1;
    MATRIX t;
    SVECTOR e2;
    MATRIX s;
    SVECTOR e3;

    // The angles through ints: the original loads them whole (lw), GCC narrows a direct copy (lhu).
    e1.vx = 0;
    {
        int y = m->m_29C;

        e1.vy = y;
    }
    e1.vz = 0;
    func_8006973C(&r, &e1);
    r.t[2] = r.t[1] = r.t[0] = 0;
    {
        int x = m->m_298;

        e2.vx = x;
    }
    e2.vy = 0;
    e2.vz = 0;
    func_8006973C(&t, &e2);
    t.t[2] = t.t[1] = t.t[0] = 0;
    func_80098674(&r, &t, &q);
    func_8009887C((Vec43 *)t.t, (Vec43 *)q.t);
    func_800997D0((Vec43 *)q.t, (Vec43 *)r.t);
    e3.vx = 0;
    e3.vy = 0;
    {
        int z = m->m_2A0;

        e3.vz = -z;
    }
    func_8006973C(&s, &e3);
    s.t[2] = s.t[1] = s.t[0] = 0;
    func_80098674(&q, &s, f);
    func_8009887C((Vec43 *)s.t, (Vec43 *)f->t);
    func_800997D0((Vec43 *)f->t, (Vec43 *)q.t);
}

#ifdef NON_MATCHING
/* Each bike of the run from this one: the floor under it and its wheels, its state on the
 * ground, its height from the race's height map, a hit wall's push, and its wheels' points from
 * its turned matrix. */
void func_80068B60(Model43 *m, Grid43 *g, Own43 *o) {
    Owner43 *own = m->m_54;

    do {
        {
            Cel43 *cell = 0;
            Cel43 *c;
            Vec43 v;
            int k;

            v = m->m_64;
            k = func_8001A6AC(g, &v, m->m_220->m_00, 0);
            if (k != -1) {
                cell = &g->m_04[k];
            }
            c = cell;
            if (!c) {
                Vec43 *n = &m->m_328;

                m->m_324 = 0;
                m->m_328.x = 0;
                n->y = 0x1000;
                n->z = 0;
            } else {
                St43 *st;
                int y = func_8001AFF4(c, &v, &m->m_328);

                v.y = y;
                m->m_324 = y;
                st = m->m_220;
                st->m_04 = st->m_00;
                st->m_00 = (Slot43 *)c;
                VecCopyL43(&st->m_08, &v);
                func_80099D48(&m->m_328, 14);
            }
        }
        if (m->m_3F0 == 3 || m->m_3F0 == 7 || m->m_3F0 == 8) {
            m->m_158 = 3;
        } else if (!m->m_3FC) {
            int was = m->m_158;

            if (!(m->m_324 < m->m_64.y) || ((m->m_494 & 0x80) && was)) {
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
                m->m_288.y = 0;
                m->m_44C = 1;
            }
        } else if (!(m->m_324 < m->m_64.y)) {
            m->m_64.y = m->m_324;
            m->m_294 = 1;
        }
        if (m->m_3FC == -2) {
            m->m_3FC = 0;
        }
        if (m->m_158) {
            Hmap43 *h;
            u8 *p;
            int d;

            if (m->m_36C) {
                m->m_36C = 0;
            }
            do {
                h = o->m_C64;
            } while (0);
            p = h->m_00[h->m_20[m->m_220->m_00->m_04 & 7] & 7];
            if (!p) {
                d = 0;
            } else {
                do {
                    d = (p[((m->m_64.x >> 9) & 0x3F) + ((m->m_64.z >> 3) & 0xFC0)] - 0x80) << 2;
                } while (0);
            }
            m->m_64.y += d;
        }
        if (m->m_220) {
            Vec43 p, n;
            int k;

            VecCopyL43(&p, &m->m_64);
            k = func_8001B350(m->m_220, &p);
            if (k >= 0) {
                func_80096E28((u8 *)m->m_220->m_00 + (k * 4 + 0x1C), &n, 0x1A);
            }
            if (k != -1) {
                VEnt43 *e = &m->m_50[2];
                Vec43 w = n;

                ((void (*)(void *, Vec43, int))e->m_04)((u8 *)m + e->m_00, w, 0x666);
                m->m_3FC = 0;
            }
        }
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
            MATRIX f;
            Vec43 w, x;

            Turn43(m, &f);
            w.x = 0;
            w.y = 0;
            w.z = 0xCF5;
            func_80098768(&f, &w, &x);
            do {
                func_800997D0(&x, (Vec43 *)f.t);
            } while (0);
            func_800998D0(&w, &m->m_64, &x);
            VecCopy43(&m->m_234, &w);
            func_80099898(&w, &m->m_64, &x);
            VecCopy43(&m->m_240, &w);
        }
        {
            Cel43 *cell = 0;
            Cel43 *c;
            Vec43 v, n;
            int k;

            v = m->m_234;
            k = func_8001A6AC(g, &v, m->m_22C->m_00, 0);
            if (k != -1) {
                cell = &g->m_04[k];
            }
            c = cell;
            if (!c) {
                n.x = 0;
                n.y = 0x1000;
                n.z = 0;
                m->m_24C = 0;
            } else {
                St43 *st;
                int y = func_8001AFF4(c, &v, &n);

                v.y = y;
                m->m_24C = y;
                st = m->m_22C;
                st->m_04 = st->m_00;
                st->m_00 = (Slot43 *)c;
                VecCopyL43(&st->m_08, &v);
            }
        }
        {
            Cel43 *cell = 0;
            Cel43 *c;
            Vec43 v, n;
            int k;

            v = m->m_240;
            k = func_8001A6AC(g, &v, m->m_230->m_00, 0);
            if (k != -1) {
                cell = &g->m_04[k];
            }
            c = cell;
            if (!c) {
                n.x = 0;
                n.y = 0x1000;
                n.z = 0;
                m->m_250 = 0;
            } else {
                St43 *st;
                int y = func_8001AFF4(c, &v, &n);

                v.y = y;
                m->m_250 = y;
                st = m->m_230;
                st->m_04 = st->m_00;
                st->m_00 = (Slot43 *)c;
                VecCopyL43(&st->m_08, &v);
            }
        }
        m = m->m_1B4.m_00->m_30;
    } while (KIND43(m->m_54->m_00) == 2 && own != m->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_43", func_80068B60);
#endif

int func_800692A8(Model43 *m, Tab43 *t) {
    return t->m_28[m->m_1F4].m_08[m->m_210][m->m_1F8].m_0F != 0;
}
