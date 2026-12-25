#include "common.h"
#include "langimg/cobjet.h"
#include "mulshift.h"

// A frame's texture coordinates (chunk_39's Anim39)
struct Anim40 {
    u8 m_00[0x10];
};

struct Vec40 {
    int x;
    int y;
    int z;
};

// A state (chunk_41's St41): its kind first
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
    Vec40 m_64;
    short m_70[3];
    u8 m_76[2];
    Vec40 m_78;
    Vec40 m_84;
    u8 m_90[0xC];
    Vec40 m_9C;
    Vec40 m_A8;
    Vec40 m_B4;
    Vec40 m_C0;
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
    Vec40 m_FC;
    int m_108;
    int m_10C;
    int m_110;
    int m_114;
    int m_118;
    Vec40 m_11C;
    int m_128;
    u8 m_12C;
    u8 m_12D;
    short m_12E;
    short m_130;
    short m_132;
    int m_134;
    Vec40 m_138;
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
    Vec40 m_164;
    int m_170;
    Vec40 m_174;
    Vec40 m_180;
    Vec40 m_18C;
    int m_198;
    Vec40 m_19C;
    Vec40 m_1A8;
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

// What a player's m_0C points to
struct Model40 {
    u8 m_00[0x114];
    int m_114[1]; // the parts' numbers
};

// Three angles and a pad, as copied whole
struct Rot40 {
    short v[4];
};
// A player (0x568 bytes)
struct Ply40 {
    u8 m_00[0xC];
    Model40 *m_0C;
    u8 m_10[0x20];
    Obj40 *m_30;
    u8 m_34[0x10];
    s8 m_44; // its side offset
    u8 m_45[0x14B];
    u8 m_190[0x174];
    u8 m_304[0x14];
    Cobjet *m_318;
    u8 m_31C[4];
    u8 m_320;
    u8 m_321;
    u8 m_322;
    u8 m_323;
    u8 m_324[0x54];
    Ply40 *m_378; // the players
    u8 m_37C[0x5C];
    int m_3D8;
    u8 m_3DC[0xC];
    int m_3E8; // bits waiting
    u8 m_3EC[0x154];
    int m_540;
    u8 m_544[4];
    Vec40 m_548;        // its start
    struct Rot40 m_554; // its start's angles
    u8 m_55C[0xC];
};

// A shape: a position at 0x14
struct Shp40 {
    u8 m_00[0x14];
    Vec40 m_14;
};
struct Mdl40 {
    u8 m_00[0x1C];
    short m_1C; // its points' shift
};
struct Mod40 {
    u8 m_00[0x128];
    Vec40 m_128;
};
// A matrix: rotation then translation
struct Mat40 {
    short m[9];
    short pad;
    Vec40 t;
};
// An animation sequence: its key's angles from 0x10 of the pointer at 0x10
struct Seq40 {
    u8 m_00[0x10];
    short *m_10;
};
// A bike as func_80062098 sees it (0x568 bytes)
struct Bike40 {
    u8 m_00[0x2C];
    struct Mode40 *m_2C;
    Obj40 *m_30;
    u8 m_34[0x154];
    s8 m_188; // a crash to start
    s8 m_189; // the crash's state
    u8 m_18A;
    u8 m_18B[5];
    u8 m_190[0xE8];
    Vec40 m_278;
    u8 m_284[0x20];
    Mat40 m_2A4;
    u8 m_2C4[0x20];
    struct Bike40 *m_2E4;
    u8 m_2E8[0x10];
    s8 *m_2F8; // the crash's steps
    u8 m_2FC;
    s8 m_2FD;
    u8 m_2FE[0x2A];
    u8 m_328[4];
    Mdl40 *m_32C;
    Mod40 *m_330;
    u8 m_334[0x2C];
    union {
        int m_360;
        u8 m_360b[0x10];
    };
    Seq40 m_370;
    u8 m_384[0x40];
    Seq40 *m_3C4;
    u8 m_3C8[0x18];
    void **m_3E0;
};
// A track's segment: its length
struct Seg40 {
    int m_00;
    u8 m_04[0x10];
};
struct Trk40 {
    u8 m_00[0x28];
    Seg40 *m_28;
};
// The lists to sort: their words and how many, in pairs
extern int *D_800C75D4;
extern int D_800C75D8;
extern short D_800C7644; // three tables of speeds, by kind
extern short D_800C7650;
extern short D_800C765C;
extern int D_800C766C; // the vtable
extern int D_800CB418; // the sorts done once
extern int D_800D6100;
extern int D_800D6130;

