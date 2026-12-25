#include "common.h"
#include "psyq.h"
#include "mulshift.h"

/* A rider's view (three matrices, what it looks at) and a map read from
 * run-length rows, cached in the scratchpad
 * (docs/matching/issue-18-langimg-chunk17.md). */

extern "C" {
// Two words copied together
struct Pair17 {
    int m_00, m_04;
};

// Eight words copied together
struct Eight17 {
    int m_00[8];
};

struct Vec17 {
    long vx, vy, vz;
};

// What the view follows (chunk_41's object)
struct Bike17 {
    u8 m_00[0x34];
    MATRIX *m_34; // its matrix
    u8 m_38[0x2C];
    Vec17 m_64;   // its position
    SVECTOR m_70; // its angles
    u8 m_78[0xB4];
    s8 m_12C;
    u8 m_12D[3];
    short m_130;
    u8 m_132[0x16];
    s8 m_148;
    s8 m_149;
    s8 m_14A;
    u8 m_14B[0xF];
    short m_15A;
    u8 m_15C[0x188];
    int m_2E4;
    int m_2E8;
};

// A camera: its matrix and its position (chunk_30's Cam30)
struct Cam17 {
    MATRIX m_00;
    u8 m_20[0xD8];
    Vec17 m_F8;
};

struct Rider17 {
    u8 m_00[8];
    u16 m_08;
    u8 m_0A[0x26];
    Bike17 *m_30;
};

struct Kind17 {
    u8 m_00[0xA];
    short m_kind;
    u8 m_0C[0x10];
    short m_shift;
    short m_1E;
};
// The rider's three matrices
struct Mats17 {
    u8 m_00[0x190];
    MATRIX *m_190;
    u8 m_194[0xFC];
    MATRIX *m_290;
    u8 m_294[0xFC];
    MATRIX *m_390;
};
// The animation at the view's 0x40, drawn through a pointer to member
struct Anim17 {
    int m_00;
    Kind17 *m_model;
    u8 m_08[0x1F];
    u8 m_clutAdd;
    int m_color;
    void (Anim17::*m_draw)(MATRIX *m); // how it is drawn

    void Draw(MATRIX *m) __asm__("AnimDrawKind1Lit");
};
typedef void (Anim17::*Draw17)(MATRIX *m);
// A pointer to member's three parts
struct Pmf17 {
    short m_delta;
    short m_index;
    void *m_pfn;
};
// What is drawn from (its matrix at 0x60)
struct Eye17 {
    u8 m_00[0x60];
    MATRIX m_60;
};
struct Spr17 {
    int m_00;
    int m_04;
    u8 m_08[0xC];
    MATRIX *m_14;
};

// Something to look at (0x1C bytes)
struct Target17 {
    int m_00[7];
};

// The view
struct View17 {
    int m_00; // on
    int m_04, m_08;
    int m_0C;
    short m_10;
    u8 m_12[6];
    Vec17 m_18;
    Vec17 m_24;
    u8 m_30[0xC];
    short m_3C;
    u8 m_3E[2];
    int m_40; // an animation's (chunk_62's Anim62) first word
    Kind17 *m_animModel;
    Mats17 *m_animChans;
    u8 m_4C[0x14];
    u8 m_60[7];
    u8 m_animClutAdd;
    int m_animColor; // its colour
    Draw17 m_animDraw;
    int m_74;
    Target17 m_78[5]; // what it can look at
    Target17 m_104;   // between the two below
    Target17 *m_120;  // what it looked at
    Target17 *m_124;  // what it looks at
    int m_128;        // 0x1000 once there
    int m_12C;
    int m_130;
    MATRIX m_134[3];
    SVECTOR m_194;
    struct Num17 *m_19C; // three digits
    void *m_1A0;
    void *m_1A4;
    void *m_1A8;
};
// A digit's display (16 bytes)
struct Num17 {
    u8 m_00[0x10];
};
struct Hud17 {
    u8 m_00[0x90];
    char m_90[8];
};
struct Racer17 {
    u8 m_00[0x30];
    Bike17 *m_30;
    u8 m_34[0x534];
};
struct Run17 {
    u8 m_00[8];
    int m_08; // the race's kind
    u8 m_0C[0x2DC];
    Racer17 m_2E8[5];
};
struct Game17 {
    u8 m_00[0x378];
    Run17 *m_378;
    u8 m_37C[0xF4];
    s8 m_470[2];
};
struct Quat17 {
    short x, y, z, w;
};
extern Hud17 *D_800C89F4;
extern Game17 *D_800C5E14;
extern int D_800C4D78;
extern int D_800D49A8;
extern int D_800D6100;
void func_8006139C(void *a, int f);
int func_8006CA84(int id, int a);
Quat17 *func_80098968(Quat17 *d, Vec17 *v, int a);
void func_80098BD8(Quat17 *q, MATRIX *m);
void PoseBlend(Target17 *d, unsigned int f, void *a, void *b);
void AnimSetPose(void *o, void *a);
void func_80033E4C(View17 *v, Rider17 *r);

// A map's rows: each a run-length list, or (negative) empty
struct Rle17 {
    u16 m_00; // a row's length
    u8 m_02[2];
    short *m_04; // each row's offset
    u8 *m_08;    // the runs
};

// A map, one of a list: its range of positions
struct Map17 {
    Map17 *m_00; // the previous
    Map17 *m_04; // the next
    int m_08;    // 8: cells of 8 units, else of 16
    short m_0C;  // from
    short m_0E;  // to
    Rle17 m_10;
};

// Two lists of maps, one current
struct Maps17 {
    int m_00;
    Map17 *m_04[2]; // where each list is
    int m_0C[2];    // and at what position
    int m_14;
};

extern Draw17 gAnimDrawByKind[]; // how each kind is drawn
void func_80097E4C(void *a, int x, int y, int z);
int func_80063450(Bike17 *b);
void func_80036964(void *o);
void func_80035518(void *o, int a);
void func_80035904(void *o);
void func_8003674C(void *o);

void func_80033D1C(void *a, SVECTOR *v);
void func_80033D4C(View17 *v, Rider17 *r);
void func_80034190(short *a, short *b, short *c);
void func_8003491C(View17 *v, Rider17 *r);
void func_800349C0(View17 *v, Target17 *t);
void func_80034A08(void *a, SVECTOR *v);
int func_80034A38(Map17 *m, short *pos);
void func_80034AC0(Maps17 *m, int i);
int func_80034C0C(Maps17 *m, short *pos);
void func_80034C4C(Rle17 *r, int row, u8 *out);
void func_80034D14(void *o, int a);
void func_800354D0(View17 *v, Eight17 *out);
void func_80034AC8(Maps17 *m, int v);
void func_8003425C(View17 *v, Rider17 *r, Cam17 *c);
void func_8003442C(View17 *v, Rider17 *r, Eye17 *e);
int func_80063A30(Bike17 *b);
void func_800995C4(long *v, int len);
void AnimPoseMatrices(void *a, MATRIX *m);
void func_8007F000(Spr17 *o);
void AnimDrawKind1Lit(void);
extern Spr17 D_800CBCA0;
extern int D_800CBCA0_0 __asm__("D_800CBCA0"); // its first two words, stored directly
extern int D_800CBCA4;
extern int D_800CC2A8;
void func_80097F68(MATRIX *m, SVECTOR *r);
MATRIX *func_80098178(MATRIX *d, MATRIX *s);
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out); // a product
void func_8009887C(long *in, long *out);
void func_80098768(MATRIX *m, Vec17 *v, Vec17 *out);
Vec17 *func_800997D0(Vec17 *v, Vec17 *a);
}

