#include "common.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/race.h"
#include "langimg/mr3.h"
#include "langimg/vtable.h"
#include "match.h"
#include "psyq.h"
#include "langimg/timer.h"
#include "langimg/font.h"
#include "gte.h"
#include "langimg/motor.h"
#include "langimg/display.h"
#include "langimg/bike.h"
#include "langimg/hud.h"
#include "langimg/rumble.h"

/* The game's code built with GCC 2.91.66: a bike's model and its motion, the class derived from
 * chunk_41's (docs/source_files.md). One original file: chunk_41's tail (from the constructor,
 * 0x80064340), the old chunk_42 and chunk_43 and chunk_44's head, to this file's copy of
 * MatRotationSV (an inline, written at the end of the file; chunk_41 ends with its own). Its
 * data is the class's vtable (0x800C7684), its .sbss race.h's words (0x800CB428-0x800CB478).
 * The parts declared the class and the functions they share each their own way: the later
 * declarations are second names (asm labels). */

// race.h's globals (chunk_41, chunk_42 and chunk_43 read them)
int D_800CB428, D_800CB42C, D_800CB430, D_800CB434, D_800CB438, D_800CB43C, D_800CB440;
int D_800CB444, D_800CB448, D_800CB44C, D_800CB450, D_800CB454, D_800CB458, D_800CB45C;
int D_800CB460, D_800CB464, D_800CB468, D_800CB46C, D_800CB470, D_800CB474;

void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)

/* Was chunk_41's tail: an object on chunk_41's class (docs/matching/issue-42-langimg-chunk41.md) */

extern "C" {
struct Kind41 {
    u8 m_00[4];
    s8 m_04;
};
struct SVec41 {
    short x;
    short y;
    short z;
    short pad;
};
// A state: its kind, a value, two vectors
struct St41 {
    Kind41 *m_00;
    int m_04;
    Vector3 m_08;
    Vector3 m_14;
};
struct Obj41 {
    u8 m_00[0x50];
    void *m_50;      // the vtable
    RaceEntry *m_54; // its entry
    u8 m_58;
    s8 m_59;
    u8 m_5A;
    u8 m_5B[6];
    u8 m_61;
    u8 m_62[2];
    int m_64[3];
    short m_70[3]; // the angles
    u8 m_76[2];
    Vector3 m_78;
    u8 m_84[0x48];
    int m_CC;
    int m_D0; // an angle, in 2pi * 4096ths
    u8 m_D4[0x38];
    int m_10C;
    u8 m_110[8];
    int m_118; // the top speed
    u8 m_11C[0x18];
    int m_134;
    u8 m_138[0x15];
    s8 m_14D;
    u8 m_14E[0xA];
    u8 m_158;
    u8 m_159[3];
    u32 m_15C; // up to 16
    int m_160; // two bits shifted in each time
    Vector3 m_164;
    int m_170;
    Vector3 m_174;
    Vector3 m_180;
    Vector3 m_18C;
    int m_198;
    Vector3 m_19C;
    Vector3 m_1A8;
    RaceEntry *m_1B4; // the next entry on the track
    RaceEntry *m_1B8; // the one before
    u8 m_1BC[0x38];
    int m_1F4; // the section
    int m_1F8; // and the point
    int m_1FC; // the next section
    int m_200; // and point
    u8 m_204[0xC];
    int m_210; // the lane
    u8 m_214[0xC];
    St41 *m_220;
    St41 *m_224;
    St41 *m_228;
    St41 *m_22C;
    St41 *m_230;
    u8 m_234[0x38];
    Vector3 m_26C;
    int m_278;
    Vector3 m_27C;
    u8 m_288[0x4];
    int m_28C;
    u8 m_290[0x4];
    int m_294;
    int m_298; // the angles, as ints
    int m_29C;
    int m_2A0;
    struct MATRIX m_2A4;
    struct MATRIX m_2C4;
    Vector3 m_2E4;
    Vector3 m_2F0;
    Vector3 m_2FC;
    int m_308;
    Vector3 m_30C;
    Vector3 m_318;
    int m_324;
    Vector3 m_328;
    int m_334;
    int m_338, m_33C, m_340, m_344, m_348, m_34C, m_350, m_354, m_358;
    short m_35C;
    short m_35E;
    u8 m_360[0xC];
    int m_36C, m_370, m_374;
    u8 m_378[0x4];
    int m_37C, m_380, m_384;
    u8 m_388[0x68];
    int m_3F0;
    int m_3F4, m_3F8, m_3FC, m_400;
    Vector3 m_404;
    int m_410;
    u8 m_414[0xC];
    int m_420, m_424, m_428, m_42C;
    u8 m_430[0x4];
    int m_434, m_438, m_43C, m_440, m_444, m_448, m_44C;
    int m_450; // its index
    int m_454, m_458;
    int m_45C, m_460, m_464, m_468;
    int m_46C, m_470, m_474, m_478;
    int m_47C, m_480, m_484, m_488;
    int m_48C;
    int m_490;
    int m_494;
    int m_498;
};
extern int D_800C7684; // a vtable
void func_80062EEC_41(Obj41 *o, int f) __asm__("func_80062EEC");
int func_80063428(Obj41 *o);
void func_80063434(Obj41 *o, int v);
int func_8006343C(Obj41 *o);
void func_80063448(Obj41 *o, int v);
int func_80063450(Obj41 *o);
void func_8006347C(Obj41 *o, Vector3 v);
int func_80063A04(Obj41 *o);
int func_80063A30(Obj41 *o);
int func_80063A5C(Obj41 *o);
void func_800643BC(Obj41 *o, int f);
void func_80063848(Obj41 *d, Obj41 *s);
// this file's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming"), at its end
void MatRotationSV_44_41(MATRIX *m, SVec41 *a) __asm__("MatRotationSV_44");
void func_800643E4(Obj41 *o);
struct Mode41 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// An entry's bike and its mode, as chunk_41 reads them (race.h's RaceEntry::m_bike is the
// bike's base, RaceEntryX, and m_2C is untyped)
#define BIKE41(e) ((Obj41 *)(e)->m_bike)
#define MODE41(e) ((Mode41 *)(e)->m_2C)
// A motor's values (0x34 bytes)
struct Mot41 {
    int m_00, m_04, m_08, m_0C, m_10, m_14, m_18, m_1C, m_20, m_24, m_28, m_2C, m_30;
};
void func_80063C60(Obj41 *o, int *p, u8 *q, int a, int k, Obj41 *other, int d);
void func_80063A68(Obj41 *o, CModuleMr3 *g);
extern int D_800D5F30;
extern int D_800D5F4C;
void func_80064AA0(Obj41 *o, CModuleMr3 *g, RaceEntry *b, int k);
Obj41 *
func_80062E40_41(Obj41 *o) __asm__("func_80062E40"); // the base's constructor, returning this
void func_800643E4(Obj41 *o);
void func_8006348C(Obj41 *o, int *a, int *b);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_41(void *o, short *v);
// The grid's cells (56 bytes each), found by position
struct Cel41 {
    u8 m_00[0x38];
};
struct Grid41 {
    u8 m_00[4];
    Cel41 *m_04;
};
int CollSurfaceFindFace_41(Grid41 *g, Vector3 *v, int a, int exact) __asm__("CollSurfaceFindFace");
void func_800634BC(Obj41 *o, Grid41 *g);
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void func_800650F8(Obj41 *o, int *out, Track *t);
void func_800642D0(Obj41 *o);
Obj41 *func_80064340(Obj41 *o);
int func_80065044(Obj41 *o, int i, int j, int k, int s, int max, Track *t);
}