extern Cobjet *CobjetCtor40(Cobjet *o) asm("__6Cobjet");
extern void CobjetDtor40(Cobjet *o, int f) asm("_._6Cobjet");

extern "C" {
// What AnimSolveChains is given: the model at 8
struct Holder40 {
    u8 m_00[8];
    void *m_08;
};
extern int D_800CB420;
void IkSolveTwoBones(void *n, int k);
void IkTurnTwoBones(void *n, int k);
void AnimSolveChains(void *x, struct Holder40 *o, int f);
void func_8001A63C(void *p, int f);
void func_8001D07C(void *p);
void qsort(void *base, int n, int size, int (*cmp)(int *, int *));
int func_8006095C(int *a, int *b);
void func_8006348C(Obj40 *o, int *a, int *b);
int func_80063A30(Obj40 *o);
Vector3 *func_80099718(Vector3 *d, Vector3 *s, int k);
Vector3 *func_800998D0(Vector3 *d, Vector3 *a, Vector3 *b);
Vector3 *func_80099DCC(Vector3 *d, Vector3 *s, int k);
int func_80062CF4(Ply40 *a, Ply40 *b, Trk40 *t, int w);
void func_80062DB4(void);
Obj40 *func_80062E40(Obj40 *o);
void func_80062EEC(Obj40 *o, int f);
void func_80062FB4(Obj40 *o);
void func_800630D8(Obj40 *o);
void func_800631A4(Obj40 *o);
void func_80063250(Obj40 *o);
void func_80063398(Obj40 *o);
void func_8006139C(Anim40 *a, int f);
void func_80034D60(u8 *a, u8 *b, int c, int d, Ply40 *p, u8 *e);
void func_80061484(Anim40 *a, int f, int g);
void func_800614C0(Ply40 *p, int i);
void func_80061510(Ply40 *p, Cobjet *o);
void func_80061540(Cobjet *o, int n, int *parts);
void func_800623DC(Ply40 *p);
// A track's point (20 bytes) and segment (20 bytes)
struct Pt40 {
    Vec40 m_00;
    u8 m_0C[8];
};
struct TSeg40 {
    u8 m_00[4];
    Pt40 *m_04;
    u8 m_08[0xC];
};
// The camera's track
struct Cam40 {
    u8 m_00[0x24];
    int m_24;
    TSeg40 *m_28;
};
struct St52C40 {
    u8 m_00[0x52C];
    int m_52C;
};
struct Run40 {
    u8 m_00[0x10];
    St52C40 *m_10;
};
struct Game40 {
    u8 m_00[0x378];
    Run40 *m_378;
    u8 m_37C[0x70];
    Cam40 *m_3EC;
};
extern Game40 *D_800C5E14;
extern short D_800B8884[]; // angles by cosine
void func_80036850(void *a);
int func_8001B76C(Cam40 *c);
void func_80098E9C(Vec40 *v);
Vec40 *func_800996D4(Vec40 *out, int a, Vec40 *v);
void func_8009975C(Vec40 *d, Vec40 *s, int k);
Vec40 *func_800997D0_40(Vec40 *v, Vec40 *a) asm("func_800997D0");
// func_800998D0 returns its destination; func_80062440 was built against a void declaration
void func_800998D0_40(Vec40 *d, Vec40 *a, Vec40 *b) asm("func_800998D0");
void func_8002659C(Obj40 *o);
void func_800673DC(Obj40 *o);
void func_800672F0(Obj40 *o);
void func_80061284(Ply40 *p);
void func_80062440(Ply40 *p);
void func_800627B8(Ply40 *p);
void func_800627C0(Ply40 *p, int b);
int func_800627D8(Ply40 *p);
int func_800627E4(Ply40 *p);
extern int D_800D60FC;
extern int D_800C7570;
void func_80034D14(void *o, int a);
void func_800354D0(void *v, Shp40 *s);
void func_80099DA0(Vec40 *d, Vec40 *s, int k);
void TrackStart(void *s, void *a, int t, void *b);
void TrackPlay(void *s, int t);
Vec40 *func_800997A4(Vec40 *d, Vec40 *s);
void AnimSetAnglesListed(void *a, Seq40 *s, int n, int *t);
void func_80062098(Bike40 *p, int dt);
}

