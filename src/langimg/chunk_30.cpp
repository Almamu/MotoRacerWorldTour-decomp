#include "common.h"
#include "psyq.h"

/* The game's code built with GCC 2.91.66: the race's cameras
 * (docs/matching/issue-31-langimg-chunk30.md). */

extern "C" {
struct Vec30 {
    long vx, vy, vz;
};
// A bike's model (chunk_35's Body35)
struct Body30 {
    u8 m_00[0x34];
    MATRIX *m_34; // its matrix
    u8 m_38[0x20];
    s8 m_58; // the camera's kind of view
    u8 m_59[0xB];
    Vec30 m_64;   // its position
    SVECTOR m_70; // its angles
    u8 m_78[0x78];
    short m_F0;
    u8 m_F2[2];
    int m_F4;
    u8 m_F8[0x14];
    int m_10C; // its speed
    int m_110;
    u8 m_114[8];
    Vec30 m_11C;
    u8 m_128[0x10];
    Vec30 m_138; // its heading
    u8 m_144[0x14];
    s8 m_158;
    u8 m_159;
    short m_15A[4];
    u8 m_162[0xBE];
    void *m_220;
    u8 m_224[0x1D0];
    s8 m_3F4; // the camera to be reset
    s8 m_3F5;
    u8 m_3F6[0x21];
    s8 m_417;
    int m_418;
    int m_41C;
};
// A bike (chunk_36's Bike36)
struct Bike30 {
    u32 m_00;
    u8 m_04[0x2C];
    Body30 *m_30;
    u8 m_34[0x10];
    s8 m_44;
    u8 m_45[0x142];
    s8 m_187;
    u8 m_188;
    s8 m_189;
    u8 m_18A[0xEE];
    Vec30 m_278;
    u8 m_284[0x40];
    u8 m_2C4[0x48];
    Vec30 m_30C;
    int m_318;
    void *m_31C; // its view (chunk_17's View17)
    u8 m_320[0x248];
};
// The race's settings
struct Hold30 {
    u8 m_00[0x51C];
    int m_51C[4]; // the fog by setting
    int m_52C;    // the race's state
};
struct Run30 {
    int m_00; // the race's kind of game
    u8 m_04[0xC];
    Hold30 *m_10;
    u8 m_14[0x2D4];
    Bike30 m_2E8[5];
    u8 m_1DF0[0x34];
    s8 m_1E24[2]; // the racers' bikes
};
// A camera: its matrix and its position
struct Cam30 {
    MATRIX m_00;
    u8 m_20[0xC0];
    Vec30 m_E0; // its position last frame
    Vec30 m_EC; // its speed
    Vec30 m_F8;
    Vec30 m_104;
    Vec30 m_110;
    Vec30 m_11C; // where it looks at
    Vec30 m_128;
    u8 m_134[0xC];
    int m_140; // its two angles
    int m_144;
    Vec30 m_148; // its offset (vz at 0x150)
    u8 m_154[4];
    int m_158;
    int m_15C; // its mode
    struct AnimChan30 {
        int m_00; // the value
        int m_04; // the target
        int m_08;
        int m_0C;
    } m_160;
    u8 m_170[0x18];
    int m_188; // how fast it follows
    int m_18C;
    int m_190; // its height
};
// The race (chunk_36's Own36)
// A racer's object (0x184 bytes)
struct Racer30 {
    u8 m_00[0x184];
};
struct Own30 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[0x2E8];
    int m_304;
    u8 m_308[0x54];
    int m_35C;
    u8 m_360[0x18];
    Run30 *m_378;
    u8 m_37C[0x7C];
    int m_3F8[2]; // the cameras' settings
    int m_400[2];
    int m_408[2];
    u8 m_410[0x20];
    int m_430[2]; // the cameras' modes
    s8 m_438[2];
    u8 m_43A[2];
    Cam30 *m_43C[2];
    u8 m_444[0x18];
    struct Path30 *m_45C;
    u8 m_460[4];
    int *m_464;
    u8 m_468[8];
    s8 m_470[2];
    u8 m_472[0x16];
    struct {
        unsigned m_on : 1; // the camera is live
    } m_488[2];
    u8 m_490[0xC];
    Racer30 m_49C[2];
};
struct Ref30 {
    u8 m_00[0x58];
    int m_58;
};
// A camera's path
struct Path30 {
    u8 m_00[0xC];
    Vec30 m_0C;
    u8 m_18[0x50];
    short m_68; // the angle
    short m_6A, m_6C;
    short m_6E;
    short m_70, m_72, m_74;
};