// A vector copied with all three loads first (chunk_46's VecCopyL)
static inline void VecCopyL41(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// A turn about y alone, from r's heading made unit length (stored by columns)
static inline void Yaw41(MATRIX *m, MATRIX *r) {
    int a = r->m[0][2];
    int b = r->m[2][2];
    int l = MathSqrt(a * a + b * b);

    if (l) {
        l = 0x1000000 / l;
    }
    a = a * l >> 12;
    b = b * l >> 12;
    m->m[0][0] = b;
    m->m[1][0] = 0;
    m->m[2][0] = -a;
    m->m[0][1] = 0;
    m->m[1][1] = 0x1000;
    m->m[2][1] = 0;
    m->m[0][2] = a;
    m->m[1][2] = 0;
    m->m[2][2] = b;
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
}

static inline void SetV41(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The cell at p, or none
static inline Kind41 *Cell41At(Grid41 *g, Vector3 *p) {
    Kind41 *c = 0;
    int k = CollSurfaceFindFace_41(g, p, 0, 0);

    if (k != -1) {
        c = (Kind41 *)&g->m_04[k];
    }
    return c;
}

// A state given a new cell (the old one kept) and position
static inline void Push41(St41 *s, Kind41 *c, Vector3 *p) {
    Kind41 *old = s->m_00;

    s->m_00 = c;
    s->m_04 = (int)old;
    VecCopyL41(&s->m_08, p);
}

// A vector turned by m, and moved: one call each, so their address arguments are rebuilt
// at each call (func_800634BC)
static inline void Mul41(MATRIX *m, Vector3 *w, Vector3 *v) {
    VecRotate(m, w, v);
}

static inline void Add41(Vector3 *v, Vector3 *t) {
    VecAdd(v, t);
}

static inline void StCopy41(St41 *d, St41 *s) {
    d->m_00 = s->m_00;
    d->m_04 = s->m_04;
    VecCopyL41(&d->m_08, &s->m_08);
    VecCopyL41(&d->m_14, &s->m_14);
}

extern "C" {
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
}

// A vector copied field by field
static inline void VecCopy41(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

/* The constructor: the base's, the vtable, eight elements with empty constructors, its fields. */
Obj41 *func_80064340(Obj41 *o) {
    int *v;
    short *w;
    u8 *q;
    int j;

    func_80062E40_41(o);
    o->m_50 = &D_800C7684;
    q = (u8 *)o;
    j = 7;
    do {
        q += 4;
    } while (--j != -1);
    v = o->m_64;
    w = o->m_70;
    o->m_59 = 0;
    o->m_5A = 0;
    v[0] = 0;
    v[1] = 0;
    v[2] = 0;
    w[0] = 0;
    w[1] = 0;
    w[2] = 0;
    func_800643E4(o);
    D_800CB44C = 0;
    return o;
}

void func_800643BC(Obj41 *o, int f) {
    o->m_50 = &D_800C7684;
    func_80062EEC_41(o, f);
}

static inline void SetSVec41(SVec41 *v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void SetVec41(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// A matrix's translation set, all three loads first
static inline void SetTrans41(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

// A rotation matrix from three angles, its translation cleared
static inline void Rot41(MATRIX *m, SVec41 *a, int x, int y, int z) {
    SetSVec41(a, x, y, z);
    MatRotationSV_44_41(m, a);
    m->t[2] = 0;
    m->t[1] = 0;
    m->t[0] = 0;
}

// A matrix's translation
static inline Vector3 *MatTrans41(MATRIX *m) {
    return (Vector3 *)m->t;
}

static inline void Angles41(Obj41 *o) {
    MATRIX m1;
    MATRIX m2;
    MATRIX m3;
    SVec41 a;
    MATRIX m4;
    SVec41 b;
    MATRIX m5;
    SVec41 c;
    short *p = o->m_70;

    o->m_298 = p[0];
    o->m_29C = p[1];
    o->m_2A0 = p[2];
    Rot41(&m3, &a, 0, o->m_29C, 0);
    Rot41(&m4, &b, -o->m_298, 0, 0);
    MatMul(&m3, &m4, &m2);
    VecRotateGte((Vector3 *)m4.t, (Vector3 *)m2.t);
    VecAdd(MatTrans41(&m2), (Vector3 *)m3.t);
    Rot41(&m5, &c, 0, 0, -o->m_2A0);
    MatMul(&m2, &m5, &m1);
    VecRotateGte((Vector3 *)m5.t, (Vector3 *)m1.t);
    VecAdd((Vector3 *)m1.t, MatTrans41(&m2));
    o->m_2A4 = m1;
}

/* The matrix from the angles (y, then x, then z), the forward vector through it, the positions kept. */
void func_800643E4(Obj41 *o) {
    Angles41(o);
    {
        Vector3 out;
        Vector3 v;
        MATRIX *m = &o->m_2A4;
        Vector3 *po = &out;

        SetVec41(&v, 0, 0, 0x1000);
        VecRotate(m, &v, po);
        VecAdd(po, MatTrans41(&o->m_2A4));
        VecCopyL41(&o->m_2FC, po);
        VecCopyL41(&o->m_2E4, &o->m_2FC);
        m->t[2] = 0;
        m->t[1] = 0;
        m->t[0] = 0;
        SetTrans41(m, (Vector3 *)o->m_64);
        VecCopyL41(&o->m_26C, &o->m_78);
        VecCopyL41(&o->m_78, (Vector3 *)o->m_64);
    }
}

extern "C" {
void func_80062FB4(Obj41 *o);
void func_800671EC(Obj41 *o);
int CollPosMove_41(St41 *s, Vector3 *v) __asm__("CollPosMove");
int CollFaceHeight_41(Kind41 *k, Vector3 *v, int a) __asm__("CollFaceHeight");
void func_80064608(Obj41 *o, CModuleMr3 *g);
}

static inline void VecZero41(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// Zeroed last field first
static inline void VecZeroR41(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

static inline void Ident41(MATRIX *m) {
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

/* The model's reset: its motion state (chunk_42's func_800672F0's stores and more), its state on
 * the floor, its lane from the race's kind and its index. The -1 for 0x400 is stored last before
 * the matrices (the original sets it in $v1 above the stores through 0x318's address), and
 * CollPosMove_41 returns an int (0x220's reload after it in $v1). */
void func_80064608(Obj41 *o, CModuleMr3 *g) {
    MATRIX *m;

    func_80062FB4(o);
    func_800671EC(o);
    o->m_44C = 0;
    o->m_444 = 0;
    o->m_448 = 0;
    o->m_440 = 0x1000;
    o->m_454 = 0;
    o->m_458 = 0;
    o->m_278 = 0;
    VecCopyL41(&o->m_78, (Vector3 *)o->m_64);
    VecCopyL41(&o->m_26C, &o->m_78);
    o->m_2A0 = 0;
    o->m_29C = 0;
    o->m_298 = 0;
    VecZero41(&o->m_27C);
    VecZero41(&o->m_30C);
    VecZero41(&o->m_318);
    m = &o->m_2A4;
    o->m_338 = 0;
    o->m_344 = 0;
    o->m_348 = 0;
    o->m_354 = 0;
    o->m_350 = 0;
    o->m_34C = 0;
    o->m_358 = 0;
    o->m_35C = 0;
    o->m_35E = 0;
    o->m_294 = 0;
    o->m_28C = 0;
    o->m_370 = 0;
    o->m_3F4 = 0;
    o->m_3F8 = 0;
    o->m_3FC = 0;
    o->m_400 = -1;
    Ident41(m);
    m->t[0] = m->t[1] = m->t[2] = 0;
    VecZeroR41(&o->m_2E4);
    VecZeroR41(&o->m_2F0);
    VecZeroR41(&o->m_2FC);
    o->m_324 = 0;
    VecZeroR41(&o->m_328);
    o->m_340 = 0;
    o->m_33C = 0;
    o->m_374 = 0;
    o->m_410 = 0;
    SetV41(&o->m_404, 0xCDCDCDCD, 0xCDCDCDCD, 0xCDCDCDCD);
    o->m_420 = 0;
    o->m_424 = 0;
    Ident41(&o->m_2C4);
    D_800CB42C = 0;
    o->m_428 = 0;
    o->m_36C = 0;
    o->m_37C = 0;
    o->m_380 = 0;
    o->m_42C = 0;
    o->m_434 = 0;
    o->m_438 = o->m_478 * 1000;
    o->m_43C = o->m_47C * 1000;
    o->m_308 = 0;
    if (o->m_220) {
        Vector3 p;

        o->m_220->m_00 = 0;
        o->m_220->m_04 = 0;
        VecCopyL41(&o->m_220->m_08, (Vector3 *)o->m_64);
        p = *(Vector3 *)o->m_64;
        CollPosMove_41(o->m_220, &p);
        if (o->m_220->m_00) {
            o->m_64[1] = CollFaceHeight_41(o->m_220->m_00, &p, 0);
        }
    }
    o->m_490 = 6;
    o->m_384 = 1;
    if (g->m_3EC->m_14 && o->m_54) {
        if (o->m_3F0 == 3 || o->m_3F0 == 7 || o->m_3F0 == 8) {
            switch (g->m_3EC->m_14) {
            case 1:
                o->m_210 = 0;
                break;
            case 2:
                if (o->m_450 == 0 || o->m_450 == 2) {
                    o->m_210 = 1;
                } else {
                    o->m_210 = 0;
                }
                break;
            default:
                o->m_210 = (o->m_54->m_08 + 1) % g->m_3EC->m_14;
                break;
            }
        } else {
            switch (g->m_3EC->m_14) {
            case 1:
                o->m_210 = 0;
                break;
            case 2:
                if (o->m_450 == 1 || o->m_450 == 2) {
                    o->m_210 = 0;
                } else {
                    o->m_210 = 1;
                }
                break;
            case 4:
                switch (o->m_450) {
                case 0:
                    o->m_210 = 2;
                    break;
                case 1:
                    o->m_210 = 0;
                    break;
                case 2:
                    o->m_210 = 1;
                    break;
                case 3:
                    o->m_210 = 3;
                    break;
                }
                break;
            default:
                o->m_210 = o->m_54->m_08 % g->m_3EC->m_14;
                break;
            }
        }
    }
    VecZero41(&o->m_164);
    o->m_170 = 0;
    o->m_498 = 0;
    o->m_494 = 0;
    {
        int k = MODE41(o->m_54)->m_3EC;

        if (k > 0) {
            if (k < 5) {
                o->m_58 = 1;
            } else if (k < 7) {
                o->m_58 = 0;
            }
        }
    }
}

void func_80064AA0(Obj41 *o, CModuleMr3 *g, RaceEntry *b, int k) {
    int f, h, top;
    int v;

    if (MODE41(b)->m_3EC == 5) {
        o->m_334 = 700;
    } else {
        o->m_334 = 350;
    }
    switch (D_800D5F30) {
    case 0:
        f = g->m_3EC->m_174[0] + D_800D5F4C;
        break;
    case 1:
        f = g->m_3EC->m_174[1] + D_800D5F4C;
        break;
    default:
        f = g->m_3EC->m_174[2] + D_800D5F4C;
        break;
    }
    if (f < 0x199) {
        f = 0x199;
    }
    h = 0x2000 - f;
    o->m_45C = MULSHIFT(((Mot41 *)g->m_390)[k].m_0C, f, 12);
    o->m_460 = ((Mot41 *)g->m_390)[k].m_10;
    o->m_470 = MULSHIFT(((Mot41 *)g->m_390)[k].m_14, f, 12);
    o->m_46C = MULSHIFT(((Mot41 *)g->m_390)[k].m_08, f, 12);
    top = MULSHIFT(((Mot41 *)g->m_390)[k].m_00, f, 12);
    o->m_464 = top;
    o->m_468 = ((Mot41 *)g->m_390)[k].m_04;
    o->m_474 = ((Mot41 *)g->m_390)[k].m_18;
    o->m_478 = MULSHIFT(((Mot41 *)g->m_390)[k].m_1C, h, 12);
    o->m_47C = MULSHIFT(((Mot41 *)g->m_390)[k].m_20, h, 12);
    o->m_480 = MULSHIFT(((Mot41 *)g->m_390)[k].m_24, f, 12);
    o->m_484 = MULSHIFT(((Mot41 *)g->m_390)[k].m_28, f, 12);
    o->m_488 = MULSHIFT(((Mot41 *)g->m_390)[k].m_2C, f, 12);
    o->m_48C = ((Mot41 *)g->m_390)[k].m_30;
    o->m_118 = top;
    D_800CB450 = MULSHIFT(g->m_3EC->m_138, f, 12);
    D_800CB474 = MULSHIFT(g->m_3EC->m_13C, f, 12);
    D_800CB468 = g->m_3EC->m_groupCount;
    D_800CB430 = g->m_3EC->m_140;
    D_800CB438 = g->m_3EC->m_144;
    D_800CB45C = g->m_3EC->m_148;
    D_800CB460 = g->m_3EC->m_14C;
    D_800CB458 = MULSHIFT(g->m_3EC->m_150, h, 12);
    D_800CB448 = MULSHIFT(g->m_3EC->m_154, f, 12);
    D_800CB454 = g->m_3EC->m_158;
    D_800CB428 = g->m_3EC->m_15C;
    D_800CB43C = g->m_3EC->m_160;
    D_800CB434 = g->m_3EC->m_164;
    D_800CB444 = MULSHIFT(g->m_3EC->m_168, f, 12);
    D_800CB440 = MULSHIFT(g->m_3EC->m_16C, f, 12);
    D_800CB464 = MULSHIFT(g->m_3EC->m_170, f, 12);
    switch (MODE41(o->m_54)->m_3EC) {
    case 1:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 2:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 3:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 4:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 1;
        break;
    case 5:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 0;
        break;
    case 6:
        D_800CB46C = 1500;
        D_800CB470 = 800;
        D_800CB44C = 0;
        break;
    }
    {
        int r = g->m_race->m_10->m_state;

        o->m_450 = k;
        o->m_3F0 = r;
    }
}

int func_80065044(Obj41 *o, int i, int j, int k, int s, int max, Track *t) {
    int v = ((TrackLine *)((j << 5) + (u8 *)t->m_lists[i].m_lines[k]))->m_0E << 11;
    int b = o->m_468;
    int r;

    if (b < v) {
        v = (s * ((v - b) >> 2) >> 10) + b;
    }
    r = v;
    if (o->m_3F0 == 7) {
        r <<= 1;
    }
    if (o->m_494 & 1) {
        r >>= 1;
    }
    if (max < r) {
        r = max;
    }
    return r;
}

// A point of a section moved sideways to its lane
static inline void LanePt41(TrackGateList *r, int i, int k, Vector3 *out, Vector3 *d) {
    VecCopyL41(out, &r->m_gates[i].m_pos);
    d->vx = gSinCosTable[(r->m_gates[i].m_heading - 0x400) & 0xFFF][1];
    d->vy = 0;
    d->vz = gSinCosTable[(r->m_gates[i].m_heading - 0x400) & 0xFFF][0];
    VecMul(d, r->m_lines[k][i].m_offset << 9);
    VecShr(d, 12);
    VecAdd(out, d);
}

/* Two sections' lane points and their height difference over the distance. */
void func_800650F8(Obj41 *o, int *out, Track *t) {
    if (out) {
        int i = o->m_1F8;
        int h0 = t->m_lists[o->m_1F4].m_lines[o->m_210][i].m_0E << 11;
        int h1 = t->m_lists[o->m_1FC].m_lines[o->m_210][o->m_200].m_0E << 11;
        Vector3 p, q, d;
        int k;

        if (h0 == h1) {
            *out = 0;
            return;
        }
        LanePt41(&t->m_lists[o->m_1F4], i, o->m_210, &p, &d);
        LanePt41(&t->m_lists[o->m_1FC], o->m_200, o->m_210, &q, &d);
        k = (h1 - h0) * ((h0 + h1) >> 1);
        VecSubTo(&d, &q, &p);
        k /= VecLength(&d);
        *out = k;
        if (D_800CB448 < k) {
            *out = D_800CB448;
        }
    }
}

void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* Was chunk_42: more of a bike's model (docs/matching/issue-43-langimg-chunk42.md). */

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
int func_80065044_42(Model42 *o, int i, int j, int k, int s, int max,
                     Tab42 *t) __asm__("func_80065044");
void func_800650F8_42(Model42 *o, int *out, Tab42 *t) __asm__("func_800650F8");
void func_80068038(Model42 *m, int len);
// VecDivTo returns its destination, but this file's callers ignore it
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");

extern int D_800CB42C;

void func_800653F4(Model42 *m, int mask, Tab42 *t);
void func_800671EC_42(Model42 *m) __asm__("func_800671EC");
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

                    s1 = func_80065044_42(m, m->m_1F4, m->m_1F8, m->m_210, m->m_46C, m->m_464, t);
                    v = func_80065044_42(m, m->m_1FC, m->m_200, m->m_210, m->m_46C, m->m_464, t);
                    s1 += (v - s1) * m->m_1DC >> 12;
                }
                if (m->m_494 & 0x202) {
                    int v;

                    s2 = func_80065044_42(m, m->m_1F4, m->m_1F8, m->m_210, D_800CB474, D_800CB450,
                                          t);
                    v = func_80065044_42(m, m->m_1FC, m->m_200, m->m_210, D_800CB474, D_800CB450,
                                         t);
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

                    func_800650F8_42(m, &k, t);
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

// Next42 for the stop search, stepping from q, the copy of the point the loop carries (pinned
// to $a0, see the search). The section's address written as integers with the offset first:
// &secs[*s] through a pointer gives secs + s * 20 (addu $v0, $a2, $v0), the original's is
// s * 20 + secs (addu $v0, $v0, $a2), shared by the count's and the rejoin's loads
static inline void Next42q(TrackGateList *secs, int *s, int *pt, int q) {
    TrackGateList *e = (TrackGateList *)(*s * (int)sizeof(TrackGateList) + (int)secs);

    *pt = q + 1;
    if (*pt >= e->m_count) {
        *pt = 0;
        if (*s) {
            *pt = e->m_rejoin;
            *s = 0;
        }
    }
}

// The first gate's copy into a: its x stored on &a (off $sp, as the original's sw $v1, 0x10($sp))
// and y and z through pa (its reload copied into $t2). Through VecCopyL42(pa, ...) all three
// went through pa, reloaded twice; written out in place (not an inline) the address is the gate
// pointer's, in other registers
static inline void VecCopyA42(Vector3 *a, Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    a->vx = x;
    d->vy = y;
    d->vz = z;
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

// Matched over groups D31-D44b (docs/matching/issue-43-langimg-chunk42.md): the steps through
// the Next42 inlines; the stop search as an if and a do-while, its point copy pinned (above); r1's
// and r2's flags read once before mode 2's tests and its bound worked on in place; big declared
// after pf (its spill slot, 0x84, goes by pseudo number); the copy of the first gate into d on &d;
// sn = s and pn = pt after &secs[s] is taken (else CSE makes sn the head and PRE shares s << 2);
// sn's offset read before s's in the lane's height; VecShr in each arm of p164's block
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
                VecCopyA42(&a, pa, &t->m_lists[m->m_1F4].m_gates[m->m_1F8].m_pos);
                VecSubToV(pd, pa, &b);
                VecLength(pd);
                secs = t->m_lists;
                Next42(secs, &s, &pt);
                if (m->m_3F0 == 2) {
                    Next42(secs, &s, &pt);
                    Next42(secs, &s, &pt);
                }
                if (m->m_3FC) {
                    // The point's copy carried round the loop, set before the first test and
                    // at the bottom (the original's addu $a0, $s3 in both branches' slots, and
                    // addiu $s3, $a0, 1 in the step). Pinned: as a pseudo, GCSE's copy propagation saw q == pt on both edges into the loop
                    // and stepped pt in place; OPAQUE instead keeps the copy out of the slots
                    register int q asm("$4") = pt;

                    if (!(secs[s].m_lines[lane][pt].m_0F & 0x80)) {
                        do {
                            Next42q(t->m_lists, &s, &pt, q);
                            q = pt;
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
                        func_800671EC_42(m);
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

void func_800671EC_42(Model42 *m) {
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

/* Was chunk_43: the model's motion (docs/matching/issue-44-langimg-chunk43.md). */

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
void func_800643E4_43(Model43 *m) __asm__("func_800643E4");
void CobjetSetRotationXYZ_43(Model43 *m, SVECTOR *r, Vector3 *v) __asm__("CobjetSetRotationXYZ");
void func_80063848_43(Model43 *d, Model43 *s) __asm__("func_80063848");
void func_80064608_43(Model43 *m, int a) __asm__("func_80064608");
void func_80067650(Model43 *d, Model43 *s, int a);
void func_800630D8(Model43 *m);

void func_80067230_43(Model43 *m, Vector3 *v, int a) __asm__("func_80067230");

extern int D_800CB434, D_800CB43C;
extern int D_800CB42C, D_800CB430, D_800CB438, D_800CB440, D_800CB444, D_800CB458, D_800CB45C,
    D_800CB460;
void func_800681A4(Model43 *m, RaceEntry *b, void *o, Hold43 *h, Track *c);
int abs(int x);
void func_80068900(Model43 *m, Track *c);

void func_800673CC(Model43 *m);
void func_8006741C(Model43 *m, Vector3 n);
void func_800673DC(Model43 *m);
void func_80068038_43(Model43 *m, int len) __asm__("func_80068038");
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
    func_800643E4_43(m);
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
    func_80067230_43(m, &m->m_27C, 0);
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
    CobjetSetRotationXYZ_43(d, &d->m_70, &d->m_64);
    func_80063848_43(d, s);
    func_80064608_43(d, a);
    func_800643E4_43(d);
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

void func_80068038_43(Model43 *m, int len) {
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
int CollSurfaceFindFace_43(Grid43 *g, Vector3 *v, Slot43 *a,
                           int exact) __asm__("CollSurfaceFindFace");
int CollFaceHeight_43(Cel43 *c, Vector3 *v, Vector3 *n) __asm__(
    "CollFaceHeight"); // the floor's height there, its normal in n
int CollPosMove_43(St43 *s, Vector3 *v) __asm__("CollPosMove");
void func_80096E28(void *e, Vector3 *out, int shift);
// this file's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming"), at its end
void MatRotationSV_44_43(MATRIX *m, SVECTOR *a) __asm__("MatRotationSV_44");
void func_80068B60(Model43 *m, Grid43 *g, Own43 *o);
// VecAddTo as a void function (D88): declared returning its pointer, the call sets $v0, which
// keeps x, w's first copy's pointer out of $v0 in local alloc (the original's $v0)
void VecAddTo43(Vector3 *d, Vector3 *a, Vector3 *b) asm("VecAddTo");
}

// Matched in group D88 from D80c's 52 aligned; the shapes each pass found are in docs/matching
// (issue-44-langimg-chunk43.md, groups D14 to D88).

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
    MatRotationSV_44_43(r, e);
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
            k = CollSurfaceFindFace_43(g, &v, m->m_220->m_00, 0);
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
                int y = CollFaceHeight_43(c, &v, &m->m_328);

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
            // height map's pointer
            kind = m->m_220->m_00->m_04;
            h = o->m_C64;
            p = h->m_00[h->m_20[kind & 7] & 7];
            // pos set before the branch (D88): CSE folds vx's read into 0x64($s1), but vz's stays
            // through pos (in another block, combine can't fold it), the original's $s2, set in
            // the bnez's slot
            Vector3 *pos = &m->m_64;
            if (!p) {
                d = 0;
            } else {
                do {
                    // x first, then z + x: the sum takes z's register, as the original's (D88)
                    int x = (pos->vx >> 9) & 0x3F;
                    int z = (pos->vz >> 3) & 0xFC0;

                    d = (p[z + x] - 0x80) << 2;
                } while (0);
            }
            m->m_64.vy += d;
        }
        if (m->m_220) {
            Vector3 n, p;
            int k;

            VecCopyL43(&p, &m->m_64);
            k = CollPosMove_43(m->m_220, &p);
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
            // The first wheel's cell, set at the turn's end (D80c, D88): live across x, w's block,
            // it ranks under the copy and the wheel's other pseudos and takes the original's $s3,
            // which moves w, v, g, the 1 and 0x1000 to the original's $s4-$fp
            Cel43 *cell;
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

                    // Each angle read before its vector's stores (D88): sched1 then has it, and the
                    // rotation's &r, ahead of the m_44C block's and the zeros' stores (the original's)
                    {
                        int y = m->m_29C;

                        e1.vx = 0;
                        e1.vy = y;
                        e1.vz = 0;
                    }
                    TRot43(&r, &e1);
                    // t[2] stored first, as the original's (D88)
                    r.t[0] = r.t[1] = r.t[2] = 0;
                    {
                        int x = m->m_298;

                        e2.vx = x;
                    }
                    e2.vy = 0;
                    e2.vz = 0;
                    TRot43(&t, &e2);
                    t.t[0] = t.t[1] = t.t[2] = 0;
                    MulR43(&r, &t, &q);
                    AddT43(MatT43(&q), &r);
                    {
                        int z = m->m_2A0;

                        e3.vx = 0;
                        e3.vy = 0;
                        e3.vz = -z;
                    }
                    TRot43(&s, &e3);
                    s.t[0] = s.t[1] = s.t[2] = 0;
                    MulR43(&q, &s, &f);
                    // f.t through the accessor at both of its VecAdds, no variable (D80c): loop.c
                    // hoists and matches the two (the original's 0x3C spilled at 0xF8, its pseudo
                    // made after q.t's, so its slot is after q.t's 0xF4), and the VecRotateGte's
                    // f.t before them stays fresh
                    // The first wheel's cell = 0 here, kept there by an empty asm (D88): sched1 would
                    // sink it past x, w's last use of &m_64 ($s2), and the cell would take $s2; the
                    // original's is in VecAdd's delay slot, in $s3
                    cell = 0;
                    VecAdd(MatT43(&f), MatT43(&q));
                    DELAY_SLOT_BARRIER();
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
                    // Both copies load x, y, z before their stores (D88), the original's
                    VecCopyL43(&m->m_234, &w);
                    VecAddTo43(&w, &m->m_64, px);
                    VecCopyL43(&m->m_240, &w);
                    // The wheels' floors in x, w's block, the second wheel's nested in the first's,
                    // n before v: their locals then take the original's slots (0x78-0xB4)
                    {
                        Vector3 n, v;
                        int k;

                        v = m->m_234;
                        k = CollSurfaceFindFace_43(g, &v, m->m_22C->m_00, 0);
                        if (k != -1) {
                            cell = &g->m_04[k];
                        }
                        c = cell;
                        // The copy kept (D88): CSE would replace c with cell, and the original
                        // keeps both ($s3, $s2)
                        OPAQUE(c);
                        if (!c) {
                            // n.vy through a pointer: the original's hoisted &n
                            Vector3 *pn = &n;

                            n.vx = 0;
                            pn->vy = 0x1000;
                            n.vz = 0;
                            m->m_24C = 0;
                        } else {
                            St43 *st;
                            int y = CollFaceHeight_43(c, &v, &n);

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
                            k = CollSurfaceFindFace_43(g, &v, m->m_230->m_00, 0);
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
                                int y = CollFaceHeight_43(c, &v, &n);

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

int func_800692A8(Model43 *m, Track *t) {
    return t->m_lists[m->m_1B4.m_sec1].m_lines[m->m_1B4.m_lane][m->m_1B4.m_pt1].m_0F != 0;
}

/* Was chunk_44's head (docs/matching/issue-45-langimg-chunk44.md). */

extern "C" {
void __builtin_delete(void *p);
void __builtin_vec_delete(void *p);

// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_44(int a, short *v);
void func_800B031C(int a, int b);
void *__builtin_vec_new(unsigned int n);
void *memset(void *p, int c, unsigned int n);

extern u8 D_800C885C, D_800C885D;
extern int D_800C8860;
extern int D_800CC030[];
int func_80077BE4(int a, int b, int c, int d);

void func_80079AE4(void *m, int scale);
struct Shk44 {
    u8 m_00[0xC2];
    s8 m_C2; // a strong shake
    s8 m_C3; // a long one
};
// A player's racer as the pad's vibration reads it
struct Ply44 {
    u8 m_00[0x30];
    CobjetMotoHumain *m_30;
    u8 m_34[0x155];
    s8 m_189; // racing
    u8 m_18A[0x6];
    Shk44 m_190;
};
int MotoOffRoad(CobjetMotoHumain *b);
// ui.h's ADD_PRIM_E: links packet p in at ordering table entry ot (lwl/swl on the links' 3
// bytes), as a statement expression (HudFeedDraw's link registers need it)
#define ADD_PRIM44_E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
}

extern "C" {
// A short vector (SVECTOR)
struct SVec44 {
    short x, y, z, pad;
};
// What a bike's owner turns (its m_330)
struct Turn44 {
    u8 m_00[0x94];
    SVec44 m_94;
};
// A bike's owner: its kind in bits 1-5 of the first word
struct BOwn44 {
    int m_00;
    u8 m_04[0x32C];
    Turn44 *m_330;
};
struct BLnk44;
// The bike as the lean pass reads it
struct Bk44 {
    u8 m_00[0x54];
    BOwn44 *m_54;
    u8 m_58[0x7C];
    int m_D4; // the lean, with its rate at 0xD8
    int m_D8;
    u8 m_DC[0x71];
    s8 m_14D; // set: skipped
    u8 m_14E[0xA];
    s8 m_158; // on the ground
    u8 m_159[0x5B];
    BLnk44 *m_1B4;
    u8 m_1B8[0xC0];
    int m_278; // its speed
    u8 m_27C[0x24];
    int m_2A0;
    u8 m_2A4[0x44];
    int m_2E8;
    u8 m_2EC[8];
    int m_2F4;
    u8 m_2F8[0x60];
    int m_358;
    u8 m_35C[0x94];
    int m_3F0; // its state
    int m_3F4, m_3F8;
    u8 m_3FC[0x24];
    int m_420;
    u8 m_424[0x10];
    int m_434;
    u8 m_438[0x1C];
    int m_454;
};
// The next bike in the ring
struct BLnk44 {
    u8 m_00[0x30];
    Bk44 *m_30;
};
int func_80063428_44(Bk44 *b) __asm__("func_80063428");
void func_80063434_44(Bk44 *b, int v) __asm__("func_80063434");
int func_8006343C_44(Bk44 *b) __asm__("func_8006343C");
void func_80063448_44(Bk44 *b, int v) __asm__("func_80063448");
void func_800692EC(Bk44 *b);
}

// The getter's call through Get44 sets its argument before the sum and the halving, as the
// original; called directly, the move comes out last before the jal.
static inline int Get44(Bk44 *b, int v, int *w) {
    *w = func_8006343C_44(b);
    return v;
}

/* The lean pass over the ring of bikes from b: each one's lean rate from its speed, and its three
 * lean targets eased in a quarter of the way (set at once when m_358 is). */
void func_800692EC(Bk44 *b) {
    BOwn44 *first = b->m_54;

    do {
        if (!b->m_14D) {
            int r = (b->m_278 << 12) / 1638;
            int s5, s4, s3;

            b->m_D8 = r;
            b->m_D4 += r * b->m_454 / 4096;
            if (b->m_158) {
                int d = b->m_2E8 - b->m_2F4;
                int st;

                s5 = -(d * 600) >> 12;
                if (s5 < -50) {
                    s5 = -50;
                } else if (s5 > 40) {
                    s5 = 40;
                }
                s4 = (d << 12) >> 12;
                if (s4 < -227) {
                    s4 = -227;
                } else if (s4 > 341) {
                    s4 = 341;
                }
                s3 = (d * 2000) >> 12;
                if (s3 < -1000) {
                    s3 = -1000;
                } else if (s3 > 800) {
                    s3 = 800;
                }
                st = b->m_3F0;
                if (st != 3 && st != 7 && st != 8) {
                    // A workaround: the turn pinned to the original's $a0, its product built in
                    // a pseudo (pinned, it is built in $a0 throughout).
                    register int a asm("$4");
                    int p;
                    int v;
                    int w;
                    SVec44 t;
                    SVec44 *pt;

                    if (st == 2) {
                        p = b->m_2A0 * 80;
                    } else {
                        p = b->m_2A0 * 40;
                    }
                    a = p;
                    if (b->m_434 - b->m_278 < 0) {
                        a = -a;
                    }
                    {
                        // A workaround: the quarter of a copy behind OPAQUE, rounded by hand. a / 4
                        // of the pinned turn drops the original's copy into $v0, and a2 / 4 puts
                        // the copy in $v1.
                        int a2 = a;

                        OPAQUE(a2);
                        v = a2 >= 0 ? a2 >> 2 : (a2 + 3) >> 2;
                    }
                    {
                        // A workaround: the negation pinned to $a0 and the clamp to $v1, copied
                        // into v in the next test's delay slot (as pseudos both prefer $v1/$a1).
                        register int n asm("$4") = -v;
                        register int c asm("$3") = n < -0x1000 ? -0x1000 : n > 0x1000 ? 0x1000 : n;
                        v = c;
                    }
                    if (st == 2) {
                        int f = 0x1000 - b->m_278 / 30;

                        if (f < 0) {
                            f = 0;
                        }
                        v = v * f / 4096;
                    }
                    v = Get44(b, (func_80063428_44(b) + v * 0xB33 / 4096) / 2, &w);
                    func_80063448_44(b, (v + w) / 2);
                    func_80063434_44(b, v);
                    {
                        // A workaround: the clamp and the quotient pinned to $v1, the shift left a
                        // pseudo. Local alloc gives the quotient a register free one insn either side
                        // of its life, which the pinned clamp's last use and the next load's $v1 aren't.
                        register int c asm("$3") = w < -0xB33 ? -0xB33 : w > 0xB33 ? 0xB33 : w;
                        pt = &t;
                        t.x = 0;
                        pt->y = 0;
                        {
                            int q = c << 12;
                            register int z asm("$3") = q / 25736;
                            pt->z = z;
                        }
                    }
                    do {
                        b->m_54->m_330->m_94 = t;
                    } while (0);
                }
            } else {
                s5 = 40;
                s4 = -227;
                s3 = -1000;
            }
            if (b->m_358) {
                b->m_3F4 = s5;
                b->m_3F8 = s4;
                b->m_420 = s3;
            } else {
                b->m_3F4 = (b->m_3F4 * 3 + s5) / 4;
                b->m_3F8 = (b->m_3F8 * 3 + s4) / 4;
                b->m_420 = (b->m_420 * 3 + s3) / 4;
            }
        }
        b = b->m_1B4->m_30;
    } while (((b->m_54->m_00 << 26) >> 27) == 2 && first != b->m_54);
}

void MatRotationSV_44(int a, short *v) {
    MatRotation(a, v[0], v[1], v[2]);
}

/* The file's data (0x800C7684): the class's vtable. */
extern "C" {
void func_8006741C();
// clang-format off
VtEntry D_800C7684_def[3] __asm__("D_800C7684") = {VT_NONE, VT_FUNC(func_800643BC), VT_FUNC(func_8006741C)};
// clang-format on
}