static inline void VecCopyL17(Vec17 *d, Vec17 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// What owns the bike (chunk_09's BikeOwner)
struct Owner17 {
    u8 m_00[0x187];
    s8 m_187;
};
// The bike's motor (chunk_09's Motor)
struct Motor17 {
    u8 m_00[0x26];
    short m_26; // the lowest engine speed
    u8 m_28[0xEA];
    short m_112;
};
// A frame's motion (chunk_09's Motion)
struct Motion17 {
    int m_00;
    Vec17 m_04;
    int m_10, m_14, m_18;
};
// The bike, as chunk_09 has it (include/langimg/bike.h's Bike)
struct Cycle17 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x1C];
    Owner17 *m_54;
    s8 m_58; // the motor's kind
    u8 m_59[0xB];
    Vec17 m_64; // its position
    short m_70, m_72, m_74;
    u8 m_76[2];
    Vec17 m_78;
    u8 m_84[0x18];
    Vec17 m_9C;
    u8 m_A8[0xC];
    Vec17 m_B4;
    u8 m_C0[0x10];
    int m_D0;
    u8 m_D4[0x10];
    int m_E4, m_E8;
    u8 m_EC[0xC];
    int m_F8;
    u8 m_FC[0xC];
    int m_108, m_10C, m_110;
    u8 m_114[4];
    int m_118;
    Vec17 m_11C;
    int m_128;
    s8 m_12C;
    u8 m_12D;
    short m_12E;
    short m_130;
    short m_132;
    int m_134;
    Vec17 m_138;
    u8 m_144[0x14];
    s8 m_158;
    u8 m_159[0xDB];
    Vec17 m_234;
    Vec17 m_240;
    u8 m_24C[0x20];
    MATRIX m_26C;
    u8 m_28C[2];
    short m_28E;
    u8 m_290[8];
    short m_298;
    u8 m_29A[2];
    int m_29C;
    Vec17 m_2A0;
    u8 m_2AC[0x10];
    short m_2BC;
    u8 m_2BE[0x72];
    Vec17 m_330;
    Vec17 m_33C;
    u8 m_348[0x4C];
    int m_394;
    u8 m_398[4];
    int m_39C;
    u8 m_3A0[0x10];
    int m_3B0;
    u8 m_3B4[0x10];
    Vec17 m_3C4;
    u8 m_3D0[0x26];
    s8 m_3F6;
    u8 m_3F7[3];
    short m_gear;
    int m_3FC;
    u8 m_400[0x44];
    int m_444;
    u8 m_448[0x28];
    int m_470;
    u8 m_474[0x12C];
    Motor17 *m_5A0;
    u8 m_5A4[0x28];
    Motion17 *m_5CC;
};
extern "C" {
void func_800334B0(Cycle17 *b);
void func_800631A4(Cycle17 *b);
void func_80063398(Cycle17 *b);
Vec17 *func_80099D48(Vec17 *v, int shift);
int func_8002E684(Cycle17 *b, void *m);
int func_800B6318(void);
void func_80033720(Cycle17 *b);
}