void func_80034190(SVECTOR *a, SVECTOR *b, short *c);
void func_80097F68(MATRIX *m, SVECTOR *r);
MATRIX *func_80098178(MATRIX *d, MATRIX *s);
void func_80098768(MATRIX *m, Vec30 *v, Vec30 *out);
Vec30 *func_800997D0(Vec30 *v, Vec30 *a);

extern short D_800BF3A0[][2]; // sines and cosines by angle (4.12)
extern int D_800CA7D8;        // a racer object, addressed as one la
extern int D_800CA934;
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out); // a product
void func_8009887C(long *in, long *out);
void func_8001D23C(void *r, int a, int b, int c, int d);

extern int D_800CBC94[1];
extern int D_800D6130; // the frame's time
Ref30 *func_80078FC4(void *a, int b);
int func_8004C9D0(Own30 *o, int i);
int func_8004CB5C(Own30 *o, int i);
void func_8004CD5C(Own30 *o, int i);
void func_8004CEFC(Own30 *o, int i);
void func_8004D068(Own30 *o, int i);
void func_8004D300(Own30 *o, int i);
void func_8004D734(Own30 *o, int i);
void func_8004E99C(Own30 *o, int i);
void func_8003425C(void *v, Bike30 *b, Cam30 *c);
Vec30 *func_800998D0(Vec30 *out, Vec30 *a, Vec30 *b);
void func_80098354(MATRIX *m, MATRIX *s);
void func_8004FE58(MATRIX *m, short *a);
void func_80099898(Vec30 *out, Vec30 *a, Vec30 *b);
Vec30 *func_8009975C(Vec30 *d, Vec30 *s, int k);
Vec30 *func_800996D4(Vec30 *d, int k, Vec30 *s);
void func_80098E9C(Vec30 *v);
void func_8009964C(Vec30 *v, int a);
void func_80099D48(Vec30 *v, int k);
void func_80078458(Cam30 *c, Vec30 *at);
Vec30 *func_80099718(Vec30 *d, Vec30 *s, int k);
Vec30 *func_80099DCC(Vec30 *d, Vec30 *s, int k);
int func_8009931C(Vec30 *v);

void func_8004D560(Own30 *o, int i);
void func_8004EE10(Own30 *o, int i);
void func_8004F0C4(Own30 *o, int i);
}

// The run's bike k, or 0
static inline Bike30 *Bike30At(Run30 *r, int k) {
    Bike30 *b = 0;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    return b;
}

