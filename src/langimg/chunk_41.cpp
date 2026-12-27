#include "common.h"
#include "match.h"
#include "mulshift.h"
#include "langimg/vecmath.h"
#include "langimg/race.h"
#include "langimg/mr3.h"
#include "langimg/timer.h"
#include "langimg/cobjet.h"
#include "langimg/vtable.h"

/* The game's code built with GCC 2.91.66: a bike's model object's base class, the class
 * CobjetMotoHumain derives from (docs/source_files.md). One original file: the old chunk_38's
 * tail and chunk_41's head, from the constructor (0x80062E40) to this file's copy of
 * MatRotationSV (an inline, written at the end of the file). Its data is the three tables of
 * speeds and the class's vtable (0x800C7644-0x800C7684). */

void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)

/* An object on chunk_38's class (docs/matching/issue-42-langimg-chunk41.md) */
/* Was chunk_41's head (docs/matching/issue-42-langimg-chunk41.md) */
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
void func_80062EEC(Obj41 *o, int f);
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
// chunk_44's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_44(MATRIX *m, SVec41 *a);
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
Obj41 *func_80062E40(Obj41 *o); // the base's constructor, returning this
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
int CollSurfaceFindFace(Grid41 *g, Vector3 *v, int a, int exact);
void func_800634BC(Obj41 *o, Grid41 *g);
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void func_800650F8(Obj41 *o, int *out, Track *t);
void func_800642D0(Obj41 *o);
Obj41 *func_80064340(Obj41 *o);
int func_80065044(Obj41 *o, int i, int j, int k, int s, int max, Track *t);
}

// The class as the old chunk_38's tail declared it (Obj41 above is the same object, as the rest
// of the file reads it)
// A state (St41): its kind first
struct St40 {
    int *m_00;
};

// A bike's model object's base class (chunk_41's Obj41)
struct Obj40 {
    u8 m_00[4];
    int m_04; // Cobjet's flags
    u8 m_08[0x2C];
    struct Shp40 *m_34;
    u8 m_38[0x18];
    void *m_50; // the vtable
    int m_54;
    s8 m_58;
    u8 m_59;
    u8 m_5A;
    u8 m_5B;
    u8 m_5C;
    u8 m_5D;
    u8 m_5E;
    u8 m_5F;
    u8 m_60;
    u8 m_61;
    u8 m_62[2];
    Vector3 m_64;
    short m_70[3];
    u8 m_76[2];
    Vector3 m_78;
    Vector3 m_84;
    u8 m_90[0xC];
    Vector3 m_9C;
    Vector3 m_A8;
    Vector3 m_B4;
    Vector3 m_C0;
    int m_CC;
    int m_D0;
    int m_D4;
    int m_D8;
    int m_DC;
    int m_E0;
    int m_E4;
    int m_E8;
    int m_EC;
    short m_F0;
    short m_F2;
    int m_F4;
    int m_F8;
    Vector3 m_FC;
    int m_108;
    int m_10C;
    int m_110;
    int m_114;
    int m_118;
    Vector3 m_11C;
    int m_128;
    u8 m_12C;
    u8 m_12D;
    short m_12E;
    short m_130;
    short m_132;
    int m_134;
    Vector3 m_138;
    int m_144;
    u8 m_148;
    u8 m_149;
    u8 m_14A;
    u8 m_14B;
    u8 m_14C;
    u8 m_14D;
    u8 m_14E;
    u8 m_14F;
    u8 m_150;
    u8 m_151[3];
    int m_154;
    u8 m_158;
    u8 m_159;
    short m_15A;
    int m_15C;
    int m_160;
    Vector3 m_164;
    int m_170;
    Vector3 m_174;
    Vector3 m_180;
    Vector3 m_18C;
    int m_198;
    Vector3 m_19C;
    Vector3 m_1A8;
    u8 m_1B4[0x40];
    int m_1F4; // its segment
    int m_1F8; // its point in it
    u8 m_1FC[0x24];
    St40 *m_220;
    St40 *m_224;
    St40 *m_228;
    St40 *m_22C;
    St40 *m_230;
    u8 m_234[0x2F6];
    u8 m_52A;
};