static inline void SetT17(MATRIX *m, Vec17 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void SetSV17(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// 2 pi is subtracted as sp * 2 in the first loop's body: the loop's own block doesn't know
// sp, so the product is hoisted, then folded to 0x6486 in a register (subu), and the angle
// is reloaded at the loop's top. The factor's three products are written out, reading
// b->m_470 in each (an inline taking it as k swapped the copy's registers).
// The bike's state for the frame: its position and speeds from the frame's motion, its
// gear and engine speed, its angles wrapped to +-pi, and its model's matrix.
void func_80033720(Cycle17 *b) {
    Vec17 *pos;
    int i;
    int n;
    int s;
    int pi;
    int sp;
    SVECTOR r;
    SVECTOR *rp;

    func_800334B0(b);
    pos = &b->m_64;
    VecCopyL17(&b->m_78, pos);
    func_800631A4(b);
    b->m_E8 += b->m_298;
    VecCopyL17(pos, &b->m_5CC->m_04);
    func_80099D48(pos, 5);
    VecCopyL17(&b->m_11C, &b->m_2A0);
    func_80099D48(&b->m_11C, 5);
    VecCopyL17(&b->m_9C, &b->m_240);
    func_80099D48(&b->m_9C, 5);
    VecCopyL17(&b->m_B4, &b->m_234);
    func_80099D48(&b->m_B4, 5);
    if (!b->m_54->m_187) {
        b->m_10C = b->m_29C;
        b->m_110 = func_8002E684(b, 0);
        if (b->m_470 != 0x1000) {
            b->m_10C = MULSHIFT(b->m_10C, b->m_470, 12);
            b->m_110 = MULSHIFT(b->m_110, b->m_470, 12);
            b->m_E4 = MULSHIFT(b->m_E4, b->m_470, 12);
        }
    }
    {
        int f = b->m_5CC->m_14 != 0;

        if (b->m_5CC->m_18) {
            f |= 2;
        }
        b->m_158 = f;
    }
    if (!b->m_58) {
        VecCopyL17(&b->m_138, &b->m_330);
    } else {
        VecCopyL17(&b->m_138, &b->m_33C);
    }
    func_80099D48(&b->m_138, 14);
    if (b->m_58 == 3) {
        b->m_12C = 2;
    } else {
        b->m_12C = b->m_gear + 1;
        if (b->m_3F6 && !b->m_28E) {
            b->m_12C = 0;
        }
    }
    {
        Motor17 *m = b->m_5A0;
        int x = b->m_2BC;
        int cur = b->m_12E;
        int lo = m->m_26;

        s = cur + ((x - lo) << 12) / (cur + (0x1000 - lo));
        if (s == cur) {
            s += func_800B6318() * 122 >> 15;
        }
    }
    b->m_132 = s;
    b->m_130 = (b->m_130 + s) / 2;
    if (b->m_58 != 1 && b->m_158 == 3) {
        b->m_134 = b->m_110;
    } else {
        b->m_134 = b->m_10C;
    }
    if (b->m_5A0->m_112) {
        b->m_134 = b->m_134 * (b->m_5A0->m_112 + 1) / (b->m_118 * 36 / 40960);
    }
    b->m_D0 = b->m_3FC;
    b->m_108 = 1;
    b->m_74 = ((b->m_39C + b->m_444) << 12) / 25736;
    b->m_70 = (b->m_3B0 << 12) / 25736;
    b->m_128 = ((b->m_234.vy - b->m_3C4.vy) >> 5) * 1000 / b->m_298;
    i = 0;
    pi = 0x3243F;
    if (b->m_394 > pi) {
        int t = pi * 2;

        while (b->m_394 > pi && i < 100) {
            b->m_394 -= t;
            i++;
        }
    }
    if (b->m_394 < -pi) {
        int t = pi * 2;

        while (b->m_394 < -pi && i < 200) {
            b->m_394 += t;
            i++;
        }
    }
    b->m_72 = (((b->m_394 >> 4) + b->m_F8) << 12) / 25736;
    n = 0;
    sp = 0x3243;
    if (b->m_72 > sp) {
        while (b->m_72 > sp && n < 100) {
            b->m_72 -= sp * 2;
            n++;
        }
    }
    if (b->m_72 < -sp) {
        int t = sp * 2;

        while (b->m_72 < -sp && n < 200) {
            b->m_72 += t;
            n++;
        }
    }
    rp = &r;
    SetSV17(rp, b->m_70, b->m_72, -b->m_74);
    func_80097F68(&b->m_26C, rp);
    *b->m_34 = b->m_26C;
    SetT17(b->m_34, &b->m_64);
    func_80063398(b);
}

void func_80033D1C(void *a, SVECTOR *v) {
    func_80097E4C(a, v->vx, v->vy, v->vz);
}

static inline void func_80033D4C_one(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][2] = 0;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][2] = 0;
    m->m[1][0] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][1] = 0;
    m->m[2][0] = 0;
}