static inline void VecCopyL30(Vec30 *d, Vec30 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec30(Vec30 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The camera's matrix: the transpose of r, its translation cleared
static inline void func_8004D560_set(Cam30 *c, MATRIX *r) {
    MATRIX t;

    func_80098178(&t, r);
    c->m_00 = t;
    c->m_00.t[0] = c->m_00.t[1] = c->m_00.t[2] = 0;
}

// The offset (0, 0x1000, 0) turned by a matrix, moved by t and added to pos
static inline void func_8004D560_offset(MATRIX *m, Vec30 *t, Vec30 *pos) {
    Vec30 res, w;

    SetVec30(&w, 0, 0x1000, 0);
    func_80098768(m, &w, &res);
    func_800997D0(&res, t);
    func_800997D0(pos, &res);
}

void func_8004D560(Own30 *o, int i) {
    int k = o->m_470[i];
    Body30 *m = 0;
    Bike30 *b = Bike30At(o->m_378, o->m_378->m_1E24[k]);
    Cam30 *c;

    if (b && (b->m_00 & 0x7E) == 0x42) {
        m = b->m_30;
    }
    c = o->m_43C[i];
    if (m) {
        SVECTOR a, d;
        MATRIX r;

        a = m->m_70;
        func_80034190(&a, &d, m->m_15A);
        func_80097F68(&r, &a);
        func_8004D560_set(c, &r);
        VecCopyL30(&c->m_F8, &m->m_64);
        {
            MATRIX t;

            func_80097F68(&t, &d);
            t.t[0] = t.t[1] = t.t[2] = 0;
            func_8004D560_offset(&t, (Vec30 *)t.t, &c->m_F8);
        }
    }
}

// A matrix's translation as a vector
static inline Vec30 *MatTrans30(MATRIX *m) {
    return (Vec30 *)m->t;
}

// An angle vector set from ints
static inline void SetSv30(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// v turned by m and moved by t
static inline void Apply30(MATRIX *m, Vec30 *v, Vec30 *t, Vec30 *out) {
    func_80098768(m, v, out);
    func_800997D0(out, t);
}

#ifdef NON_MATCHING
extern "C" {
extern Own30 *D_800C5E14; // the race
extern int D_800D5F38;
extern int D_800D5F40;
extern int D_800D49A4;
extern int D_800D6100;
extern int D_800CB2F0;
int func_8006BBC4(Cam30::AnimChan30 *c, int dt);
void func_8006BB9C(Cam30::AnimChan30 *c, int v);
int func_8004FE38(void *a, Cam30 *c, void *p);
void func_80098F94(Vec30 *v, int shift);
}

// v kept between lo and hi
#define CLAMP30(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

// All its calls in the original's order, 1161 of 1178 instructions; the frame 0x168 (the
// original's 0x170). Left: the original also spills the race flag (0x13C) and &c->m_104 (0x140),
// keeps c in $s5 and m in $s2, and holds the vectors' addresses of each scale-then-divide pair
// in saved registers (&tmp in $s1 before func_800996D4, &out in $s0), as if through an inline's
// pointer arguments; plain inlines with a local temporary or by-value returns don't give that.

/* The camera that rides on the bike: its height eased by the bike's speed and
 * slope, the eye behind and above the bike's heading, turned about the bike
 * by the camera's angle, and kept out of the scenery. */
void func_800998D0__ret(Vec30 *out, Vec30 *a, Vec30 *b) __asm__("func_800998D0");
void func_80099DCC__ret(Vec30 *d, Vec30 *s, int k) __asm__("func_80099DCC");
void func_8004D734(Own30 *o, int i) {
    Body30 *m = 0;
    Bike30 *b = Bike30At(o->m_378, o->m_378->m_1E24[o->m_470[i]]);
    Body30 *mb;
    Bike30 *bk;

    if (b && (b->m_00 & 0x7E) == 0x42) {
        m = b->m_30;
    }
    mb = m;
    bk = Bike30At(o->m_378, o->m_470[i]);
    if (m) {
        Cam30 *c = o->m_43C[i];

        if (!o->m_35C) {
            MATRIX mat;
            int turning;
            int kind;
            int speed;
            int slope;
            Vec30 pos;
            Vec30 dir;
            int r;
            int f;
            int k;
            int d;

            func_80098354(&mat, m->m_34);
            turning = m->m_158;
            kind = m->m_58;
            speed = m->m_10C;
            slope = m->m_F4;
            pos = m->m_64;
            dir = m->m_138;
            c->m_144 = o->m_408[i];
            if (c->m_15C == 0 && m->m_417) {
                c->m_15C = 3;
            } else if (c->m_15C == 3 && !m->m_417) {
                c->m_15C = 5;
            }
            if ((c->m_15C == 0 || c->m_15C == 5) && m->m_41C) {
                c->m_15C = 4;
            } else if (c->m_15C == 4 && !m->m_41C) {
                c->m_15C = 5;
            }
            r = 0;
            if (D_800C5E14->m_378->m_10->m_52C == 5) {
                r = o->m_304 != 0;
            }
            if (r) {
                c->m_160.m_04 = speed >= 0x3000 ? 0x199 : 0x2AA;
                c->m_160.m_08 = 0x28F;
                c->m_160.m_0C = 0x88;
                func_8006BBC4(&c->m_160, D_800D6100);
            } else {
                switch (c->m_15C) {
                case 4:
                    c->m_160.m_04 = m->m_41C;
                    c->m_160.m_08 = 0x3D7;
                    c->m_160.m_0C = 0xCC;
                    func_8006BBC4(&c->m_160, D_800D6100);
                    break;
                case 3:
                    c->m_160.m_04 = m->m_418;
                    c->m_160.m_08 = 0x47A;
                    c->m_160.m_0C = 0x200;
                    func_8006BBC4(&c->m_160, D_800D6100);
                    break;
                case 5:
                    c->m_160.m_04 = 0;
                    c->m_160.m_08 = 0x28F;
                    c->m_160.m_0C = 0xCC;
                    func_8006BBC4(&c->m_160, D_800D6100);
                    if (abs(c->m_160.m_00) < 8) {
                        func_8006BB9C(&c->m_160, 0);
                        c->m_15C = 0;
                    }
                    break;
                case 1:
                    c->m_160.m_04 = 0x400;
                    c->m_160.m_08 = 0x451;
                    c->m_160.m_0C = 0x800;
                    func_8006BBC4(&c->m_160, D_800D6100);
                    if (turning || c->m_160.m_00 >= c->m_160.m_04) {
                        c->m_15C = 2;
                    }
                    break;
                case 2:
                    c->m_160.m_04 = 0;
                    c->m_160.m_08 = 0x28F;
                    c->m_160.m_0C = 0x100;
                    func_8006BBC4(&c->m_160, D_800D6100);
                    if (c->m_160.m_00 < 8) {
                        func_8006BB9C(&c->m_160, 0);
                        c->m_15C = 0;
                    }
                    break;
                case 6:
                    c->m_160.m_04 = 0x1000;
                    c->m_160.m_08 = 0x199;
                    c->m_160.m_0C = 0x100;
                    func_8006BBC4(&c->m_160, D_800D6100);
                    if (c->m_160.m_00 >= 0x1000) {
                        func_8006BB9C(&c->m_160, 0);
                        c->m_15C = 0;
                    }
                    break;
                }
            }
            if (m->m_3F5 || bk->m_187 || bk->m_189) {
                if (!bk->m_318) {
                    MATRIX t;
                    Vec30 s;

                    func_80098354(&t, m->m_34);
                    t.t[0] = 0;
                    t.t[1] = 0;
                    t.t[2] = 0;
                    {
                        Vec30 res, w;

                        SetVec30(&w, 0x3000, 0, 0);
                        Apply30(&t, &w, MatTrans30(&t), &res);
                        func_80099898(&s, &res, &m->m_64);
                    }
                    VecCopyL30(&pos, &s);
                    VecCopyL30(&pos, &m->m_64);
                    VecCopyL30(&bk->m_30C, &pos);
                    bk->m_318 = 1;
                } else {
                    Vec30 e, d, t;

                    do {
                        VecCopyL30(&t, MatTrans30(m->m_34));
                    } while (0);
                    func_80099898(&d, &bk->m_30C, &t);
                    func_80099DCC__ret(&e, &d, 1);
                    VecCopyL30(&pos, &e);
                }
            } else {
                bk->m_318 = 0;
            }
            if (m->m_3F4) {
                Vec30 r, b, a, h;
                Vec30 *p110 = &c->m_110;
                Vec30 *p104 = &c->m_104;
                Vec30 *p128 = &c->m_128;

                SetVec30(&a, 0, 0, 0xC00);
                Apply30(&mat, &a, MatTrans30(&mat), &b);
                SetVec30(&h, 0, c->m_190, 0);
                func_80099898(&r, &b, &h);
                VecCopyL30(p110, &r);
                do {
                    func_800996D4(&b, 10, &dir);
                } while (0);
                func_800998D0__ret(&r, &pos, &b);
                VecCopyL30(p104, &r);
                p128->vx = p128->vy = p128->vz = 0;
                c->m_158 = 0;
                m->m_3F4 = 0;
                SetVec30(p110, 0, 0, 0);
                c->m_15C = 0;
                func_8006BB9C(&c->m_160, 0);
                o->m_438[i] = 1;
                if (!bk->m_44 && D_800D5F38 == 3 && (o->m_378->m_00 & 0xA8) && !D_800D49A4) {
                    c->m_104.vy += 0x1333;
                }
                if (D_800D5F40 == 8) {
                    if (D_800D5F38 == 10) {
                        c->m_104.vy += 0x1666;
                    } else {
                        c->m_104.vy += 0x999;
                    }
                }
                if (D_800D5F40 == 2) {
                    c->m_104.vy += 0x1999;
                }
            }
            do {
                f = 0;
            } while (0);
            {
                Vec30 *p110 = &c->m_110;
                Vec30 prev = *p110;
                Vec30 *p104 = &c->m_104;
                Vec30 fw;
                Vec30 t;
                Vec30 at;
                Vec30 *pF8;

                if (o->m_378->m_00 & 0xA8) {
                    f = !D_800D49A4;
                }
                k = 50;
                if (!turning) {
                } else if (speed <= 0x1000) {
                    k = -30;
                } else if (kind == 1) {
                    k = slope * 80 / 4096;
                    k = CLAMP30(k, -150, 200);
                } else if (kind != 0) {
                    k = slope * 160 / 4096;
                    k = CLAMP30(k, -100, 200);
                } else if (slope > 0) {
                    int lim;

                    k = slope * 24 / 4096;
                    lim = 300 - c->m_158 * 200 / 4096;
                    if (lim < k) {
                        k = lim;
                    }
                } else {
                    int lim;

                    k = slope / 512;
                    lim = -(c->m_158 * 300 / 4096 + 100);
                    if (k < lim) {
                        k = lim;
                    }
                }
                if (f) {
                    k /= 4;
                }
                c->m_158 += k;
                c->m_158 = CLAMP30(c->m_158, 0, 0x1000);
                d = c->m_158 - c->m_148.vz;
                fw = mb->m_11C;
                func_800996D4(&t, 8, &dir);
                func_800997D0(&fw, &t);
                fw.vy = 0;
                func_80098E9C(&fw);
                {
                    int a;
                    int q;
                    int v;

                    if (kind == 1) {
                        a = d + 0x1000;
                        q = 50;
                    } else if (kind == 2) {
                        a = d;
                        q = 30;
                    } else if (kind == 3) {
                        a = d;
                        q = 30;
                    } else {
                        a = d + 0x1000;
                        q = 60;
                    }
                    v = abs(m->m_110) / q;
                    if (v > 0x1000) {
                        v = 0x1000;
                    }
                    a = a * v / 4096;
                    v = 0x1400;
                    if (kind == 3) {
                        v = 0x400;
                    }
                    {
                        Vec30 u;

                        func_800996D4(&u, a + v, &fw);
                        func_8009975C(&t, &u, 0x1000);
                    }
                }
                if (f) {
                    t.vy += c->m_190 * 2 / 3;
                } else if (kind == 3) {
                    t.vy += c->m_190 * 3 / 4;
                } else {
                    t.vy += c->m_190;
                }
                if (m->m_F0) {
                    int w = (m->m_F0 << 12) / 1000;
                    Vec30 p2, p1, p4, p3;

                    func_800996D4(&p1, w, p110);
                    func_8009975C(&p2, &p1, 0x1000);
                    func_800996D4(&p3, 0x1000 - w, &t);
                    func_8009975C(&p4, &p3, 0x1000);
                    func_80099898(&at, &p2, &p4);
                    VecCopyL30(p110, &at);
                } else {
                    VecCopyL30(p110, &t);
                }
                func_800998D0__ret(&t, &pos, p104);
                if (kind == 0) {
                    if (t.vy > 0) {
                        t.vy = 0;
                    }
                } else if (kind == 3) {
                    if ((o->m_378->m_00 & 0xA8) && !D_800D49A4) {
                        if (t.vy > 0) {
                            t.vy = t.vy * 3 / 4;
                        }
                    } else if (t.vy > 0) {
                        t.vy = t.vy * 15 / 16;
                    }
                } else if ((o->m_378->m_00 & 0xA8) && !D_800D49A4) {
                    if (t.vy > 0 || !turning) {
                        t.vy = t.vy * 3 / 4;
                    }
                } else if (t.vy > 0) {
                    t.vy = t.vy * 31 / 32;
                }
                if (t.vy < -16000) {
                    t.vy = t.vy * 63 / 64;
                }
                func_80098F94(&t, 12);
                if (kind) {
                    Vec30 a, b;

                    func_800996D4(&a, 0x4650, &t);
                    func_8009975C(&b, &a, 0x1000);
                    func_800998D0__ret(&at, &pos, &b);
                    VecCopyL30(p104, &at);
                } else {
                    Vec30 a, b;

                    func_800996D4(&a, 0x88B8, &t);
                    func_8009975C(&b, &a, 0x1000);
                    func_800998D0__ret(&at, &pos, &b);
                    VecCopyL30(p104, &at);
                }
                {
                    Vec30 a;

                    func_800996D4(&a, d, &t);
                    func_8009975C(&at, &a, 0x1000);
                    VecCopyL30(&t, &at);
                }
                func_800998D0__ret(&at, &pos, &t);
                pF8 = &c->m_F8;
                VecCopyL30(pF8, &at);
                c->m_F8.vy += 0x333;
                if (bk->m_189) {
                    func_8009975C(&at, &prev, 2);
                    VecCopyL30(p110, &at);
                }
                func_80099898(&at, &pos, p110);
                c->m_F8.vy += c->m_190;
                if (c->m_144 || c->m_160.m_00) {
                    Vec30 dv;
                    MATRIX rm;
                    SVECTOR ang;
                    Vec30 eye;
                    Vec30 o1;
                    Vec30 o3;
                    Vec30 o2;

                    func_800998D0__ret(&dv, pF8, &pos);
                    SetSv30(&ang, 0, c->m_144 + c->m_160.m_00, 0);
                    func_8004FE58(&rm, &ang.vx);
                    rm.t[0] = rm.t[1] = rm.t[2] = 0;
                    Apply30(&rm, &dv, MatTrans30(&rm), &o1);
                    func_80099898(&eye, &pos, &o1);
                    func_800998D0__ret(&o1, &pos, &at);
                    do {
                        Apply30(&rm, &o1, MatTrans30(&rm), &o2);
                    } while (0);
                    func_800998D0__ret(&o3, &pos, &o2);
                    VecCopyL30(&at, &o3);
                    VecCopyL30(pF8, &eye);
                }
                VecCopyL30(&c->m_11C, &at);
                if (bk->m_189) {
                    VecCopyL30(&at, &bk->m_278);
                }
                if (kind != 3) {
                    Vec30 *p128 = &c->m_128;

                    if (bk->m_189) {
                        func_8004FE38(&D_800CB2F0, c, bk->m_2C4);
                        p128->vx = p128->vy = p128->vz = 0;
                    } else {
                        Vec30 e;

                        func_800997D0(p104, p128);
                        e = c->m_F8;
                        if (func_8004FE38(&D_800CB2F0, c, bk->m_30->m_220)) {
                            Vec30 dd, r, q, p;

                            func_800998D0__ret(&dd, pF8, &e);
                            dd.vx = CLAMP30(dd.vx, -0x800, 0x800);
                            dd.vy = CLAMP30(dd.vy, -0x800, 0x800);
                            dd.vz = CLAMP30(dd.vz, -0x800, 0x800);
                            func_800996D4(&p, 15, p128);
                            func_80099898(&q, &p, &dd);
                            func_8009975C(&r, &q, 16);
                            VecCopyL30(p128, &r);
                        } else {
                            Vec30 r, p;

                            func_800996D4(&p, 15, p128);
                            func_8009975C(&r, &p, 16);
                            VecCopyL30(p128, &r);
                        }
                        func_800997D0(p104, p128);
                    }
                }
                func_80078458(c, &at);
            }
        }
        c->m_148.vz = -o->m_3F8[i];
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_30", func_8004D734);
#endif

#ifdef NON_MATCHING
// Written in the shape of chunk_29's func_8004D068 (both turns in one inline, the eye through
// Apply30), its calls in the original's order. Left (179 off, 111 aligned): the frame and its
// slots (the original's is 0x10 bigger: it spills the race to its argument slot and the
// bike's matrix's address to 0x100, and shares the vectors' slots differently) and the
// registers that follow.
// in turned about y by the camera's first angle into o1, then about x by
// the second into out, the translations carried along
static inline void Turn2_30(Cam30 *p, MATRIX *in, MATRIX *o1, MATRIX *out) {
    MATRIX r1;
    SVECTOR s1;
    MATRIX r2;
    SVECTOR s2;

    SetSv30(&s1, 0, p->m_144, 0);
    func_8004FE58(&r1, &s1.vx);
    r1.t[0] = r1.t[1] = r1.t[2] = 0;
    func_80098674(in, &r1, o1);
    func_8009887C(r1.t, o1->t);
    func_800997D0(MatTrans30(o1), MatTrans30(in));
    SetSv30(&s2, p->m_140, 0, 0);
    func_8004FE58(&r2, &s2.vx);
    r2.t[0] = r2.t[1] = r2.t[2] = 0;
    func_80098674(o1, &r2, out);
    func_8009887C(r2.t, out->t);
    func_800997D0(MatTrans30(out), MatTrans30(o1));
}

/* The camera that follows a bike from behind: the bike's matrix turned by
 * the camera's two angles, the eye from its offset, eased towards it and
 * kept at its distance, then aimed above the bike. */
int func_80099D48__ret(Vec30 *v, int k) __asm__("func_80099D48");
void func_8004E99C(Own30 *o, int i) {
    int k = o->m_470[i];
    Body30 *m = 0;
    Bike30 *b = Bike30At(o->m_378, o->m_378->m_1E24[k]);

    if (b && (b->m_00 & 0x7E) == 0x42) {
        m = b->m_30;
    }
    if (m) {
        Cam30 *p = o->m_43C[i];
        MATRIX r;
        Vec30 *pos;
        Vec30 *old;

        {
            MATRIX t;

            func_80098354(&t, m->m_34);
            r = t;
        }
        {
            Vec30 bp, op, a;
            MATRIX out;

            bp = m->m_64;
            op = p->m_F8;
            pos = &bp;
            old = &op;
            {
                MATRIX o1;

                Turn2_30(p, &r, &o1, &out);
            }
            {
                Vec30 x, w, d, e;

                Apply30(&out, &p->m_148, MatTrans30(&out), &w);
                func_80099898(&x, &w, pos);
                VecCopyL30(&p->m_F8, &x);
                func_800998D0(&e, &p->m_F8, old);
                func_8009975C(&d, &e, p->m_188);
                func_800996D4(&w, p->m_18C, &d);
                func_80099898(&x, old, &w);
                VecCopyL30(&p->m_F8, &x);
                func_800998D0(&x, &p->m_F8, pos);
                func_80098E9C(&x);
                func_8009964C(&x, -p->m_148.vz);
                func_80099D48__ret(&x, 12);
                p->m_F8.vx = pos->vx + x.vx;
                p->m_F8.vz = pos->vz + x.vz;
            }
            {
                MATRIX t2;
                Vec30 c, up, h, f;

                func_80098354(&t2, &r);
                do {
                    SetVec30(&up, 0, 0, 0x2000);
                } while (0);
                Apply30(&t2, &up, MatTrans30(&t2), &c);
                // In a do (the sweep's; 116 to 111 aligned)
                do {
                    a = c;
                } while (0);
                SetVec30(&h, 0, p->m_190, 0);
                func_80099898(&up, pos, &h);
                do {
                    func_80099898(&c, &up, &a);
                } while (0);
                {
                    Vec30 l = c;

                    func_800998D0(&f, &l, &p->m_11C);
                    func_800996D4(&h, 2, &f);
                    func_8009975C(&up, &h, 3);
                    func_80099898(&c, &p->m_11C, &up);
                    l = c;
                    VecCopyL30(&p->m_11C, &c);
                    func_80078458(p, &l);
                }
            }
        }
        p->m_140 = o->m_400[i];
        p->m_144 = o->m_408[i];
        p->m_148.vz = -o->m_3F8[i];
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_30", func_8004E99C);
#endif

// A turn about z by an angle (4.12), from the sine table
static inline void RotZ30(MATRIX *m, int a) {
    int c = D_800BF3A0[a & 0xFFF][1];
    int s = D_800BF3A0[a & 0xFFF][0];

    m->m[2][2] = 0x1000;
    m->m[2][0] = 0;
    m->m[0][2] = 0;
    m->m[2][1] = 0;
    m->m[1][2] = 0;
    m->m[1][1] = c;
    m->m[0][0] = c;
    m->m[0][1] = -s;
    m->m[1][0] = s;
}

// A turn about y by an angle (4.12), from the sine table
static inline void RotY30(MATRIX *m, int a) {
    int c = D_800BF3A0[a & 0xFFF][1];
    int s = D_800BF3A0[a & 0xFFF][0];

    m->m[1][1] = 0x1000;
    m->m[1][0] = 0;
    m->m[0][1] = 0;
    m->m[2][1] = 0;
    m->m[1][2] = 0;
    m->m[0][2] = s;
    m->m[2][2] = c;
    m->m[0][0] = c;
    m->m[2][0] = -s;
}

static inline void SetAng30(SVECTOR *a, int y) {
    a->vx = 0;
    a->vz = 0;
    a->vy = y;
}

static inline void Move30(Cam30 *c, MATRIX *out, MATRIX *r) {
    func_8009887C(c->m_00.t, out->t);
    func_800997D0((Vec30 *)out->t, (Vec30 *)r->t);
}

void func_8004EE10(Own30 *o, int i) {
    int k = o->m_470[i];
    Body30 *m = 0;
    Bike30 *b = Bike30At(o->m_378, o->m_378->m_1E24[k]);

    if (b && (b->m_00 & 0x7E) == 0x42) {
        m = b->m_30;
    }
    if (m) {
        Path30 *p = o->m_45C;

        if (p) {
            union {
                Vec30 v;
                SVECTOR a;
            } u;
            MATRIX r, out;
            Cam30 *c = o->m_43C[i];
            int lo = p->m_6C;
            int span = p->m_6A - lo;
            int y, sn, cs, f;

            u.v = p->m_0C;
            VecCopyL30(&c->m_F8, &u.v);
            SetAng30(&u.a, p->m_68);
            RotY30(&c->m_00, u.a.vy);
            if (!span) {
                y = p->m_74;
            } else {
                y = (p->m_74 - p->m_72) * (u.a.vy - lo) / span + p->m_72;
            }
            RotZ30(&r, y);
            func_80098674(&r, &c->m_00, &out);
            Move30(c, &out, &r);
            c->m_00 = out;
            f = p->m_6E;
            if (f < 100) {
                f = 100;
            }
            func_8001D23C(&D_800CA7D8, D_800CA934, f, 0x800, 0);
            func_8001D23C(&o->m_49C[0], D_800CA934, f, 0x800, 0);
        }
    }
}

// The fog set on the world and the racer's view
static inline void Fog30(Own30 *o, int i, int far, int fog) {
    func_8001D23C(&D_800CA7D8, far, fog, 0x800, 0);
    func_8001D23C(&o->m_49C[i], far, fog, 0x800, 0);
}

#ifdef NON_MATCHING
// The switch and its calls are the original's; left: the speed's three vectors. The original puts the last one lowest in the frame (0x18) and recomputes its address, reusing far's and fog's registers for the time and the first vector; declared last here it is kept in a saved register, and declared first the cases' delay slots fill differently (58 off).
void func_8004F0C4(Own30 *o, int i) {
    Cam30 *c = o->m_43C[i];
    int mode = o->m_430[i];

    o->m_488[i].m_on = func_8004C9D0(o, i);
    if (o->m_488[i].m_on) {
        int far, fog;

        VecCopyL30(&c->m_E0, &c->m_F8);
        fog = (o->m_378->m_10->m_51C[func_80078FC4(D_800CBC94, o->m_18)->m_58] << 12) / 360;
        far = D_800CA934;
    again:
        switch (o->m_430[i]) {
        case 1:
            if (o->m_35C) {
                break;
            }
            Fog30(o, i, far, fog);
            func_8004D734(o, i);
            break;
        case 7:
            if (o->m_35C) {
                break;
            }
            {
                Bike30 *b = Bike30At(o->m_378, o->m_470[i]);

                func_8003425C(b->m_31C, b, c);
            }
            break;
        case 8:
            if (o->m_35C) {
                break;
            }
            Fog30(o, i, far, fog);
            func_8004D560(o, i);
            break;
        case 5:
            if (o->m_35C) {
                break;
            }
            if (!func_8004CB5C(o, i)) {
                goto again;
            }
            break;
        case 3:
            if (!o->m_464[i]) {
                break;
            }
            Fog30(o, i, far, fog);
            func_8004CD5C(o, i);
            break;
        case 4:
            Fog30(o, i, far, fog);
            func_8004CEFC(o, i);
            break;
        case 0:
            Fog30(o, i, far, fog);
            func_8004D068(o, i);
            break;
        case 9:
            Fog30(o, i, far, fog);
            func_8004D300(o, i);
            break;
        case 2:
            if (o->m_35C) {
                break;
            }
            Fog30(o, i, far, fog);
            func_8004E99C(o, i);
            break;
        case 6:
            Fog30(o, i, far, fog);
            func_8004EE10(o, i);
            break;
        }
        {
            Vec30 a, b, d;
            int t = D_800D6130;
            int len;

            func_800998D0(&a, &c->m_F8, &c->m_E0);
            func_80099718(&b, &a, t >> 6);
            func_80099DCC(&d, &b, 6);
            len = func_8009931C(&d);
            if (o->m_438[i] || mode != o->m_430[i] || len > 0xC8000) {
                VecCopyL30(&c->m_E0, &c->m_F8);
                if (o->m_438[i] > 0) {
                    o->m_438[i]--;
                }
            } else {
                VecCopyL30(&c->m_EC, &d);
            }
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_30", func_8004F0C4);
#endif