extern short D_800C7644; // three tables of speeds, by kind
extern short D_800C7650;
extern short D_800C765C;
extern int D_800C766C; // the vtable

extern Cobjet *CobjetCtor40(Cobjet *o) asm("__6Cobjet");
extern void CobjetDtor40(Cobjet *o, int f) asm("_._6Cobjet");

extern "C" {
// bike.h declares these on CobjetMotoHumain (the constructor as void), the rest of the file on
// Obj41: the definitions under second names
Obj40 *func_80062E40_40(Obj40 *o) __asm__("func_80062E40");
void func_80062EEC_40(Obj40 *o, int f) __asm__("func_80062EEC");
int func_80063A30_40(Obj40 *o) __asm__("func_80063A30");
void func_8001A63C(struct CollPos *p, int flags); // collision.h's
void func_80062FB4(Obj40 *o);
void func_800630D8(Obj40 *o);
void func_800631A4(Obj40 *o);
void func_80063250(Obj40 *o);
void func_80063398(Obj40 *o);
}

static inline void VecSet40(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

static inline void VecZero40(Vector3 *v) {
    v->vz = 0;
    v->vy = 0;
    v->vx = 0;
}

static inline void SVecZero40(short *v) {
    v[2] = 0;
    v[1] = 0;
    v[0] = 0;
}

static inline void VecCopyL40(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* The constructor. */
Obj40 *func_80062E40_40(Obj40 *o) {
    CobjetCtor40((Cobjet *)o);
    o->m_50 = &D_800C766C;
    o->m_5A = 1;
    o->m_118 = 0x1E000;
    o->m_59 = 0;
    o->m_54 = 0;
    o->m_F0 = 0;
    o->m_F2 = 0;
    o->m_108 = 0;
    o->m_230 = 0;
    o->m_22C = 0;
    o->m_228 = 0;
    o->m_224 = 0;
    o->m_220 = 0;
    o->m_15A = 0;
    o->m_04 |= 0x1000000;
    VecZero40(&o->m_64);
    SVecZero40(o->m_70);
    func_80062FB4(o);
    return o;
}

/* The destructor: the five states freed. */
void func_80062EEC_40(Obj40 *o, int f) {
    o->m_50 = &D_800C766C;
    if (o->m_220) {
        func_8001A63C((CollPos *)o->m_220, 3);
        o->m_220 = 0;
    }
    if (o->m_224) {
        func_8001A63C((CollPos *)o->m_224, 3);
        o->m_224 = 0;
    }
    if (o->m_228) {
        func_8001A63C((CollPos *)o->m_228, 3);
        o->m_228 = 0;
    }
    if (o->m_22C) {
        func_8001A63C((CollPos *)o->m_22C, 3);
        o->m_22C = 0;
    }
    if (o->m_230) {
        func_8001A63C((CollPos *)o->m_230, 3);
        o->m_230 = 0;
    }
    CobjetDtor40((Cobjet *)o, f);
}

/* Everything moving reset. */
void func_80062FB4(Obj40 *o) {
    o->m_E8 = 10000;
    o->m_108 = 0;
    o->m_EC = 10000;
    o->m_F0 = 0;
    VecZero40(&o->m_78);
    VecZero40(&o->m_9C);
    VecZero40(&o->m_B4);
    VecSet40(&o->m_FC, 0, 0x1000, 0);
    VecSet40(&o->m_138, 0, 0x1000, 0);
    o->m_158 = 3;
    o->m_160 = 0;
    o->m_15C = 0;
    o->m_154 = 0;
    o->m_14F = 0;
    o->m_144 = 0;
    o->m_14D = 0;
    o->m_14E = 0;
    VecZero40(&o->m_164);
    VecZero40(&o->m_174);
    VecZero40(&o->m_180);
    VecZero40(&o->m_18C);
    VecZero40(&o->m_19C);
    VecZero40(&o->m_1A8);
    o->m_198 = 0;
    o->m_170 = 0;
    o->m_61 = 0;
    func_800630D8(o);
    RacePosInit((RacePos *)o->m_1B4);
}

void func_800630D8(Obj40 *o) {
    o->m_F2 = 0;
    o->m_D4 = 0;
    o->m_D8 = 0;
    o->m_DC = 0;
    o->m_E0 = 0;
    o->m_E4 = 0;
    o->m_10C = 0;
    o->m_110 = 0;
    VecZero40(&o->m_11C);
    // A workaround (the permuter's): with o stepped and back, the vector's address takes $v0 and
    // the first 0x199 is loaded after its stores, as in the original; without it GCC loads the
    // constant first and the address goes to $v1 (13 off).
    o++;
    o--;
    o->m_12E = 0x199;
    o->m_130 = o->m_134 = 0x199;
    o->m_158 = 3;
    o->m_128 = 0;
    o->m_F4 = 0;
    o->m_14F = 0;
    o->m_12C = 0;
    o->m_154 = 0;
    o->m_CC = 0;
    o->m_D0 = 0;
    o->m_F8 = 0;
    o->m_149 = 0;
    o->m_148 = 0;
    o->m_14A = 1;
    o->m_14C = 0;
    VecZero40(&o->m_84);
    func_800631A4(o);
    o->m_60 = o->m_5F;
    o->m_5C = 0;
    o->m_5D = 0;
    o->m_5E = 0;
    o->m_5F = 0;
}

/* The current values kept as the last ones. */
void func_800631A4(Obj40 *o) {
    VecCopyL40(&o->m_A8, &o->m_9C);
    VecCopyL40(&o->m_C0, &o->m_B4);
    o->m_114 = o->m_110;
    o->m_12D = o->m_12C;
    o->m_14B = o->m_14A;
    o->m_159 = o->m_158;
    if (o->m_230 && o->m_230->m_00) {
        o->m_150 = func_80063A30_40(o);
    } else {
        o->m_150 = 0;
    }
}

void func_80063250(Obj40 *o) {
    int v;
    int i;
    short *t;
    int s;

    o->m_F4 = (o->m_110 - o->m_114) / gTimerFrameMs;
    if (o->m_110 <= o->m_114) {
        o->m_14A = 1;
        o->m_149 = 0;
        o->m_148 = 0;
    } else {
        o->m_14A = 0;
        o->m_149 = 1;
        o->m_148 = 1;
    }
    v = o->m_110 / (o->m_118 / 4096);
    if (v >= 0x1000) {
        v = 0xFFF;
    }
    i = 1;
    if (o->m_58 == 0) {
        t = &D_800C7644;
    } else if (o->m_58 == 1) {
        t = &D_800C7650;
    } else {
        t = &D_800C765C;
    }
    while (*t < v) {
        t++;
        i++;
    }
    o->m_12C = i;
    s = v * *t / 4096;
    o->m_130 = s;
    o->m_132 = o->m_130 = o->m_12E + (0x1000 - o->m_12E) * o->m_130 / 4096;
}

// VecShrTo returns its destination, but this caller was built against a void declaration
// (with the pointer return, the last copy's $v0 and $v1 swap)
void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");

/* 0x84 = ((0x64 - 0x78) * (gTimerFrameRate >> 6)) >> 6, per component. */
void func_80063398(Obj40 *o) {
    Vector3 c;
    Vector3 b;
    Vector3 a;
    Vector3 *pa = &a;
    Vector3 *pb = &b;

    VecSubTo(pa, (Vector3 *)&o->m_64, (Vector3 *)&o->m_78);
    VecMulTo(pb, pa, gTimerFrameRate >> 6);
    VecShrToV(&c, pb, 6);
    VecCopyL40(&o->m_84, &c);
}

int func_80063428(Obj41 *o) {
    return o->m_CC;
}

void func_80063434(Obj41 *o, int v) {
    o->m_CC = v;
}

int func_8006343C(Obj41 *o) {
    return o->m_D0;
}

void func_80063448(Obj41 *o, int v) {
    o->m_D0 = v;
}

/* The angle in 4096ths of a turn. */
int func_80063450(Obj41 *o) {
    return (o->m_D0 << 12) / 25736;
}

// An empty method in two vtables: its vector, passed by value in $a1-$a3,
// goes to its stack home (the stores are ordinary insns, so one fills the
// jr delay slot). A varargs function saves $a0 too.
void func_8006347C(Obj41 *o, Vector3 v) {
}

void func_8006348C(Obj41 *o, int *a, int *b) {
    if (a) {
        *a = o->m_1F4;
    }
    if (b) {
        *b = o->m_1F8;
    }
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
    int k = CollSurfaceFindFace(g, p, 0, 0);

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
/* The cells under the object and at 0x147A to either side, pushed into its states. The two
 * turns' calls are one-call inlines, so &v is built for each (its register born only at
 * VecAddTo), with &m.t taken between the first two calls and &out before the turn. */
void func_800634BC(Obj41 *o, Grid41 *g) {
    Vector3 p;
    MATRIX m;
    MATRIX r;
    Vector3 out;
    Vector3 v;
    Vector3 w;
    Vector3 w2;
    Kind41 *c;
    Vector3 *pos;
    Vector3 *mt;
    Vector3 *po;

    o->m_61 = 0;
    p = *(Vector3 *)o->m_64;
    pos = (Vector3 *)o->m_64;
    c = Cell41At(g, &p);
    Push41(o->m_220, c, &p);
    MatRotationSV_41(&r, o->m_70);
    r.t[2] = 0;
    r.t[1] = 0;
    r.t[0] = 0;
    Yaw41(&m, &r);
    po = &out;
    SetV41(&w, 0, 0, 0x147A);
    Mul41(&m, &w, &v);
    mt = (Vector3 *)m.t;
    Add41(&v, mt);
    VecAddToV(po, pos, &v);
    VecCopyL41(&p, &out);
    c = Cell41At(g, &p);
    Push41(o->m_224, c, &p);
    Push41(o->m_22C, c, &p);
    SetV41(&w2, 0, 0, 0x147A);
    Mul41(&m, &w2, &v);
    Add41(&v, mt);
    VecSubTo(&out, pos, &v);
    VecCopyL41(&p, &out);
    c = Cell41At(g, &p);
    Push41(o->m_228, c, &p);
    Push41(o->m_230, c, &p);
}

static inline void StCopy41(St41 *d, St41 *s) {
    d->m_00 = s->m_00;
    d->m_04 = s->m_04;
    VecCopyL41(&d->m_08, &s->m_08);
    VecCopyL41(&d->m_14, &s->m_14);
}

/* The states copied from s. */
void func_80063848(Obj41 *d, Obj41 *s) {
    StCopy41(d->m_220, s->m_220);
    StCopy41(d->m_224, s->m_224);
    StCopy41(d->m_228, s->m_228);
    StCopy41(d->m_230, s->m_230);
    StCopy41(d->m_22C, s->m_22C);
}

int func_80063A04(Obj41 *o) {
    int r = 0;

    if (o->m_22C && o->m_22C->m_00) {
        r = o->m_22C->m_00->m_04;
    }
    return r;
}

int func_80063A30(Obj41 *o) {
    int r = 0;

    if (o->m_230 && o->m_230->m_00) {
        r = o->m_230->m_00->m_04;
    }
    return r;
}

int func_80063A5C(Obj41 *o) {
    return o->m_134;
}

/* Each bike of mode 2 in turn: the others within range ahead and behind passed to func_80063C60. */
void func_80063A68(Obj41 *o, CModuleMr3 *g) {
    RaceEntry *self = o->m_54;
    int k;

    switch (g->m_race->m_10->m_state) {
    case 1:
    case 4:
        k = 0x3000;
        break;
    case 2:
    case 5:
    case 6:
        k = 0x4000;
        break;
    case 3:
    case 7:
    case 8:
        k = 0x2000;
        break;
    }
    do {
        if (!o->m_14D) {
            Track *t;
            RaceEntry **at;

            // Four loop levels weigh t's set (refs 16 -> 20 over its
            // life), so t outranks o for the saved registers as in the
            // original ($s1 for t, $s2 for o).
            do {
                do {
                    do {
                        do {
                            t = g->m_3EC;
                        } while (0);
                    } while (0);
                } while (0);
            } while (0);
            // TrackGap's first argument pinned to $a0 and set before the second test and at
            // the end of the first loop's body, not in the loop's test: reorg fills the
            // second test's delay slot with the first copy (backward scan), the jump into
            // the loop with at (set after b), and the body's last branch with the second
            // copy, as the original. As a plain argument the copy starts the test and the
            // jump takes it from there (at then lands in the first test's slot).
            register Track *ta asm("$4");

            if (t->m_enabled && (ta = t, o->m_1B4)) {
                RaceEntry *b = o->m_1B8;
                Obj41 *p;
                int d;

                at = &o->m_1B4;
                while (p = BIKE41(b), d = TrackGap(ta, (RacePos *)at, (RacePos *)&p->m_1B4),
                       d <= t->m_38) {
                    if (d < -0x1FFF) {
                        break;
                    }
                    {
                        int *pos = p->m_64;
                        u8 *vel = p->m_11C;
                        int sp = p->m_10C;

                        func_80063C60(o, pos, vel, sp, k, p, d);
                    }
                    b = p->m_1B8;
                    if (b == o->m_54) {
                        break;
                    }
                    ta = t; // $a0 again for the next TrackGap (the call above took it)
                }
                b = o->m_1B4;
                while (p = BIKE41(b), d = TrackGap(t, (RacePos *)at, (RacePos *)&p->m_1B4),
                       d <= t->m_38) {
                    if (d <= 0) {
                        break;
                    }
                    {
                        int *pos = p->m_64;
                        u8 *vel = p->m_11C;
                        int sp = p->m_10C;

                        func_80063C60(o, pos, vel, sp, k, p, d);
                    }
                    b = p->m_1B4;
                    if (b == o->m_54) {
                        break;
                    }
                }
            }
        }
        o = BIKE41(o->m_1B4);
    } while (((o->m_54->m_flags << 26) >> 27) == 2 && self != o->m_54);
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

/* Another bike close by (at pos, heading dir, at speed a, d along the track): this one's push
 * away from it and its speed limit behind it. */
void func_80063C60(Obj41 *o, int *pos_p, u8 *dir_p, int a, int k, Obj41 *other, int d) {
    Vector3 dn, w, u, d2, v, r, t, e, n, side, f, h, x, g;
    Vector3 *pos = (Vector3 *)pos_p;
    Vector3 *dir = (Vector3 *)dir_p;
    int dot, sa, sp, len, s1, flag, lim, hi, lo;
    Vector3 *dst;
    Vector3 *pw;
    Vector3 *pu;

    if (BIKE41(o->m_54)->m_59) {
        return;
    }
    dn = *dir;
    sa = a;
    sp = o->m_10C;
    VecNormalize(&dn);
    w = *(Vector3 *)o->m_64;
    pu = &u;
    VecMulTo(&d2, &dn, 2);
    VecAddToV(&u, pos, &d2);
    VecSub(&w, &u);
    w.vy = 0;
    if (d < 0) {
        w.vx = -w.vx;
        w.vz = -w.vz;
    }
    u = *(Vector3 *)o->m_11C;
    u.vy = 0;
    v = *dir;
    v.vy = 0;
    VecSubTo(&r, (Vector3 *)o->m_64, pos);
    VecSubTo(&t, &v, &u);
    dot = VecDotFix(&r, &t);
    VecDotFix(pu, &w);
    len = VecLength(&r);
    flag = 0;
    if (dot > 0x400) {
        flag = 1;
    } else if (dot > 0 && len < 0x5000) {
        flag = 1;
    } else if (VecDotFix(&r, &u) < 0 && len < 0x3000) {
        flag = 1;
    }
    VecCopyL41(&w, &r);
    if (!flag) {
        return;
    }
    e = u;
    VecSub(&e, &v);
    if (VecDotFix(&e, &w) < 0) {
        int l = VecLength(&e);

        if (gRace->m_race->m_10->m_state == 7) {
            lim = l;
            lim <<= 3;
        } else {
            lim = l;
            lim <<= 1;
        }
        if (lim > 0x40000) {
            lim = 0x40000;
        }
    } else {
        lim = 0;
    }
    if (lim < 0x4000) {
        lim = 0x4000;
    }
    VecNegTo(&n, &u);
    VecNormalize(&n);
    VecPerpY(&side, &n);
    {
        int p = (VecDotFix(&n, &w) << 12) / lim;
        int q = (VecDotFix(&side, &w) << 12) / 0x3000;

        s1 = MathSqrt(q * q + p * p);
    }
    if (s1 < 0xD55) {
        s1 = 0xD55;
    }
    {
        int c = s1 > 0x1000 ? 0x1000 : s1;

        if (c < o->m_198) {
            o->m_198 = c;
        }
    }
    if (!s1) {
        s1 = 1;
    }
    s1 = 0x1000000 / s1;
    f = u;
    s1 *= 10000;
    s1 >>= 12;
    VecNormalize(&f);
    VecMul(&f, VecDotFix(&f, &w));
    VecShr(&f, 12);
    VecSub(&w, &f);
    if (k < s1) {
        s1 = k;
    } else if (s1 < -k) {
        s1 = -k;
    }
    pw = &w;
    VecNormalize(pw);
    VecMul(pw, s1);
    VecShr(pw, 12);
    w.vy = 0;
    h.vx = u.vz;
    h.vy = 0;
    h.vz = -u.vx;
    if (VecDotFix(&h, pw) > 0) {
        dst = &o->m_180;
    } else {
        dst = &o->m_18C;
    }
    if (other && a >= sp + 0x800) {
        VecShrToV(&h, pw, 2);
        VecAdd(&o->m_174, &h);
        VecShrToV(&h, pw, 2);
        VecAdd(dst, &h);
    } else {
        VecAdd(&o->m_174, pw);
        VecAdd(dst, pw);
    }
    hi = 0x2000;
    lo = 0x1000;
    if (other && other->m_59) {
        if (gRace->m_race->m_10->m_state == 2) {
            hi = 0x2800;
        } else {
            hi = 0x4000;
        }
        lo = 0x1800;
    }
    if (sp > 0x1000 && len < hi) {
        int c = VecDotFix(&e, &w);

        if (sa && c < 0) {
            Vector3 *q;
            int l;
            Vector3 *px;

            h = v;
            VecNormalize(&h);
            l = VecLength(&u);
            q = &o->m_19C;
            VecCopyL41(q, &h);
            VecMul(q, l >> 4);
            VecShr(q, 8);
            px = &x;
            VecNegTo(&g, &u);
            VecAddToV(px, &g, q);
            VecCopyL41(q, &x);
            if (lo < len) {
                VecMulFix(q, ((hi - len) << 12) / (hi - lo));
            }
            VecShrToV(px, q, 4);
            VecCopy41(&o->m_1A8, &x);
        }
    }
}

void func_800642D0(Obj41 *o) {
    if (++o->m_15C > 16) {
        o->m_15C = 16;
    }
    o->m_160 <<= 2;
    o->m_160 |= o->m_158 & 3;
}

void MatRotationSV_41(void *o, short *v) {
    MatRotation(o, v[0], v[1], v[2]);
}

/* The file's data (0x800C7644): the three tables of speeds, then the vtable. */
short D_800C7644_def[6] __asm__("D_800C7644") = {0x07D7, 0x0999, 0x0B85, 0x0D47, 0x0F33, 0x1000};
short D_800C7650_def[6] __asm__("D_800C7650") = {0x0666, 0x0999, 0x0B85, 0x0DEB, 0x1000, 0x0000};
short D_800C765C_def[8] __asm__("D_800C765C") = {0x0666, 0x08CC, 0x0C00, 0x0EB8, 0x1000, 0, 0, 0};

extern "C" {
// clang-format off
VtEntry D_800C766C_def[3] __asm__("D_800C766C") = {VT_NONE, VT_FUNC(func_80062EEC), VT_FUNC(func_8006347C)};
// clang-format on
}