void func_80033D4C(View17 *v, Rider17 *r) {
    if (v->m_00) {
        v->m_animDraw = gAnimDrawByKind[v->m_animModel->m_kind];
        func_8003491C(v, r);
        func_80033D4C_one(&v->m_134[0]);
        func_80033D4C_one(&v->m_134[1]);
        func_80033D4C_one(&v->m_134[2]);
    }
}

// The run's racer k, or 0
static inline Racer17 *Racer17At(Run17 *r, int k) {
    Racer17 *b = 0;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    return b;
}

void func_80033E4C(View17 *v, Rider17 *r) {
    int i = 0;

    if (v->m_00) {
        s8 *str = (s8 *)D_800C89F4->m_90;
        Bike17 *b = r->m_30;
        int k;
        Racer17 *me;
        Bike17 *m;
        int kind, c, beep;

        k = strlen((char *)str);
        for (; i < 3; i++) {
            k--;
            func_8006139C(&v->m_19C[i], k >= 0 ? str[k] - '0' : 0);
        }
        func_8006139C(v->m_1A8, D_800D49A8 == 0);
        me = Racer17At(D_800C5E14->m_378, D_800C5E14->m_470[0]);
        m = me->m_30;
        func_8006139C(v->m_1A0, m->m_2E4 * 10 / 4097);
        c = (D_800C4D78 + 1) & 7;
        D_800C4D78 = c;
        k = m->m_2E8 && !(c < 3);
        beep = 0;
        if (m->m_2E8) {
            beep = c == 0;
        }
        if (beep) {
            func_8006CA84(0x44, 0x7F);
        }
        func_8006139C(v->m_1A4, k);
        {
            Quat17 q, q2;

            v->m_3C = (v->m_3C + func_80063450(b)) >> 1;
            func_80098968(&q, &v->m_18, v->m_3C);
            func_80098BD8(&q, &v->m_134[0]);
            func_80098968(&q2, &v->m_24, (b->m_130 * v->m_10) << 4 >> 16);
            func_80098BD8(&q2, &v->m_134[1]);
        }
        kind = me->m_30->m_12C;
        if (b->m_14A) {
            func_800349C0(v, &v->m_78[2]);
            v->m_12C = 0;
        } else if (!v->m_12C) {
            if (kind != v->m_130) {
                v->m_130 = kind;
                if (kind) {
                    v->m_12C = 3;
                }
            } else {
                if (b->m_149) {
                    func_800349C0(v, &v->m_78[1]);
                } else {
                    func_800349C0(v, &v->m_78[0]);
                }
            }
        }
        v->m_128 += 40000 / D_800D6100;
        if (v->m_128 > 0x1000) {
            v->m_128 = 0x1000;
        }
        switch (v->m_12C) {
        case 1:
        case 3:
            func_800349C0(v, &v->m_78[3]);
            break;
        case 2:
            func_800349C0(v, &v->m_78[4]);
            break;
        }
        if (v->m_128 == 0x1000) {
            AnimSetPose(&v->m_40, v->m_124);
        } else {
            PoseBlend(&v->m_104, v->m_128, v->m_120, v->m_124);
            AnimSetPose(&v->m_40, &v->m_104);
        }
    }
}

void func_80034190(short *a, short *b, short *c) {
    int t;

    a[0] >>= 1;
    a[2] >>= 1;
    if (a[2] > 400) {
        a[2] = 400;
    }
    if (a[2] < -400) {
        a[2] = -400;
    }
    b[0] = a[0];
    b[1] = a[1];
    b[2] = a[2] = -a[2];
    a[2] = a[2] * 7 / 8;
    t = *c;
    t = (t * 2 + a[0]) / 3;
    *c = a[0] = t;
}

// A matrix turned about x by ang, times the transpose of r1, into out
static inline void func_8003425C_turn(int ang, MATRIX *r1, MATRIX *m2, MATRIX *out) {
    SVECTOR s;
    MATRIX m3;

    s.vy = 0;
    s.vz = 0;
    s.vx = ang;
    func_80034A08(m2, &s);
    m2->t[0] = m2->t[1] = m2->t[2] = 0;
    func_80098178(&m3, r1);
    func_80098674(m2, &m3, out);
    func_8009887C(m3.t, out->t);
}