static inline void VecSet40(Vec40 *v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void VecZero40(Vec40 *v) {
    v->z = 0;
    v->y = 0;
    v->x = 0;
}

static inline void SVecZero40(short *v) {
    v[2] = 0;
    v[1] = 0;
    v[0] = 0;
}

static inline void VecCopyL40(Vec40 *d, Vec40 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

/* Two animations' frames set. */
void func_80061484(Anim40 *a, int f, int g) {
    func_8006139C(a, f);
    func_8006139C(a + 1, g);
}

void func_800614C0(Ply40 *p, int i) {
    func_80061510(p, p->m_378[i].m_318);
}

void func_80061510(Ply40 *p, Cobjet *o) {
    func_80061540(o, 2, p->m_378->m_0C->m_114);
}

/* An object's n parts set from a list. */
void func_80061540(Cobjet *o, int n, int *parts) {
    int i;

    if (func_800178DC(o, n)) {
        for (i = 0; i < n; i++) {
            o->m_38[i] = parts[i];
        }
        o->m_04 &= ~0x12;
    }
}

// A vector of the model m at byte offset off
#define MVEC40(m, off) ((Vec40 *)((u8 *)(m) + (off)))

/* The wheels' and parts' positions for the flags (1, 2, 4, 8) kept for the
 * next frame, then the parts' two-bone chains (the channels at 0x580, 0x680,
 * 0x200 and 0x300) solved and turned. */
void AnimSolveChains(void *x, Holder40 *o, int f) {
    int f1 = f & 1;
    int f2, f4, f8;

    if (f1) {
        VecCopyL40(MVEC40(o->m_08, 0x5D4), MVEC40(o->m_08, 0x59C));
        VecCopyL40(MVEC40(o->m_08, 0x654), MVEC40(o->m_08, 0x61C));
        VecCopyL40(MVEC40(o->m_08, 0xDD4), MVEC40(o->m_08, 0x89C));
    }
    f2 = f & 2;
    if (f2) {
        VecCopyL40(MVEC40(o->m_08, 0x6D4), MVEC40(o->m_08, 0x69C));
        VecCopyL40(MVEC40(o->m_08, 0x754), MVEC40(o->m_08, 0x71C));
        VecCopyL40(MVEC40(o->m_08, 0xE54), MVEC40(o->m_08, 0x91C));
    }
    f4 = f & 4;
    if (f4) {
        VecCopyL40(MVEC40(o->m_08, 0x254), MVEC40(o->m_08, 0x21C));
        VecCopyL40(MVEC40(o->m_08, 0x2D4), MVEC40(o->m_08, 0x29C));
        VecCopyL40(MVEC40(o->m_08, 0xED4), MVEC40(o->m_08, 0x99C));
    }
    f8 = f & 8;
    if (f8) {
        VecCopyL40(MVEC40(o->m_08, 0x354), MVEC40(o->m_08, 0x31C));
        VecCopyL40(MVEC40(o->m_08, 0x3D4), MVEC40(o->m_08, 0x39C));
        VecCopyL40(MVEC40(o->m_08, 0xF54), MVEC40(o->m_08, 0xA1C));
    }
    D_800CB420 = 1;
    if (f1) {
        IkSolveTwoBones((u8 *)o->m_08 + 0x580, 8);
    }
    if (f2) {
        IkSolveTwoBones((u8 *)o->m_08 + 0x680, 8);
    }
    if (f4) {
        IkSolveTwoBones((u8 *)o->m_08 + 0x200, 8);
    }
    if (f8) {
        IkSolveTwoBones((u8 *)o->m_08 + 0x300, 8);
    }
    if (f1) {
        IkTurnTwoBones((u8 *)o->m_08 + 0x580, 8);
    }
    if (f2) {
        IkTurnTwoBones((u8 *)o->m_08 + 0x680, 8);
    }
    if (f4) {
        IkTurnTwoBones((u8 *)o->m_08 + 0x200, 8);
    }
    if (f8) {
        IkTurnTwoBones((u8 *)o->m_08 + 0x300, 8);
    }
    D_800CB420 = 2;
}

// The bike's animation at 0x328, drawn through a pointer to member
struct Anim40d {
    short m_00;
    short m_02; // the pass being drawn
    void *m_model;
    u8 m_08[0x1F];
    u8 m_clutAdd;
    int m_color;                        // its colour
    void (Anim40d::*m_draw)(MATRIX *m); // how it is drawn
    s8 m_34;                            // drawn twice

    void Draw(MATRIX *m) __asm__("AnimDrawKind1Lit");
    void DrawShadow(MATRIX *m) __asm__("AnimDrawKind1");
};
typedef void (Anim40d::*Draw40)(MATRIX *m);
// The bike's model object as BikeDraw sees it
struct Obj40d {
    u8 m_00[0x34];
    MATRIX *m_34;
    short *m_38; // the models by detail
    u8 m_3C[0xB];
    u8 m_47;
    int m_48; // its colour
};
// A player (0x568 bytes) as BikeDraw sees it
struct Bk40 {
    union {
        struct {
            unsigned m_b0 : 1;
            int m_kind : 5;
        } m_bits;
        u8 m_00b[2];
    };
    u8 m_04[4];
    u16 m_08;
    short m_0A;
    u8 m_0C[0x24];
    Obj40d *m_30;
    u8 m_34[0xC];
    s8 m_40;
    u8 m_41[0x263];
    MATRIX m_2A4;
    u8 m_2C4[0x64];
    Anim40d m_328;
    u8 m_360[0x7C];
    s8 m_3DC;
    u8 m_3DD[0x18B];
};
struct Race40d {
    int m_00;
    u8 m_04[4];
    int m_08;
    u8 m_0C[0x2DC];
    Bk40 m_2E8[5];
    u8 m_1DF0[0x34];
    s8 m_1E24;
    u8 m_1E25[6];
    s8 m_1E2B;
};
struct Lod40 {
    u8 m_00[0x290];
    int m_290[1][2];
    Anim40 m_298[2][2];
};
struct Gm40 {
    u8 m_00[0x304];
    int m_304; // the shadows on
    u8 m_308[0x70];
    Race40d *m_378;
    u8 m_37C[0x68];
    Lod40 *m_3E4;
};
struct Spr40 {
    int m_00;
    int m_04;
    u8 m_08[0xC];
    MATRIX *m_14;
};
extern "C" {
extern Draw40 gAnimDrawByKind_40[] asm("gAnimDrawByKind");
extern Spr40 D_800CBCA0_40 asm("D_800CBCA0");
extern MATRIX *D_800CBCB4; // its matrix, stored directly
extern int D_800CAE90;
extern int D_800CC2A8[]; // the clut, read as an array
int func_8006FD98(int *t);
void AnimSetModel(Anim40d *a, int m);
void AnimPoseMatrices(Anim40d *a, MATRIX *m);
void AnimPositions(Anim40d *a);
void func_8007F000(Spr40 *s);
long *func_800995C4_40(long *v, int len) asm("func_800995C4");
void BikeDraw(Gm40 *p, int x, Bk40 *b, MATRIX *eye, int noAnim, int mode, int draw);
}

static inline int Kind40(Bk40 *b) {
    int k = b->m_bits.m_kind;

    return k;
}

static inline Bk40 *Player40(Race40d *r, int i) {
    Bk40 *e;

    if (i < 0) {
        e = 0;
    } else {
        e = &r->m_2E8[i];
    }
    return e;
}

// The identity, row by row
static inline void IdentMat40(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][1] = 0x1000;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][2] = 0x1000;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

static inline int Colour40(Gm40 *p, Bk40 *b) {
    int c = 0x808080;

    if ((unsigned int)(p->m_378->m_08 - 5) < 2) {
        int k = func_80063A30((Obj40 *)b->m_30) & 7;

        switch (k) {
        case 7:
            c = 0x6A797E;
            break;
        case 6:
            c = 0x346A7C;
            break;
        }
    }
    return c;
}

// a - b, all six loads first
static inline Vec40 *VecSub40(Vec40 *d, Vec40 *a, Vec40 *b) {
    long ax = a->x;
    long ay = a->y;
    long az = a->z;
    long bx = b->x;
    long by = b->y;
    long bz = b->z;

    ax -= bx;
    ay -= by;
    az -= bz;
    d->x = ax;
    d->y = ay;
    d->z = az;
    return d;
}

static inline Anim40 *Anims40(Anim40 (*a)[2], int s) {
    return a[s];
}

#ifdef NON_MATCHING
// Registers only: D_800CC2A8's value and 0x9E swap $v1 and $a0 (4 off).
/* A bike drawn: its animation through its pointer to member (twice with a
 * shadow), or its model alone. */
void BikeDraw(Gm40 *p, int x, Bk40 *b, MATRIX *eye, int noAnim, int mode, int draw) {
    int on = 1;
    Anim40d *a = &b->m_328;
    int f, n, kind, lod;

    gAnimDrawByKind_40[1] = p->m_304 ? &Anim40d::DrawShadow : &Anim40d::Draw;
    f = b->m_08 & 7;
    n = b->m_0A;
    kind = Kind40(b);
    lod = 0;
    if (kind == 3) {
        Race40d *r;

        do {
            r = p->m_378;
        } while (0);
        on = 0;
        if (b == Player40(r, r->m_1E2B)) {
            if (func_8006FD98(&D_800CAE90) || b->m_00b[1] == kind) {
                r = p->m_378;
                if ((r->m_00 & 0x100) || (r->m_00 == 2 && Player40(r, r->m_1E24)->m_40 >= 0)) {
                    on = 1;
                }
            }
        }
    }
    if (on) {
        MATRIX out, r1, m6;
        Vec40 d;

        r1 = *b->m_30->m_34;
        m6 = *(MATRIX *)((u8 *)eye + 0x60);
        func_80098674(&m6, &r1, &out);
        {
            Vec40 *mt, *et;

            mt = (Vec40 *)r1.t;
            et = (Vec40 *)m6.t;
            VecSub40(&d, mt, et);
        }
        func_8009887C((long *)&d, out.t);
        func_800995C4_40(out.t, 0x100);
        if (Kind40(b) == 1) {
            if (p->m_378->m_00 & 0xA8) {
                mode = 2;
            } else {
                mode = 3;
            }
        }
        if ((unsigned int)(mode - 2) < 2) {
            int sel = mode == 2;

            AnimSetModel(a, p->m_3E4->m_290[lod][sel]);
            func_80061484(Anims40(p->m_3E4->m_298, sel), n, f);
            a->m_clutAdd = f;
            IdentMat40(&r1);
            AnimPoseMatrices(a, &r1);
            if (!noAnim) {
                AnimPositions(a);
                if (b->m_3DC) {
                    AnimSolveChains(p, (Holder40 *)a, b->m_3DC);
                }
            }
            if (draw) {
                Spr40 *spr;

                a->m_color = Colour40(p, b);
                D_800CBCA0 = 0x9E;
                D_800CBCA4 = D_800CC2A8[0];
                spr = (Spr40 *)&D_800CBCA0;
                if (p->m_304) {
                    D_800CBCB4 = b->m_30->m_34;
                    func_8007F000(spr);
                }
                if (a->m_34) {
                    a->m_02 = 1;
                    {
                        MATRIX *po = &out;
                        (a->*a->m_draw)(po);
                    }
                    {
                        MATRIX *po = &out;

                        r1 = b->m_2A4;
                        m6 = *(MATRIX *)((u8 *)eye + 0x60);
                        func_80098674(&m6, &r1, po);
                        {
                            Vec40 *mt, *et;

                            mt = (Vec40 *)r1.t;
                            et = (Vec40 *)m6.t;
                            VecSub40(&d, mt, et);
                        }
                        func_8009887C((long *)&d, po->t);
                        func_800995C4_40(po->t, 0x100);
                        if (p->m_304) {
                            spr->m_14 = &r1;
                            func_8007F000(spr);
                        }
                        a->m_02 = 2;
                        (a->*a->m_draw)(po);
                    }
                } else {
                    a->m_02 = 0;
                    {
                        MATRIX *po = &out;
                        (a->*a->m_draw)(po);
                    }
                }
            }
        } else {
            int i;
            int c;
            Obj40d *o;

            D_800C8904 = 0;
            i = lod * 2 + mode;
            c = Colour40(p, b);
            b->m_30->m_48 = c;
            b->m_30->m_47 = f;
            o = b->m_30;
            D_800C88FC = o->m_47 << 24;
            func_8007C354(D_800C8C68->m_items[o->m_38[i]], o->m_34);
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_40", BikeDraw);
#endif

// A short vector widened, all three loads first
static inline void SVecToVec40(Vec40 *d, short *s) {
    int x = s[0];
    int y = s[1];
    int z = s[2];

    d->x = x;
    d->y = y;
    d->z = z;
}

static inline void SetTrans40(Mat40 *m, Vec40 *v) {
    int x = v->x;
    int y = v->y;
    int z = v->z;

    m->t.x = x;
    m->t.y = y;
    m->t.z = z;
}

#ifdef NON_MATCHING
// Scheduling only (12 off): func_800997A4's $a1 in its delay slot, and the copy from w with its three loads first (the original stores x before loading y and z). The crash state is re-read through its byte field (its sign extension), the shape's position copied field by field; two calls in do { } while (0), the translation set through an inline taking the matrix (offsets from it in $s0), and the timeline's address in a local before the first call.
void func_80062098(Bike40 *p, int dt) {
    Vec40 t, u, w, y, x;
    int done = 0;

    if (p->m_188) {
        p->m_189 = 1;
        func_800623DC((Ply40 *)p);
    }
    if (p->m_189) {
        func_80034D14(p->m_190, dt);
        func_800354D0(p->m_190, p->m_30->m_34);
        VecCopyL40(&p->m_30->m_78, &p->m_30->m_64);
        {
            Obj40 *o = p->m_30;

            Shp40 *s = o->m_34;
            int tx = s->m_14.x;
            int ty = s->m_14.y;
            int tz = s->m_14.z;

            t.x = tx;
            t.y = ty;
            t.z = tz;
            VecCopyL40(&o->m_64, &t);
        }
        if (!p->m_360 || p->m_189 == -1 || p->m_2FD) {
            s8 *q = p->m_2F8;

            p->m_2FD = 0;
            if (q) {
                int k = -1;

                if (*q != -1) {
                    k = *q;
                    p->m_2F8 = q + 1;
                }
                if (p->m_189 == -2) {
                    p->m_189 = -3;
                }
                if (p->m_189 == -1) {
                    Seq40 *sq = &p->m_370;
                    u8 *g;

                    p->m_189 = -2;
                    SVecToVec40(&u, sq->m_10 + 8);
                    g = p->m_360b;
                    func_80099DA0(&t, &u, 12 - p->m_32C->m_1C);
                    TrackStart(g, p->m_3E0[k], D_800D60FC, 0);
                    TrackPlay(g, D_800D60FC);
                    p->m_3C4 = sq;
                    SVecToVec40(&w, sq->m_10 + 8);
                    func_80099DA0(&u, &w, 12 - p->m_32C->m_1C);
                    do {
                        func_800997A4(&x, &u);
                    } while (0);
                    func_80099898((Vector3 *)&y, (Vector3 *)&x, (Vector3 *)&t);
                    {
                        Mat40 *mt = &p->m_2A4;

                        func_80098768((MATRIX *)mt, (long *)&y, (long *)&w);
                        do {
                            func_800997D0((long *)&w, (long *)&p->m_2A4.t);
                        } while (0);
                        VecCopyL40(&p->m_278, &w);
                        SetTrans40(mt, &p->m_278);
                    }
                    AnimSetAnglesListed(p->m_328, p->m_3C4, 0x18, &D_800C7570);
                    VecSet40(&p->m_330->m_128, 0, 0, 0);
                } else if (k >= 0) {
                    TrackStart(p->m_360b, p->m_3E0[k], D_800D60FC, p->m_2E4->m_3C4);
                } else {
                    done = 1;
                }
            }
        }
    }
    if (done) {
        p->m_189 = 0;
        p->m_18A = 1;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_40", func_80062098);
#endif

void func_800623DC(Ply40 *p) {
    u8 *q;

    p->m_318 = 0;
    p->m_321 = p->m_320;
    p->m_320 = 0;
    p->m_323 = p->m_322;
    p->m_322 = 0;
    q = (u8 *)p->m_30;
    func_80034D60(p->m_190, q + 0x11C, *(int *)(q + 0x220), *(s8 *)(q + 0x158), p, p->m_304);
    p->m_3D8 = 0;
}

// The bike back on the track: at its start in the race's state 5, else on
// the camera's track at its point, turned along it
void func_80062440(Ply40 *b) {
    Obj40 *m;
    int ok;

    b->m_318 = 0;
    b->m_320 = b->m_321;
    b->m_322 = b->m_323;
    func_80036850(b->m_190);
    m = b->m_30;
    if (*(s8 *)&m->m_59) {
        Game40 *g = D_800C5E14;

        ok = 0;
        if (g->m_378->m_10->m_52C == 5) {
            VecCopyL40(&m->m_64, &b->m_548);
            *(Rot40 *)b->m_30->m_70 = b->m_554;
            if (!b->m_540) {
                m->m_52A = 0;
            }
        } else if (g) {
            Cam40 *c = g->m_3EC;

            if (c && func_8001B76C(c) && c->m_24) {
                int k = m->m_1F8;
                int sg = m->m_1F4;

                if (!k && sg == 1) {
                    k = 1;
                }
                if (k >= 0) {
                    TSeg40 *e = &c->m_28[sg];
                    Vec40 v, d, q, t, t2, r;

                    v = e->m_04[k].m_00;
                    VecCopyL40(&b->m_30->m_64, &v);
                    ok = 1;
                    if (k > 0) {
                        q = e->m_04[k - 1].m_00;
                        func_800998D0_40(&t, &v, &q);
                        VecCopyL40(&d, &t);
                    } else if (!k) {
                        q = e->m_04[1].m_00;
                        func_800998D0_40(&t2, &q, &v);
                        VecCopyL40(&d, &t2);
                    }
                    func_80098E9C(&d);
                    if (b->m_44) {
                        Vec40 *pt = &t;

                        q.y = 0;
                        q.x = d.z;
                        q.z = -d.x;
                        func_800996D4(&r, b->m_44 * 3, &q);
                        func_8009975C(pt, &r, 2);
                        VecCopyL40(&q, &t);
                        func_800997D0_40(&b->m_30->m_64, &q);
                    }
                    {
                        int a = D_800B8884[(d.z + 0x1000) >> 1];

                        if (d.x < 0) {
                            a = -a;
                        }
                        b->m_30->m_70[0] = 0;
                        b->m_30->m_70[1] = a;
                        b->m_30->m_70[2] = 0;
                    }
                }
            }
        }
        func_8002659C(m);
        if (ok && D_800C5E14) {
            b->m_30->m_61 = 1;
        }
    } else {
        func_800673DC(m);
        func_800672F0(m);
    }
    func_80061284(b);
}

void func_800627B8(Ply40 *p) {
    p->m_3E8 = 0;
}

void func_800627C0(Ply40 *p, int b) {
    p->m_3E8 |= 1 << b;
}

int func_800627D8(Ply40 *p) {
    return p->m_3E8 != 0;
}

/* The first bit waiting, cleared with the others; -1 if none. It tests
 * bit 0 every time round: the original's. */
int func_800627E4(Ply40 *p) {
    int r = -1;
    int i;

    if (p->m_3E8) {
        for (i = 0; i < 8; i++) {
            if (p->m_3E8 & 1) {
                r = i;
                p->m_3E8 = 0;
                break;
            }
        }
    }
    return r;
}

extern "C" {
struct Mode40 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
void func_80099898_40(Vec40 *out, Vec40 *a, Vec40 *b) asm("func_80099898");
void func_80022D20(Vec40 *a, Vec40 *b);
int func_80099C20(Vec40 *a, Vec40 *b, int s);
Vec40 *func_80099834(Vec40 *v, Vec40 *a);
void func_800995C4(Vec40 *v, int k);
void func_80067230(Obj40 *o, Vec40 *v, int f);
void func_80030AB0(Obj40 *o, Vec40 *v, int f);
void func_80062828(Bike40 *b, Vec40 *p, Vec40 *q, Obj40 *o);
}

/* Two bikes' models hitting: their speeds along the line between them traded (o, the other
 * bike's model, may be null: a wall), cut when they're fast, and each pushed. The struct copies
 * are the original's mix: VecCopyL40 where its loads go to $v0-$a3, plain assignments (block
 * moves through $t2-$t5) for the others. hit's 0 is set after the first cross product, and f's
 * address is taken into pf after the first dot product, so it's in $s1 before the call. */
void func_80062828(Bike40 *b, Vec40 *p, Vec40 *q, Obj40 *o) {
    Vec40 u;  // 0x10
    Vec40 c;  // 0x20
    Vec40 d;  // 0x30
    Vec40 a;  // 0x40
    Vec40 h;  // 0x50
    Vec40 f;  // 0x60
    Vec40 e;  // 0x70
    Vec40 g;  // 0x80
    Vec40 g2; // 0x90
    Obj40 *m;
    int hit;
    int hit2;
    int s;
    int t;
    int k;
    int dv;
    Vec40 *pf;

    m = b->m_30;
    VecCopyL40(&u, &m->m_11C);
    func_80099898_40(&a, &u, q);
    hit = 0;
    VecCopyL40(&c, &a);
    VecCopyL40(&d, &a);
    func_80022D20(&a, &d);
    VecCopyL40(&d, &a);
    func_80098E9C(&d);
    k = func_80099C20(&u, &d, 12);
    pf = &f;
    func_800996D4(&e, -k, &d);
    func_8009975C(pf, &e, 0x1000);
    VecCopyL40(&a, &f);
    k = func_80099C20(q, &d, 12);
    func_800996D4(&g, -k, &d);
    func_8009975C(&f, &g, 0x1000);
    VecCopyL40(&h, &f);
    f = c;
    func_80098E9C(&f);
    s = func_80099C20(&u, &f, 12);
    t = func_80099C20(q, &f, 12);
    hit2 = 0;
    dv = s - t;
    if ((u32)(b->m_2C->m_3EC - 5) < 2) {
        if (dv > 0x8000 && dv > s / 4) {
            hit = 1;
        } else if (dv < -0x8000 && dv < -s / 4) {
            hit2 = 1;
        }
    } else if (o) {
        if (m->m_10C > 0x8000 || o->m_10C > 0x8000) {
            if ((dv < 0 ? -dv : dv) > 0x5000) {
                hit = 1;
                hit2 = 1;
            }
        }
    }
    if (o) {
        if (m->m_10C > 0xA000 || o->m_10C > 0xA000) {
            dv /= 2;
        }
    }
    s -= dv;
    t += dv;
    k = 0xAAA;
    if (D_800C5E14->m_378->m_10->m_52C == 3 || D_800C5E14->m_378->m_10->m_52C == 7) {
        k = 0xE00;
    }
    if (dv > 0 && !hit) {
        s = MULSHIFT(s, k, 12);
    } else if (dv < 0 && !hit2) {
        t = MULSHIFT(t, k, 12);
    }
    if (t < s) {
        if (s < 0x2000) {
            s = 0x2000;
        }
    } else if (t < 0x2000) {
        t = 0x2000;
    }
    if (o) {
        func_800998D0_40(&e, &m->m_64, &o->m_64);
        func_80098E9C(&e);
        func_800997D0_40(&a, &e);
        func_80099834(&h, &e);
    }
    e = f;
    func_800995C4(&e, s);
    g2 = f;
    func_800995C4(&g2, t);
    func_800997D0_40(&a, &e);
    func_800997D0_40(&h, &g2);
    if (*(s8 *)&m->m_59 == 0) {
        func_80067230(m, &a, hit);
    } else {
        func_80030AB0(m, &a, hit);
    }
    if (o) {
        if (*(s8 *)&o->m_59 == 0) {
            func_80067230(o, &h, hit2);
        } else {
            func_80030AB0(o, &h, hit2);
        }
    }
}

/* Whether b is within w of a, on the same segment of the track. */
int func_80062CF4(Ply40 *a, Ply40 *b, Trk40 *t, int w) {
    int sa;
    int pa;
    int sb;
    int pb;
    int len;
    int d;
    int r = 0;
    Obj40 *ob = b->m_30;

    func_8006348C(a->m_30, &sa, &pa);
    func_8006348C(ob, &sb, &pb);
    len = t->m_28[sa].m_00;
    d = (pa - w / 2 + len) % len;
    if (sa == sb && pb >= d) {
        r = pb < d + w;
    }
    return r;
}

/* The four lists sorted, the first time. */
void func_80062DB4(void) {
    u32 i;

    if (++D_800CB418 == 1) {
        for (i = 0; i < 4; i++) {
            qsort((&D_800C75D4)[i * 2], (&D_800C75D8)[i * 2], 4, func_8006095C);
        }
    }
}

/* The constructor. */
Obj40 *func_80062E40(Obj40 *o) {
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
void func_80062EEC(Obj40 *o, int f) {
    o->m_50 = &D_800C766C;
    if (o->m_220) {
        func_8001A63C(o->m_220, 3);
        o->m_220 = 0;
    }
    if (o->m_224) {
        func_8001A63C(o->m_224, 3);
        o->m_224 = 0;
    }
    if (o->m_228) {
        func_8001A63C(o->m_228, 3);
        o->m_228 = 0;
    }
    if (o->m_22C) {
        func_8001A63C(o->m_22C, 3);
        o->m_22C = 0;
    }
    if (o->m_230) {
        func_8001A63C(o->m_230, 3);
        o->m_230 = 0;
    }
    CobjetDtor40((Cobjet *)o, f);
}

#ifdef NON_MATCHING
// The first stores: the original sets the constant 10000 in $v0 and the first vector's address after
/* Everything moving reset. */
void func_80062FB4(Obj40 *o) {
    o->m_EC = o->m_E8 = 10000;
    o->m_108 = 0;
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
    func_8001D07C(o->m_1B4);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_40", func_80062FB4);
#endif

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
        o->m_150 = func_80063A30(o);
    } else {
        o->m_150 = 0;
    }
}

void func_80063250(Obj40 *o) {
    int v;
    int i;
    short *t;
    int s;

    o->m_F4 = (o->m_110 - o->m_114) / D_800D6100;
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

// func_80099DCC returns its destination, but this caller was built against a void declaration
// (with the pointer return, the last copy's $v0 and $v1 swap)
void func_80099DCC_void(Vector3 *d, Vector3 *s, int k) __asm__("func_80099DCC");

/* 0x84 = ((0x64 - 0x78) * (D_800D6130 >> 6)) >> 6, per component. */
void func_80063398(Obj40 *o) {
    Vector3 c;
    Vector3 b;
    Vector3 a;
    Vector3 *pa = &a;
    Vector3 *pb = &b;

    func_800998D0(pa, (Vector3 *)&o->m_64, (Vector3 *)&o->m_78);
    func_80099718(pb, pa, D_800D6130 >> 6);
    func_80099DCC_void(&c, pb, 6);
    VecCopyL40(&o->m_84, (Vec40 *)&c);
}