// The camera's offset turned by a matrix, moved by t and added to its position
static inline void func_8003425C_offset(View17 *v, MATRIX *out, Vec17 *t, Vec17 *pos) {
    Vec17 res, w;

    w.vx = 0;
    w.vy = v->m_04;
    w.vz = v->m_08;
    func_80098768(out, &w, &res);
    func_800997D0(&res, t);
    func_800997D0(pos, &res);
}

// A matrix's translation as a vector
static inline Vec17 *MatTrans17(MATRIX *m) {
    return (Vec17 *)m->t;
}

void func_8003425C(View17 *v, Rider17 *r, Cam17 *c) {
    if (v->m_00) {
        Bike17 *b = r->m_30;
        SVECTOR a;
        MATRIX r1, out;

        a = b->m_70;
        func_80034190(&a.vx, &v->m_194.vx, &b->m_15A);
        func_80097F68(&r1, &a);
        {
            MATRIX m2;

            func_8003425C_turn(v->m_0C, &r1, &m2, &out);
            func_800997D0(MatTrans17(&out), MatTrans17(&m2));
        }
        c->m_00 = out;
        c->m_00.t[0] = c->m_00.t[1] = c->m_00.t[2] = 0;
        VecCopyL17(&c->m_F8, &b->m_64);
        func_80097F68(&out, &v->m_194);
        out.t[0] = out.t[1] = out.t[2] = 0;
        func_8003425C_offset(v, &out, MatTrans17(&out), &c->m_F8);
    }
}

/* The rider drawn: its three matrices set, its matrix from the bike's
 * turned by the view's angles, seen from e, its colour by the race, and
 * drawn by the kind's pointer to member at half size. */
#ifdef NON_MATCHING
// Written in full, the pointer-to-member call through the kind's table (gAnimDrawByKind[1] set to &Anim17::Draw) in the original's shape; left: the saved registers (the view's animation at 0x40 lives in its own register and is copied for the call), u16 0x8 read as lhu where GCC narrows it to lbu, the position's copy and the matrix's scaling read through pointers (225 off). Group 2o: the scaling's nine elements each read into a short local and stored shifted, which gives the original's lh/lhu-and-sign-extend mix (226 to 195 by position, 117 aligned). The original keeps &r1 and &out in $s0 and out.t in $s1 across the calls, reads r1.t and m6.t through pointers for d, and makes a copy of the animation pointer ($s0) for the pmf call; written so, v and a swap registers ($s2/$s3) and it is worse (153 to 193 aligned). Group 1al (117 to 42 aligned): d's difference written as chunk_40's BikeDraw writes the same code (VecSub40: both translations through pointers, all six read, then subtracted), the bike's translation read once into three locals stored to p and r1.t, &out as po across the calls, the table's and the call's animation pointer a second expression of &v->m_40 (so a keeps $s3 and its copy goes to $s0), and the colour a switch with case 7 first. Left: u16 0x8 as lbu, the scaling's schedule, two registers around the sprite's call.
// A matrix element times 4, read into a short first
#define SHL2_17(f) \
    { \
        short x_ = (f); \
\
        (f) = x_ << 2; \
    }
void func_8003442C(View17 *v, Rider17 *r, Eye17 *e) {
    if (v->m_00) {
        Anim17 *a = (Anim17 *)&v->m_40;
        MATRIX out, r1;
        Vec17 p;
        MATRIX m6;
        Vec17 d;
        MATRIX id;
        int c;

        *v->m_animChans->m_190 = v->m_134[0];
        *v->m_animChans->m_290 = v->m_134[1];
        *v->m_animChans->m_390 = v->m_134[2];
        a->m_clutAdd = r->m_08 & 7;
        r1 = *r->m_30->m_34;
        func_80097F68(&r1, &v->m_194);
        {
            MATRIX *po = &out;

            {
                MATRIX *sm = r->m_30->m_34;
                long x = sm->t[0], y = sm->t[1], z = sm->t[2];

                p.vx = x;
                p.vy = y;
                p.vz = z;
                r1.t[0] = x;
                r1.t[1] = y;
                r1.t[2] = z;
            }
            m6 = e->m_60;
            func_80098674(&m6, &r1, po);
            // chunk_40's VecSub40, the same code in BikeDraw
            {
                Vec17 *mt = (Vec17 *)r1.t, *et = (Vec17 *)m6.t;
                long ax = mt->vx, ay = mt->vy, az = mt->vz;
                long bx = et->vx, by = et->vy, bz = et->vz;
                ax -= bx;
                ay -= by;
                az -= bz;
                d.vx = ax;
                d.vy = ay;
                d.vz = az;
            }
            func_8009887C(&d.vx, po->t);
            SHL2_17(po->m[0][0]);
            SHL2_17(po->m[0][1]);
            SHL2_17(po->m[0][2]);
            SHL2_17(po->m[1][0]);
            SHL2_17(po->m[1][1]);
            SHL2_17(po->m[1][2]);
            SHL2_17(po->m[2][0]);
            SHL2_17(po->m[2][1]);
            SHL2_17(po->m[2][2]);
        }
        func_800995C4(out.t, 0x4000);
        func_80033D4C_one(&id);
        AnimPoseMatrices(a, &id);
        if ((unsigned int)(D_800C5E14->m_378->m_08 - 5) < 2) {
            int k = func_80063A30(r->m_30) & 7;

            switch (k) {
            case 7:
                c = 0x6A797E;
                break;
            case 6:
                c = 0x346A7C;
                break;
            default:
                goto grey;
            }
        } else {
        grey:
            c = 0x808080;
        }
        v->m_animColor = c;
        do {
            gAnimDrawByKind[1] = &Anim17::Draw;
        } while (0);
        // The animation again, not a: the copy the original makes in $s0
        Anim17 *an = (Anim17 *)&v->m_40;
        v->m_animDraw = gAnimDrawByKind[an->m_model->m_kind];
        D_800CBCA0_0 = 0x9E;
        D_800CBCA4 = D_800CC2A8;
        D_800CBCA0.m_14 = &r1;
        func_8007F000(&D_800CBCA0);
        v->m_animModel->m_1E >>= 2;
        v->m_animModel->m_shift += 2;
        (an->*an->m_draw)(&out);
        v->m_animModel->m_1E <<= 2;
        v->m_animModel->m_shift -= 2;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_17", func_8003442C);
#endif

/* What the view looks at, from its bike's state. */
void func_8003491C(View17 *v, Rider17 *r) {
    if (v->m_00) {
        Bike17 *b = r->m_30;
        int one;

        v->m_3C = func_80063450(b);
        one = 0x1000;
        v->m_128 = one;
        v->m_12C = 0;
        v->m_130 = r->m_30->m_12C;
        if (b->m_14A) {
            v->m_124 = &v->m_78[2];
        } else {
            int z = !b->m_149;

            v->m_124 = z ? &v->m_78[0] : &v->m_78[1];
            v->m_128 = one;
        }
    }
}

void func_800349C0(View17 *v, Target17 *t) {
    if (v->m_128 == 0x1000) {
        if (v->m_124 != t) {
            v->m_120 = v->m_124;
            v->m_124 = t;
            v->m_128 = 0;
        }
        if (v->m_12C) {
            v->m_12C--;
        }
    }
}

void func_80034A08(void *a, SVECTOR *v) {
    func_80097E4C(a, v->vx, v->vy, v->vz);
}

/* A map's cell at a position; its row is unpacked into the scratchpad
 * (its number at 0x1F800000, the cells from 0x1F800004). */
int func_80034A38(Map17 *m, short *pos) {
    int sh = 4;
    u8 *cells;
    int x;
    int y;

    if (m->m_08 == 8) {
        sh = 3;
    }
    cells = (u8 *)0x1F800004;
    x = pos[0] >> sh;
    y = pos[1] >> sh;
    if (cells[-4] != y) {
        func_80034C4C(&m->m_10, y, (u8 *)0x1F800004);
        *(u8 *)0x1F800000 = y;
    }
    return cells[x];
}

void func_80034AC0(Maps17 *m, int i) {
    m->m_14 = i;
}

/* The current list moved to the map whose range holds a position. */
void func_80034AC8(Maps17 *m, int v) {
    m->m_0C[m->m_14] = v;
    if (m->m_00 && m->m_04[m->m_14]) {
        while (m->m_04[m->m_14]->m_0E < v) {
            Map17 *n = m->m_04[m->m_14]->m_04;

            if (!n) {
                m->m_04[m->m_14]->m_0E = v;
                break;
            }
            m->m_04[m->m_14] = n;
        }
        while (v < m->m_04[m->m_14]->m_0C) {
            Map17 *n = m->m_04[m->m_14]->m_00;

            if (!n) {
                m->m_04[m->m_14]->m_0C = v;
                return;
            }
            m->m_04[m->m_14] = n;
        }
    }
}

int func_80034C0C(Maps17 *m, short *pos) {
    Map17 *c = m->m_04[m->m_14];

    if (c) {
        return func_80034A38(c, pos);
    }
    return 1;
}

/* A row unpacked: runs of 0 or 0xFF, or all 0. */
void func_80034C4C(Rle17 *r, int row, u8 *out) {
    int k = r->m_04[row];

    if (k < 0) {
        unsigned int w = r->m_00 >> 4;
        unsigned int n = r->m_00 & 0xF;

        while (w) {
            w--;
            ((int *)out)[0] = 0;
            ((int *)out)[1] = 0;
            ((int *)out)[2] = 0;
            ((int *)out)[3] = 0;
            out += 16;
        }
        while (n) {
            *out++ = 0;
            n--;
        }
    } else {
        u8 *p = r->m_08 + k;

        k = *p++;

        do {
            int c = *p++;
            int len = c & 0x7F;
            int v = (c << 24) >> 31;

            do {
                *out++ = v;
            } while (--len);
        } while (--k);
    }
}

void func_80034D14(void *o, int a) {
    func_80036964(o);
    func_80035518(o, a);
    func_80035904(o);
    func_8003674C(o);
}

// A shape's point (chunk_18's Pt18, 0x54 bytes)
struct Pt17 {
    int m_00; // touches
    Vec17 m_04;
    Vec17 m_10; // placed
    u8 m_1C[0x14];
    int m_30;
    Pair17 m_34; // its ground
    Vec17 m_3C;
    u8 m_48[0xC];
};
struct Chan17 {
    u8 m_00[0xC];
    MATRIX *m_0C;
    u8 m_10[0x26];
    u16 m_36;
};
struct Anim17b {
    u8 m_00[0x100];
    Chan17 m_100;
};
struct Gear17 {
    u8 m_00[0x1C];
    short m_1C;
};
struct Slot17 {
    u8 m_00[4];
    Gear17 *m_04;
    Anim17b *m_08;
    u8 m_0C[0x28];
    u8 m_34;
};
struct Body17 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x2C];
    Vec17 m_64;
    SVECTOR m_70;
};
struct Pose17 {
    u8 m_00[0x10];
    SVECTOR m_10;
};
// The bike the shape is of
struct Owner17b {
    u8 m_00[0x30];
    Body17 *m_30;
    u8 m_34[0x2F4];
    Slot17 m_328;
    u8 m_360[0x20];
    Pose17 *m_380;
    u8 m_384[0x40];
    int m_3C4;
    u8 m_3C8[0x16];
    s8 m_3DE;
    u8 m_3DF;
    int *m_3E0;
};
// A shape placed by its matrix (chunk_18's Shape18)
struct Shape17 {
    Pt17 *m_00;
    s8 m_04; // how many points
    u8 m_05;
    u8 m_06, m_07;
    SVECTOR m_08;
    SVECTOR m_10;
    Vec17 m_18;
    Vec17 m_24;
    SVECTOR m_30;
    Vec17 m_38;
    Vec17 m_44;
    Vec17 m_50;
    int m_5C;
    MATRIX m_60;
    MATRIX m_80;
    u8 m_A0[0x20];
    u8 m_C0, m_C1, m_C2, m_C3;
    int m_C4;
    Vec17 m_C8;
    Vec17 m_D4;
    int m_E0;
    int m_E4;
    Vec17 m_E8;
    MATRIX m_F4;
    MATRIX m_114;
    Pair17 m_134;
    Vec17 m_13C;
    u8 m_148[0xC];
    Owner17b *m_154;
    Pair17 *m_158;
    u8 m_15C[0xC];
    int m_168;
    s8 m_16C;
    u8 m_16D, m_16E, m_16F;
    u8 m_170, m_171, m_172, m_173;
};
extern "C" {
extern s8 D_800C75F4[];
extern int D_800D60FC;
void func_80098354(MATRIX *m, MATRIX *s);
Vec17 *func_80099DA0(Vec17 *d, Vec17 *s, int k);
int func_8009923C(Vec17 *v);
MATRIX *func_80097D08(MATRIX *m, Vec17 *a, Vec17 *b);
SVECTOR *func_800984A0(MATRIX *m, SVECTOR *r);
void TrackStart(void *s, int a, int t, int b);
void func_80034D60(Shape17 *o, int unused, Pair17 *ground, int touch, Owner17b *bike, SVECTOR *rot);
}

static inline void VecZero17(Vec17 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void VecFromS17(Vec17 *d, SVECTOR *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void ZeroT17(MATRIX *m) {
    m->t[0] = 0;
    m->t[1] = 0;
    m->t[2] = 0;
}

static inline void GetT17(Vec17 *d, MATRIX *m) {
    int x = m->t[0];
    int y = m->t[1];
    int z = m->t[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// m applied to v, plus its translation
static inline void Apply17(Vec17 *out, MATRIX *m, Vec17 *v) {
    func_80098768(m, v, out);
    func_800997D0(out, (Vec17 *)m->t);
}

// The angles of m relative to n
static inline void Rel17(SVECTOR *out, MATRIX *a, MATRIX *b, MATRIX *m, MATRIX *n) {
    func_80098178(b, m);
    func_80098674(b, n, a);
    func_8009887C(n->t, a->t);
    func_800997D0((Vec17 *)a->t, (Vec17 *)b->t);
    func_800984A0(a, out);
}

static inline void Flag17(Chan17 *c) {
    c->m_36 |= 0x1000;
}

static inline void Identity17(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->t[0] = 0;
    m->m[0][2] = 0;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->t[1] = 0;
    m->m[1][2] = 0;
    m->m[1][0] = 0;
    m->m[2][2] = 0x1000;
    m->t[2] = 0;
    m->m[2][1] = 0;
    m->m[2][0] = 0;
}

// The shape set up on its bike: placed at the bike's matrix, its points with it
void func_80034D60(Shape17 *o, int unused, Pair17 *ground, int touch, Owner17b *bike,
                   SVECTOR *rot) {
    int i;

    o->m_168 = 0;
    o->m_158 = ground;
    o->m_154 = bike;
    VecCopyL17(&o->m_24, &bike->m_30->m_64);
    o->m_30 = o->m_154->m_30->m_70;
    o->m_60 = *o->m_154->m_30->m_34;
    o->m_C0 = 0;
    o->m_5C = o->m_60.t[1];
    VecCopyL17(&o->m_D4, &o->m_50);
    o->m_50.vy = 0;
    o->m_08 = *rot;
    if (o->m_16C == 3) {
        o->m_08.vx = 0x66;
        o->m_08.vz = -0x12E;
    } else {
        o->m_08.vx = -0x66;
        o->m_08.vz = 0x66;
    }
    o->m_06 = 0;
    {
        Vec17 t;

        func_80098768(&o->m_60, &o->m_18, &t);
        func_800997D0(&t, (Vec17 *)o->m_60.t);
        VecCopyL17(&o->m_44, &t);
        o->m_C1 = touch;
        for (i = 0; i < o->m_04; i++) {
            Pt17 *p = &o->m_00[i];

            func_80098768(&o->m_60, &p->m_04, &t);
            func_800997D0(&t, (Vec17 *)o->m_60.t);
            VecCopyL17(&p->m_10, &t);
            if (touch && (p->m_30 & 1)) {
                p->m_00 = 1;
            } else {
                p->m_00 = 0;
            }
            p->m_34.m_00 = ground->m_00;
            p->m_34.m_04 = ground->m_04;
            VecCopyL17(&p->m_3C, &p->m_10);
        }
    }
    {
        Slot17 *s = &o->m_154->m_328;

        s->m_08->m_100.m_0C = &o->m_F4;
        Flag17(&s->m_08->m_100);
        s->m_34 = 1;
    }
    Identity17(&o->m_F4);
    {
        int sign;
        int x, y;
        {
            Vec17 r, d, v;
            VecFromS17(&v, &bike->m_380->m_10);
            func_80099DA0(&d, &v, 12 - o->m_154->m_328.m_04->m_1C);
            sign = 0x1000;
            VecCopyL17(&r, &d);
            func_80098768(&o->m_60, &r, &o->m_E8);
            func_800997D0(&o->m_E8, (Vec17 *)o->m_60.t);
        }
        y = func_8009923C(&o->m_D4);
        if (y & 1) {
            sign = -0x1000;
        }
        y >>= 1;
        x = y * 0x8CC / 4096;
        y = y * 0xCCC / 4096;
        {
            MATRIX m;

            func_80098354(&m, &o->m_60);
            if (o->m_16C == 2) {
                x >>= 1;
                y >>= 1;
            } else if (o->m_16C == 3) {
                x = 0x5000;
                y = 0x4000;
                o->m_E8.vy += 0x400;
            } else if ((u8)(o->m_16C - 4) < 2) {
                MATRIX n, l;
                Vec17 z;
                MATRIX *pl = &l;
                MATRIX *pn = &n;

                x >>= 4;
                z.vx = 0;
                z.vy = 0;
                z.vz = 0;
                func_80097D08(pl, &z, &o->m_D4);
                func_80098354(pn, pl);
                m = n;
                o->m_08.vx = 0;
                o->m_08.vz = 0;
            }
            {
                Vec17 w, v;

                ZeroT17(&m);
                v.vx = sign;
                v.vy = x;
                v.vz = y;
                Apply17(&w, &m, &v);
                VecCopyL17(&o->m_D4, &w);
            }
            if (bike->m_3DE) {
                o->m_C4 = D_800C75F4[o->m_16C];
                TrackStart(bike->m_360, bike->m_3E0[o->m_C4], D_800D60FC, o->m_154->m_3C4);
            }
            {
                MATRIX m;

                func_80098354(&m, &o->m_60);
                o->m_80 = m;
            }
            {
                SVECTOR r;
                MATRIX a, b;
                SVECTOR q;

                Rel17(&q, &a, &b, &o->m_80, &o->m_60);
                r = q;
                o->m_10 = r;
            }
            {
                Vec17 t;

                GetT17(&t, &o->m_60);
                VecCopyL17(&o->m_13C, &t);
            }
            o->m_134.m_00 = ground->m_00;
            o->m_134.m_04 = ground->m_04;
            o->m_114 = o->m_60;
            o->m_C2 = 0;
            o->m_C3 = 0;
            o->m_16D = 0;
            o->m_16F = 0;
            o->m_170 = 0;
            o->m_171 = 0;
            o->m_173 = 0;
            o->m_E4 = func_8009923C(&o->m_D4);
            VecZero17(&o->m_38);
            o->m_07 = 0;
            o->m_172 = o->m_173;
            VecCopyL17(&o->m_C8, &o->m_D4);
            o->m_E0 = o->m_E4;
        }
    }
}

void func_800354D0(View17 *v, Eight17 *out) {
    *out = *(Eight17 *)v->m_60;
}
