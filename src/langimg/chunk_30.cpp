#include "common.h"

/* A file of the race module's (docs/source_files.md): from func_8004C1BC (the
 * old chunk_29's tail) to func_8004F0C4. Its data is 0x800C6518-0x800C66EC. */
#include "match.h"
#include "psyq.h"
#include "langimg/vecmath.h"
#include "langimg/display.h"
#include "langimg/timer.h"
#include "langimg/frustum.h"
#include "langimg/mr3.h"
#include "langimg/font.h"
#include "langimg/screen.h"
#include "langimg/strutil.h"
#include "langimg/loading.h"
#include "langimg/gamestate.h"
#include "langimg/cobjet.h"
#include "langimg/vtable.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: the race's cameras
 * (docs/matching/issue-31-langimg-chunk30.md). */

extern "C" {
// A bike's model (chunk_35's Body35)
struct Body30 {
    u8 m_00[0x34];
    MATRIX *m_34; // its matrix
    u8 m_38[0x20];
    s8 m_58; // the camera's kind of view
    u8 m_59[0xB];
    Vector3 m_64; // its position
    SVECTOR m_70; // its angles
    u8 m_78[0x78];
    short m_F0;
    u8 m_F2[2];
    int m_F4;
    u8 m_F8[0x14];
    int m_10C; // its speed
    int m_110;
    u8 m_114[8];
    Vector3 m_11C;
    u8 m_128[0x10];
    Vector3 m_138; // its heading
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
// A camera: its matrix and its position
struct Cam30 {
    MATRIX m_00;
    u8 m_20[0xC0];
    Vector3 m_E0; // its position last frame
    Vector3 m_EC; // its speed
    Vector3 m_F8;
    Vector3 m_104;
    Vector3 m_110;
    Vector3 m_11C; // where it looks at
    Vector3 m_128;
    u8 m_134[0xC];
    int m_140; // its two angles
    int m_144;
    Vector3 m_148; // its offset (vz at 0x150)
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
// An entry's bike, as chunk_30 reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX)
#define BIKE30(e) ((Body30 *)(e)->m_bike)
// A camera's path
struct Path30 {
    u8 m_00[0xC];
    Vector3 m_0C;
    u8 m_18[0x50];
    short m_68; // the angle
    short m_6A, m_6C;
    short m_6E;
    short m_70, m_72, m_74;
};

void CockpitAngles(SVECTOR *a, SVECTOR *b, short *c);

extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)

int func_8004C9D0(CModuleMr3 *o, int i);
int func_8004CB5C(CModuleMr3 *o, int i);
void func_8004CD5C(CModuleMr3 *o, int i);
void func_8004CEFC(CModuleMr3 *o, int i);
void func_8004D068(CModuleMr3 *o, int i);
void func_8004D300(CModuleMr3 *o, int i);
void func_8004D734(CModuleMr3 *o, int i);
void func_8004E99C(CModuleMr3 *o, int i);
void CockpitPlaceCamera(void *v, RaceEntry *b, Cam30 *c);
// chunk_31's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_31_30(MATRIX *m, short *a) asm("MatRotationSV_31");
void func_80078458(Cam30 *c, Vector3 *at);

void func_8004D560(CModuleMr3 *o, int i);
void func_8004EE10(CModuleMr3 *o, int i);
void func_8004F0C4(CModuleMr3 *o, int i);
}

// What the code from func_8004C1BC to func_8004D300 (the old chunk_29's tail) declares

void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)

/* Classes on Cobjet and CName, their globals (docs/matching/issue-30-langimg-chunk29.md) */

extern "C" {
struct Tab29 {
    u8 m_00[0x3F8];
    int m_3F8[2];
    int m_400[2];
    int m_408[2];
    int m_410[2];
    int m_418[2];
    int m_420[2];
    int m_428[2];
};
// An object on Cobjet: its vtable at 0x50
// An object on CName: its flags at 4, its vtable at 8
// A global object's vtable, at 0x10
extern int D_800CB2D0;             // how many times constructed
extern int D_800C6488, D_800C64B0; // vtables
extern int D_800C6508;             // a vtable
// module.h's gModuleRunner declared small (an int): its address is one la, as chunk_26's
void func_8004C3FC(Tab29 *t, int i, int a, int b, int c);
void func_8004C420(Tab29 *t, int i, int v);
// A player's state
struct Ply29 {
    MATRIX m_00; // its view
    u8 m_20[0xD8];
    Vector3 m_F8; // where it looks from
    u8 m_104[0x18];
    Vector3 m_11C;
    u8 m_128[0x18];
    int m_140;
    int m_144;
    u8 m_148[8]; // with m_150, a vector (func_8004CEFC)
    int m_150;
    int m_154; // a choice, 0 to 5
    u8 m_158[0x38];
    int m_190;
};
// An entry's m_28, its m_31C and its two flag bytes at 0x188 as one, as chunk_29 reads them
#define LP29(e) ((Lp29 *)(e)->m_28)
#define VIEW29(e) ((int *)(e)->m_31C)
#define FLAGS188_29(e) (*(u16 *)&(e)->m_188)
struct Lp29 {
    u8 m_00[0xC];
    s8 m_0C;
};
struct Cur29 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x2C];
    MATRIX *m_34;
    u8 m_38[0x24];
    int m_5C; // its target, or -1
    u8 m_60[0x1C0];
    int m_220;
};
// The scene's objects
struct Objs29 {
    void **m_00;
};
extern int *D_800CB2F8;
extern char *D_800C9E94; // a table of names
void func_80054744(CModuleMr3 *g, char *s, int t, int i, int a, int c, int d);
int func_8004C1BC(CModuleMr3 *g, int i, int k);
// A bike's model: its matrix at 0x34
struct Body29 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x21];
    s8 m_59;
    u8 m_5A[0x3BD];
    u8 m_417;
};
extern int *D_800CB2F4;
void CockpitResetPose(int *a, RaceEntry *b);
void *func_8008C500(int a, CModuleMr3 *g, int b, RaceEntry *k, void *e);
void *func_8008C678(int a, CModuleMr3 *g, Vector3 *v, int n);
void func_8008BCB0(void *c, Ply29 *p, Body29 *m, RaceEntry *b, Vector3 *v, CModuleMr3 *g);
int func_8004CB5C(CModuleMr3 *g, int i);
void func_8004F0C4(CModuleMr3 *g, int i);
void func_80078280(Ply29 *p);
void func_8004C4E4(CModuleMr3 *g, int i, int c);
void func_8004C764(CModuleMr3 *g, int i);
void func_8004C38C(CModuleMr3 *g);
void func_8004C7EC(CModuleMr3 *g);
void func_8004C430(CModuleMr3 *g, int i);
void func_8004CD5C(CModuleMr3 *g, int i);
void func_8004CEFC(CModuleMr3 *g, int i);
void func_80078458_29(Ply29 *p, Vector3 *at) asm("func_80078458");
extern int D_800CB2F0;
void func_8004FE38_29(void *a, Ply29 *p, int c) asm("func_8004FE38");
// A scale's four weights for each of its kinds, and its sizes
void func_8004C870(CModuleMr3 *g, int i, RaceEntry *b);
extern int D_800CB3BC;
int func_80052120(int a);
int func_8004C9D0(CModuleMr3 *g, int i);
}

extern "C" {
// A player of the race (8 bytes)
struct Seat29 {
    u8 m_00; // its colour
    u8 m_01[3];
    int m_04; // 1 a player, 3 a computer's, 2 a ghost, 0 none
};
extern Seat29 gGameSeats[1]; // 5 of them, declared 8 bytes long (-G8: the index added first)
extern u8 D_800D5F50[8];     // a colour by seat, 4 bytes each, declared 8 bytes long
extern int D_800D5F34, gGameTrack, D_800D5F3C, gGameMode, D_800D5F44, D_800D5F48;
}

extern "C" {
// chunk_31's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_31_29(void *a, short *v) asm("MatRotationSV_31");
void func_8004D300(CModuleMr3 *g, int i);
}

static inline s8 *Picks29(CModuleMr3 *g) {
    return g->m_470;
}

int func_8004C1BC(CModuleMr3 *g, int i, int k) {
    Display *r = DisplayTableGetDisplay(&gDisplayTable, g->m_display);
    s8 *pk = Picks29(g) + i;
    RaceEntry *b;

    if (*pk != (s8)-1) {
        b = &g->m_race->m_entries[*pk];
        b->m_43 = -1;
        b->m_38 = 0x110;
    }
    *pk = k;
    g->m_468[i] = -1;
    if (k >= 0) {
        Screen *e;

        b = &g->m_race->m_entries[k];
        e = ScreenListGet(&r->m_screens, g->m_BC[i]);
        if (e && e->m_48) {
            b->m_43 = i;
            b->m_38 = e->m_4C;
        } else {
            b->m_38 = 0x110;
        }
    } else {
        b = 0;
    }
    if (b) {
        if (b->m_34 != -1) {
            g->m_race->m_1E14[i] = 0;
        } else {
            g->m_race->m_1E14[i] = b->m_34;
        }
        g->m_race->m_1E1C[i] = -1;
        if (g->m_race->m_00 & 0xA8) {
            char buf[2];

            buf[0] = k + '1';
            buf[1] = 0;
            func_80054744(g, buf, 3000, i, 4, 0xFFFF, 4);
        }
    }
    return 1;
}

void func_8004C38C(CModuleMr3 *g) {
    int i;

    for (i = 1; i >= 0; i--) {
        func_8004C764(g, i);
    }
    if (g->m_30C != -1 && !g->m_304) {
        func_8004C4E4(g, 0, g->m_30C);
        g->m_30C = -1;
    }
}

void func_8004C3FC(Tab29 *t, int i, int a, int b, int c) {
    t->m_400[i] = a;
    t->m_408[i] = b;
    t->m_410[i] = c;
}

void func_8004C420(Tab29 *t, int i, int v) {
    t->m_3F8[i] = v;
}

/* The player's choice stepped back (from 0 to 5), unless their bike is busy. */
void func_8004C430(CModuleMr3 *g, int i) {
    if (g->m_kind == 0x10 && !g->m_304) {
        int k = g->m_470[i];
        Race *r = g->m_race;
        RaceEntry *b = 0;

        if (k >= 0) {
            b = &r->m_entries[k];
        }
        if (!FLAGS188_29(b)) {
            Ply29 *p = (Ply29 *)g->m_43C[i];

            if (--p->m_154 < 0) {
                p->m_154 = 5;
            }
            func_8004C4E4(g, i, p->m_154);
        }
    }
}

void func_8004C4E4(CModuleMr3 *g, int i, int c) {
    Ply29 *p = (Ply29 *)g->m_43C[i];
    int k = g->m_470[i];
    Race *r = g->m_race;
    RaceEntry *b = 0;
    int m;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    if (c >= 0) {
        m = 5;
        if (c < 6) {
            m = c;
        }
    } else {
        m = 0;
    }
    p->m_154 = m;
    switch (m) {
    case 1:
        p->m_190 = 0x1AE1;
        b->m_320 = m;
        b->m_322 = 0;
        if (VIEW29(b) && *VIEW29(b) && g->m_race->m_10->m_state != 5 &&
            g->m_race->m_10->m_state != 6) {
            CockpitResetPose(VIEW29(b), b);
            break;
        }
        p->m_154 = 0;
    case 0:
        p->m_190 = 0x1AE1;
        b->m_322 = 1;
        b->m_320 = 0;
        if ((u32)(g->m_race->m_10->m_state - 5) >= 2) {
            break;
        }
        p->m_154 = 5;
    default:
        func_8004C420((Tab29 *)g, i, D_800CB2F8[p->m_154]);
        p->m_190 = D_800CB2F4[p->m_154];
        b->m_320 = 0;
        b->m_322 = 0;
        break;
    case 2:
        func_8004C420((Tab29 *)g, i, D_800CB2F8[2]);
        p->m_190 = D_800CB2F4[2];
        b->m_320 = 0;
        b->m_322 = 0;
        break;
    }
    {
        Body29 *m2 = (Body29 *)b->m_bike;

        if (m2->m_59) {
            m2->m_417 = 0;
        }
    }
    p->m_144 = ((Tab29 *)g)->m_408[i] * 652;
    p->m_150 = -((Tab29 *)g)->m_3F8[i];
    g->m_438[i] = 1;
    if (b->m_189) {
        u8 a = b->m_320;
        u8 d = b->m_322;

        b->m_320 = 0;
        b->m_322 = 0;
        b->m_321 = a;
        b->m_323 = d;
    }
}

void func_8004C764(CModuleMr3 *g, int i) {
    Ply29 *p = (Ply29 *)g->m_43C[i];

    func_80078280(p);
    func_8004C420((Tab29 *)g, i, D_800CB2F8[p->m_154]);
    func_8004C3FC((Tab29 *)g, i, *(int *)((u8 *)g->m_race->m_10 + 0x55C), 0, 0);
}

void func_8004C7EC(CModuleMr3 *g) {
    int i;

    if (DisplayTableGetDisplay(&gDisplayTable, g->m_display)) {
        for (i = 0; i < 2; i++) {
            g->m_488[i].b0 = 0;
            func_8004F0C4(g, i);
        }
    }
}

/* The player's state from their bike: 9 when it can go on, else 7, 8 or 1; 0 when it isn't racing. */
void func_8004C870(CModuleMr3 *g, int i, RaceEntry *b) {
    if (b->m_320) {
        if (((b->m_flags << 26) >> 27) == 1 && b->m_28 && LP29(b)->m_0C && !FLAGS188_29(b)) {
            g->m_430[i] = 9;
        } else {
            g->m_430[i] = 7;
        }
    } else if (b->m_322) {
        if (((b->m_flags << 26) >> 27) == 1 && b->m_28 && LP29(b)->m_0C && !FLAGS188_29(b)) {
            g->m_430[i] = 9;
        } else {
            g->m_430[i] = 8;
        }
    } else if (((b->m_flags << 26) >> 27) == 1) {
        if (b->m_28) {
            if (LP29(b)->m_0C && !FLAGS188_29(b)) {
                g->m_430[i] = 9;
            } else {
                g->m_430[i] = 1;
            }
        }
    } else {
        g->m_474[i] = (int)b->m_bike;
        g->m_430[i] = 0;
    }
}

int func_8004C9D0(CModuleMr3 *g, int i) {
    int r = 1;
    int k = g->m_470[i];
    Race *rc = g->m_race;
    RaceEntry *b = 0;
    int x;
    Cur29 *c;

    if (k >= 0) {
        b = &rc->m_entries[k];
    }
    x = func_80052120(g->m_494);
    if (i == 0 && (c = *(Cur29 **)g->m_464) && (g->m_race->m_1E08 == 1 || (c->m_04 & 0x200))) {
        g->m_430[0] = 3;
    } else if (i == 0 && (g->m_304 || ((D_800CB3BC || x) && !(g->m_race->m_00 & 0xA8) &&
                                       g->m_race->m_00 != 2))) {
        g->m_430[i] = 5;
    } else {
        // A workaround (the permuter): the last test in a do/while (0)
        do {
            if ((g->m_race->m_00 & 0xA8) || i == 0) {
                func_8004C870(g, i, b);
            } else {
                r = 0;
            }
        } while (0);
    }
    return r;
}

// The identity, rows from the diagonal out (chunk_48's IdentMat48)
static inline void IdentMat29(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[1][1] = 0x1000;
    m->m[2][2] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

static inline void ZeroVec29(Vector3 *v) {
    v->vx = v->vy = v->vz = 0;
}

int func_8004CB5C(CModuleMr3 *g, int i) {
    int r = 0;
    int k = g->m_470[i];
    Race *rc = g->m_race;
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &rc->m_entries[k];
    }
    if (b) {
        Body29 *m = (Body29 *)b->m_bike;

        if (m) {
            Ply29 *p = (Ply29 *)g->m_43C[i];
            void *c;
            Vector3 v;

            if (rc->m_sections.m_count) {
                c = func_8008C500(g->m_458, g, gTimerRunTime, b, &rc->m_sections);
            } else {
                int n = 0;

                v = *(Vector3 *)m->m_34->t;
                if (b->m_player.m_on && b->m_3DD >= 26) {
                    n = b->m_3DD - 25;
                }
                c = func_8008C678(g->m_458, g, &v, n);
            }
            if (c) {
                v = *(Vector3 *)m->m_34->t;
                func_8008BCB0(c, p, m, b, &v, g);
                r = 1;
            }
            if (g->m_45C != c) {
                g->m_438[i] = 1;
            }
            g->m_45C = c;
            if (!r) {
                IdentMat29(&p->m_00);
                ZeroVec29(&p->m_F8);
                func_8004C870(g, i, b);
            }
        }
    }
    return r;
}

static inline void VecCopyL29(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

void func_8004CD5C(CModuleMr3 *g, int i) {
    Cur29 *c = ((Cur29 **)g->m_464)[i];
    Ply29 *p = (Ply29 *)g->m_43C[i];
    MATRIX *m = c->m_34;
    Cur29 *a = 0;
    Vector3 v;

    if (c->m_04 & 0x8000) {
        a = c;
    }
    if (a && a->m_5C != -1) {
        int k = a->m_5C;
        Objs29 *objs = (Objs29 *)g->m_74;
        void *o = 0;

        if (k >= 0) {
            o = objs->m_00[k];
        }
        {
            int x = m->t[0];
            int y = m->t[1];
            int z = m->t[2];

            v.vx = x;
            v.vy = y;
            v.vz = z;
        }
        VecCopyL29(&p->m_F8, &v);
        CobjetGetPosition((Cobjet *)o, &v);
        VecCopyL29(&p->m_11C, &v);
        func_80078458_29(p, &v);
    } else {
        p->m_00 = *m;
        p->m_00.t[0] = p->m_00.t[1] = p->m_00.t[2] = 0;
        {
            int x = m->t[0];
            int y = m->t[1];
            int z = m->t[2];

            v.vx = x;
            v.vy = y;
            v.vz = z;
        }
        VecCopyL29(&p->m_F8, &v);
        if (c->m_04 & 0x1000000) {
            func_8004FE38_29(&D_800CB2F0, p, c->m_220);
        }
    }
}

// A vector set, the first and last stores at the stack's offsets
static inline void SetVec29(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// An angle set from ints
static inline void SetSv29(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The player's view turned about y, then about x: a gets the first turn, out the product
static inline void View29(Ply29 *p, MATRIX *a, MATRIX *out) {
    SVECTOR ra;
    MATRIX b;
    SVECTOR rb;

    SetSv29(&ra, 0, p->m_144, 0);
    MatRotationSV_31_29(a, &ra.vx);
    a->t[0] = a->t[1] = a->t[2] = 0;
    SetSv29(&rb, p->m_140, 0, 0);
    MatRotationSV_31_29(&b, &rb.vx);
    b.t[0] = b.t[1] = b.t[2] = 0;
    MatMul(a, &b, out);
    VecRotateGte((Vector3 *)b.t, (Vector3 *)out->t);
}

// A matrix's translation as a vector
static inline Vector3 *MatTrans29(MATRIX *m) {
    return (Vector3 *)m->t;
}

// The eye: the offset turned by m and moved by t, then aimed from v
static inline void Eye29(MATRIX *m, Vector3 *off, Vector3 *t, Vector3 *v, Vector3 *e) {
    Vector3 w;

    VecRotate(m, off, &w);
    VecAdd(&w, t);
    VecAddTo(e, v, &w);
}

/* The player's view turned by the camera's two angles, its eye placed
 * from the camera's offset and the view aimed. */
void func_8004CEFC(CModuleMr3 *g, int i) {
    Ply29 *p = (Ply29 *)g->m_43C[i];
    Tab29 *t = (Tab29 *)g;
    Vector3 v;
    MATRIX out;

    p->m_140 = t->m_400[i];
    p->m_144 = t->m_408[i];
    p->m_150 = -t->m_3F8[i];
    SetVec29(&v, t->m_418[i] << 2, t->m_420[i] << 2, t->m_428[i] << 2);
    {
        MATRIX a;

        View29(p, &a, &out);
        VecAdd(MatTrans29(&out), MatTrans29(&a));
    }
    {
        Vector3 e;
        Vector3 *pe = &e;

        Eye29(&out, (Vector3 *)p->m_148, MatTrans29(&out), &v, pe);
        VecCopyL29(&p->m_F8, &e);
    }
    func_80078458_29(p, &v);
}

// What HudListAddText returns
struct Txt29 {
    u8 m_00[0x3C];
    int m_3C;
};
extern "C" {
extern void *gHud;
extern char D_800C66D8[];
Txt29 *HudListAddText(void *c, int a, char *s, int d, int e, int f, int g);
void func_8004D068(CModuleMr3 *g, int i);
}

// The bodies the players follow
static inline Body29 **Bodies29(CModuleMr3 *g) {
    return (Body29 **)g->m_474;
}

// in turned about y by the player's first angle into o1, then about x by
// the second into out, the translations carried along
static inline void Turn2_29(Ply29 *p, MATRIX *in, MATRIX *o1, MATRIX *out) {
    MATRIX r1;
    SVECTOR s1;
    MATRIX r2;
    SVECTOR s2;

    SetSv29(&s1, 0, p->m_144, 0);
    MatRotationSV_31_29(&r1, &s1.vx);
    r1.t[0] = r1.t[1] = r1.t[2] = 0;
    MatMul(in, &r1, o1);
    VecRotateGte((Vector3 *)r1.t, (Vector3 *)o1->t);
    VecAdd(MatTrans29(o1), MatTrans29(in));
    SetSv29(&s2, p->m_140, 0, 0);
    MatRotationSV_31_29(&r2, &s2.vx);
    r2.t[0] = r2.t[1] = r2.t[2] = 0;
    MatMul(o1, &r2, out);
    VecRotateGte((Vector3 *)r2.t, (Vector3 *)out->t);
    VecAdd(MatTrans29(out), MatTrans29(o1));
}

// v turned by m and moved by t
static inline void Apply29(MATRIX *m, Vector3 *v, Vector3 *t, Vector3 *out) {
    VecRotate(m, v, out);
    VecAdd(out, t);
}

/* The player's view from the body they follow: its matrix turned by the
 * camera's two angles, the eye from the camera's offset, aimed at the
 * body raised by the view's height; with no body, a text box. */
void func_8004D068(CModuleMr3 *g, int i) {
    // The index shifted first, then added to the array's address: written g->m_474 + i,
    // GCC adds 0x474 to the shifted index.
    int k = i << 2;
    u8 *b0 = (u8 *)g->m_474;
    Body29 **pb = (Body29 **)(b0 + k);

    if (*pb) {
        Tab29 *t = (Tab29 *)g;
        Ply29 *p;
        MATRIX r;

        {
            MATRIX m;

            MatRotationYV(&m, (*pb)->m_34);
            r = m;
        }
        p = (Ply29 *)g->m_43C[i];
        p->m_140 = t->m_400[i];
        p->m_144 = t->m_408[i];
        p->m_150 = -t->m_3F8[i];
        {
            MATRIX o2;

            {
                MATRIX o1;

                Turn2_29(p, &r, &o1, &o2);
            }
            {
                Vector3 y, x, w, h;
                Vector3 *px;

                {
                    MATRIX *mm = (*pb)->m_34;
                    int a = mm->t[0];
                    int b = mm->t[1];
                    int c = mm->t[2];

                    px = &x;
                    SetVec29(&x, a, b, c);
                    SetVec29(&y, a, b, c);
                }
                Apply29(&o2, (Vector3 *)p->m_148, MatTrans29(&o2), &w);
                VecAddTo(px, &w, &y);
                VecCopyL29(&p->m_F8, &x);
                SetVec29(&h, 0, p->m_190, 0);
                VecAddTo(&w, &y, &h);
                VecCopyL29(&x, &w);
                VecCopyL29(&p->m_11C, &w);
                func_80078458_29(p, px);
            }
        }
    } else {
        Txt29 *b = HudListAddText(gHud, g->m_C4[i], D_800C66D8, 0x800000, 0x800000, 0xFFFF, 0);

        if (b) {
            b->m_3C = 0x110;
        }
    }
}

// The racer's bike, or 0
static inline RaceEntry *Bike29At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

// A rotation about y (its angle in a local of its own, so the call's
// argument is computed straight into $a1)
static inline void Rot29(MATRIX *r, int y) {
    SVECTOR a;

    a.vx = 0;
    a.vy = y;
    a.vz = 0;
    MatRotationSV_31_29(r, &a.vx);
}

// The matrix turned by half a turn about y into out (through
// MatRotationSV_31_29, r the turn), its translation added to t
static inline void Turn29(MATRIX *m, long *t, MATRIX *out, MATRIX *r) {
    Rot29(r, 0x800);
    r->t[0] = r->t[1] = r->t[2] = 0;
    MatMul(m, r, out);
    VecRotateGte((Vector3 *)r->t, (Vector3 *)out->t);
    VecAdd((Vector3 *)out->t, (Vector3 *)t);
}

void func_8004D300(CModuleMr3 *g, int i) {
    int k = g->m_470[i];
    Body29 *m = 0;
    RaceEntry *b = Bike29At(g->m_race, (s8)g->m_race->m_1E24[k]);

    if (b && (b->m_flags & 0x7E) == 0x42) {
        m = (Body29 *)b->m_bike;
    }
    if (m) {
        long unused[8];
        MATRIX *mm = m->m_34;
        int cs, sn;

        sn = mm->m[0][2];
        cs = mm->m[2][2];
        Ply29 *p = (Ply29 *)g->m_43C[i];
        int l = MathSqrt(sn * sn + cs * cs);

        if (l) {
            l = 0x1000000 / l;
        }
        sn = sn * l >> 12;
        cs = cs * l >> 12;
        p->m_00.m[1][0] = 0;
        p->m_00.m[0][1] = 0;
        p->m_00.m[1][1] = 0x1000;
        p->m_00.m[2][1] = 0;
        p->m_00.m[1][2] = 0;
        p->m_00.m[2][0] = -sn;
        p->m_00.m[0][2] = sn;
        p->m_00.m[0][0] = cs;
        p->m_00.m[2][2] = cs;
        {
            MATRIX out;
            MATRIX r;

            Turn29(&p->m_00, p->m_00.t, &out, &r);
            p->m_00 = out;
        }
        VecCopyL29(&p->m_F8, (Vector3 *)((u8 *)m + 0x64));
        p->m_00.t[0] = p->m_00.t[1] = p->m_00.t[2] = 0;
        {
            Vector3 w, v;

            SetVec29(&v, 0, 0x2000, 0);
            VecRotate(&p->m_00, &v, &w);
            VecAdd(&w, (Vector3 *)p->m_00.t);
            VecAdd(&p->m_F8, &w);
        }
        MatInvert(&p->m_00);
    }
}

// The run's bike k, or 0
static inline RaceEntry *Bike30At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

static inline void VecCopyL30(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetVec30(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The camera's matrix: the transpose of r, its translation cleared
static inline void func_8004D560_set(Cam30 *c, MATRIX *r) {
    MATRIX t;

    MatInverse(&t, r);
    c->m_00 = t;
    c->m_00.t[0] = c->m_00.t[1] = c->m_00.t[2] = 0;
}

// The offset (0, 0x1000, 0) turned by a matrix, moved by t and added to pos
static inline void func_8004D560_offset(MATRIX *m, Vector3 *t, Vector3 *pos) {
    Vector3 res, w;

    SetVec30(&w, 0, 0x1000, 0);
    VecRotate(m, &w, &res);
    VecAdd(&res, t);
    VecAdd(pos, &res);
}

void func_8004D560(CModuleMr3 *o, int i) {
    int k = o->m_470[i];
    Body30 *m = 0;
    RaceEntry *b = Bike30At(o->m_race, o->m_race->m_1E24[k]);
    Cam30 *c;

    if (b && (b->m_flags & 0x7E) == 0x42) {
        m = BIKE30(b);
    }
    c = (Cam30 *)o->m_43C[i];
    if (m) {
        SVECTOR a, d;
        MATRIX r;

        a = m->m_70;
        CockpitAngles(&a, &d, m->m_15A);
        MatRotationV(&r, &a);
        func_8004D560_set(c, &r);
        VecCopyL30(&c->m_F8, &m->m_64);
        {
            MATRIX t;

            MatRotationV(&t, &d);
            t.t[0] = t.t[1] = t.t[2] = 0;
            func_8004D560_offset(&t, (Vector3 *)t.t, &c->m_F8);
        }
    }
}

// A matrix's translation as a vector
static inline Vector3 *MatTrans30(MATRIX *m) {
    return (Vector3 *)m->t;
}

// An angle vector set from ints
static inline void SetSv30(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// m turned by the angles a, with no translation. Called with a bare &rm, so (with Apply30b) every
// use of the matrix's address is an inline's and is built fresh at each call (addiu $a0, $sp,
// 0xA0), as the original's; a direct call made it one pseudo kept in a saved register (D80b)
static inline void Rot30(MATRIX *m, SVECTOR *a) {
    MatRotationSV_31_30(m, &a->vx);
    m->t[0] = m->t[1] = m->t[2] = 0;
}
// Apply30 with the translation taken from m inside: &m->t is formed after VecRotate, just before
// VecAdd, as the original's (D80b)
static inline void Apply30b(MATRIX *m, Vector3 *v, Vector3 *out) {
    VecRotate(m, v, out);
    VecAdd(out, MatTrans30(m));
}
// v turned by m and moved by t
static inline void Apply30(MATRIX *m, Vector3 *v, Vector3 *t, Vector3 *out) {
    VecRotate(m, v, out);
    VecAdd(out, t);
}
// out = (0x3000, 0, 0) turned by t, plus t's translation. Its w is an inline's frame (16 bytes,
// not a Vector3's 12), which makes the free stack space after this block 4 bytes bigger: at's slot
// then leaves 0x90 free to the kind arms, the next block and the eye block, as the original's (D80b)
static inline void Fwd30(MATRIX *t, Vector3 *out) {
    Vector3 w;

    SetVec30(&w, 0x3000, 0, 0);
    Apply30b(t, &w, out);
}

extern "C" {
extern int gGameTrack;
extern int gGameMode;
extern int D_800D49A4;
extern int D_800CB2F0;
int func_8006BBC4(Cam30::AnimChan30 *c, int dt);
void func_8006BB9C(Cam30::AnimChan30 *c, int v);
int func_8004FE38_30(void *a, Cam30 *c, void *p) asm("func_8004FE38");
}

// v kept between lo and hi
#define CLAMP30(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))

// Matched in group D80b (76 aligned to 0): the eye block's matrix through one-call inlines (Rot30,
// Apply30b) so its address is built fresh at each call; the stack slots from 0x90 up the
// original's (Fwd30's inline frame, the kind arms' b first, an unused SVECTOR after rm); pointer
// locals for the addresses the original keeps in saved registers, set in its order; the m_3F4
// block's do around VecMulToK dropped, so the copy before it is scheduled into its arguments.
// Group D80 (81 -> 76 aligned): the two clamps' tails kept apart (KEEP_LIVE), as the original's.
// Group D71c (85 -> 81 aligned): the chain's non-kind-0 arms share one load of c->m_158 (a goto
// past it from the kind 0 arms), and f's 0 set ahead of the m_3F4 block.
// Group D71 (238 -> 163 aligned): every saved register now the original's (c $s5, m $s2, p128
// $s3, slope $s4, i/d/pF8 $s6, p110 $s7, bk $fp, p104 spilled): the camera pointers one pseudo
// each over both blocks, and block-local pointers where the original's addresses sit in saved
// registers ahead of a call. Group D71b (163 -> 93): the frame's last spill (f) and the
// constant 3's $s3. Group D71b, second pass (93 -> 85): f's store in the original's place.
// Group D41 (257 -> 238 aligned): the matrix's translation read into three locals at its offsets
// (the original's lw $t0, 0x1C($v0)), not through VecCopyL30's pointer; that pseudo in $t0 moves
// every reload register of the function up by one, as the original's.

/* The camera that rides on the bike: its height eased by the bike's speed and
 * slope, the eye behind and above the bike's heading, turned about the bike
 * by the camera's angle, and kept out of the scenery. */
void VecSubToV(Vector3 *out, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void VecShrToV(Vector3 *d, Vector3 *s, int k) __asm__("VecShrTo");
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");
// Group X2: VecAddTo and VecDivTo called as void, three copies' sources passed through block-local
// pointers, o declared CModuleMr3 *const (291 -> 258 aligned); `f = 0` in no do (group X4, 257).
void func_8004D734(CModuleMr3 *const o, int i) {
    // The bike's index read first: the original loads it before o->m_race (D80b)
    int id = o->m_470[i];
    Body30 *m = 0;
    RaceEntry *b = Bike30At(o->m_race, o->m_race->m_1E24[id]);
    Body30 *mb;
    RaceEntry *bk;

    if (b && (b->m_flags & 0x7E) == 0x42) {
        m = BIKE30(b);
    }
    mb = m;
    bk = Bike30At(o->m_race, o->m_470[i]);
    if (m) {
        Cam30 *c = (Cam30 *)o->m_43C[i];

        if (!o->m_35C) {
            MATRIX mat;
            int turning;
            int kind;
            int speed;
            int slope;
            Vector3 pos;
            Vector3 dir;
            int r;
            int f;
            int k;
            int d;
            // The camera's pointers, each set in the m_3F4 block and again later: as one
            // pseudo each they are global, not that block's locals (which took $s1-$s4 and kept
            // m off them), and their spill and registers are the original's (group D71)
            Vector3 *p110;
            Vector3 *p104;
            Vector3 *p128;

            MatRotationY(&mat, m->m_34);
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
            if (gRace->m_race->m_10->m_state == 5) {
                r = o->m_304 != 0;
            }
            if (r) {
                c->m_160.m_04 = speed >= 0x3000 ? 0x199 : 0x2AA;
                c->m_160.m_08 = 0x28F;
                c->m_160.m_0C = 0x88;
                func_8006BBC4(&c->m_160, gTimerFrameMs);
            } else {
                switch (c->m_15C) {
                case 4:
                    c->m_160.m_04 = m->m_41C;
                    c->m_160.m_08 = 0x3D7;
                    c->m_160.m_0C = 0xCC;
                    func_8006BBC4(&c->m_160, gTimerFrameMs);
                    break;
                case 3:
                    c->m_160.m_04 = m->m_418;
                    c->m_160.m_08 = 0x47A;
                    c->m_160.m_0C = 0x200;
                    func_8006BBC4(&c->m_160, gTimerFrameMs);
                    break;
                case 5:
                    c->m_160.m_04 = 0;
                    c->m_160.m_08 = 0x28F;
                    c->m_160.m_0C = 0xCC;
                    func_8006BBC4(&c->m_160, gTimerFrameMs);
                    if (abs(c->m_160.m_00) < 8) {
                        func_8006BB9C(&c->m_160, 0);
                        c->m_15C = 0;
                    }
                    break;
                case 1:
                    c->m_160.m_04 = 0x400;
                    c->m_160.m_08 = 0x451;
                    c->m_160.m_0C = 0x800;
                    func_8006BBC4(&c->m_160, gTimerFrameMs);
                    if (turning || c->m_160.m_00 >= c->m_160.m_04) {
                        c->m_15C = 2;
                    }
                    break;
                case 2:
                    c->m_160.m_04 = 0;
                    c->m_160.m_08 = 0x28F;
                    c->m_160.m_0C = 0x100;
                    func_8006BBC4(&c->m_160, gTimerFrameMs);
                    if (c->m_160.m_00 < 8) {
                        func_8006BB9C(&c->m_160, 0);
                        c->m_15C = 0;
                    }
                    break;
                case 6:
                    c->m_160.m_04 = 0x1000;
                    c->m_160.m_08 = 0x199;
                    c->m_160.m_0C = 0x100;
                    func_8006BBC4(&c->m_160, gTimerFrameMs);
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
                    Vector3 s;

                    MatRotationY(&t, m->m_34);
                    t.t[0] = 0;
                    t.t[1] = 0;
                    t.t[2] = 0;
                    {
                        Vector3 res;
                        Vector3 *ps = &s;

                        Fwd30(&t, &res);
                        VecAddToV(ps, &res, &m->m_64);
                    }
                    VecCopyL30(&pos, &s);
                    VecCopyL30(&pos, &m->m_64);
                    VecCopyL30(&bk->m_30C, &pos);
                    bk->m_318 = 1;
                } else {
                    Vector3 e, d, t;
                    Vector3 *pe;

                    {
                        MATRIX *mt = m->m_34;
                        int x = mt->t[0];
                        int y = mt->t[1];
                        int z = mt->t[2];

                        t.vx = x;
                        t.vy = y;
                        t.vz = z;
                    }
                    pe = &e;
                    VecAddToV(&d, &bk->m_30C, &t);
                    VecShrToV(pe, &d, 1);
                    VecCopyL30(&pos, &e);
                }
            } else {
                bk->m_318 = 0;
            }
            // f's 0 ahead of the m_3F4 block (the original stores it after): with the chain's
            // shared load below, f's life is shorter, and set here it still ranks under d and
            // spills (0x13C), d taking $s6 (group D71c)
            if (m->m_3F4) {
                Vector3 r, b, a, h;
                Vector3 *pr = &r;

                SetVec30(&a, 0, 0, 0xC00);
                Apply30b(&mat, &a, &b);
                SetVec30(&h, 0, c->m_190, 0);
                VecAddToV(pr, &b, &h);
                p110 = &c->m_110;
                p104 = &c->m_104;
                p128 = &c->m_128;
                VecCopyL30(p110, &r);
                VecMulToK(&b, 10, &dir);
                VecSubToV(pr, &pos, &b);
                VecCopyL30(p104, &r);
                p128->vx = p128->vy = p128->vz = 0;
                c->m_158 = 0;
                m->m_3F4 = 0;
                SetVec30(p110, 0, 0, 0);
                c->m_15C = 0;
                func_8006BB9C(&c->m_160, 0);
                o->m_438[i] = 1;
                if (!bk->m_44 && gGameTrack == 3 && (o->m_race->m_00 & 0xA8) && !D_800D49A4) {
                    c->m_104.vy += 0x1333;
                }
                if (gGameMode == 8) {
                    if (gGameTrack == 10) {
                        c->m_104.vy += 0x1666;
                    } else {
                        c->m_104.vy += 0x999;
                    }
                }
                if (gGameMode == 2) {
                    c->m_104.vy += 0x1999;
                }
            }
            f = 0;
            {
                Vector3 prev;
                Vector3 fw;
                Vector3 t;
                Vector3 at;
                Vector3 *pF8;

                // Set again (the m_3F4 block sets them first): one pseudo each over both blocks,
                // as the original's (p110 in $s7 in both, p104 spilled to one slot)
                // c->m_158 for the step: read by the kind 0 arms, or once in the block the other
                // arms share (group D71c)
                int h;

                p110 = &c->m_110;
                prev = *p110;
                p104 = &c->m_104;

                if (o->m_race->m_00 & 0xA8) {
                    f = !D_800D49A4;
                }
                // k = 50 in its own arm, not set ahead: each arm a block of its own that PRE can
                // put c->m_158's load in (the original's lw $a2 before the f test), and the
                // kind 0 arms' read of c->m_158 hoisted into h (the original's load before blez)
                if (!turning) {
                    k = 50;
                } else if (speed <= 0x1000) {
                    k = -30;
                } else if (kind == 1) {
                    k = slope * 80 / 4096;
                    // D80: the clamp into a temporary kept live before the copy back into k, here
                    // and in the next arm: jump2 cross-jumps the two arms' identical tails (the
                    // clamp's join, `a1 = v1`, the jump) into one, the original keeps both. The
                    // empty asms (on different lines) differ, so the tails no longer match
                    {
                        int t = CLAMP30(k, -150, 200);

                        KEEP_LIVE(t);
                        k = t;
                    }
                } else if (kind != 0) {
                    k = slope * 160 / 4096;
                    {
                        int t = CLAMP30(k, -100, 200);

                        KEEP_LIVE(t);
                        k = t;
                    }
                } else {
                    h = c->m_158;

                    if (slope > 0) {
                        int lim;

                        k = slope * 24 / 4096;
                        lim = 300 - h * 200 / 4096;
                        if (lim < k) {
                            k = lim;
                        }
                    } else {
                        int lim;

                        k = slope / 512;
                        lim = -(h * 300 / 4096 + 100);
                        if (k < lim) {
                            k = lim;
                        }
                    }
                    goto lim;
                }
                // One load for the other arms, which all jump here (the original's block before
                // the f test); the kind 0 arms jump past it (group D71c)
                h = c->m_158;
            lim:
                if (f) {
                    k /= 4;
                }
                c->m_158 = h + k;
                c->m_158 = CLAMP30(c->m_158, 0, 0x1000);
                d = c->m_158 - c->m_148.vz;
                fw = mb->m_11C;
                VecMulToK(&t, 8, &dir);
                VecAdd(&fw, &t);
                fw.vy = 0;
                VecNormalize(&fw);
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
                        // at as the product's temporary (the original's 0x80), its address and
                        // t's in saved registers set before the call ($s1, $s0): the constant 3
                        // after them takes $s3, as the original's (group D71b)
                        Vector3 *pu = &at;
                        Vector3 *pt = &t;

                        VecMulToK(pu, a + v, &fw);
                        VecDivToV(pt, pu, 0x1000);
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
                    Vector3 p2, p1, p4, p3;
                    // The original's addresses of p2 and at in saved registers set before the
                    // first call, &p4 before the second: block locals in $s3, $s4 and $s2, so c
                    // (live across them) takes $s5
                    Vector3 *qat = &at;
                    Vector3 *q2 = &p2;
                    Vector3 *q4;

                    VecMulToK(&p1, w, p110);
                    VecDivToV(q2, &p1, 0x1000);
                    q4 = &p4;
                    VecMulToK(&p3, 0x1000 - w, &t);
                    VecDivToV(q4, &p3, 0x1000);
                    VecAddToV(qat, q2, q4);
                    // The copies into m_110 and m_104 through c, not the pointer: the original's
                    // first word is stored off c (sw $v0, 0x110($s5)), and p110 has the fewer
                    // references that put it after pF8 ($s7, pF8 $s6)
                    VecCopyL30(&c->m_110, &at);
                } else {
                    VecCopyL30(&c->m_110, &t);
                }
                VecSubToV(&t, &pos, p104);
                if (kind == 0) {
                    if (t.vy > 0) {
                        t.vy = 0;
                    }
                } else if (kind == 3) {
                    if ((o->m_race->m_00 & 0xA8) && !D_800D49A4) {
                        if (t.vy > 0) {
                            t.vy = t.vy * 3 / 4;
                        }
                    } else if (t.vy > 0) {
                        t.vy = t.vy * 15 / 16;
                    }
                } else if ((o->m_race->m_00 & 0xA8) && !D_800D49A4) {
                    if (t.vy > 0 || !turning) {
                        t.vy = t.vy * 3 / 4;
                    }
                } else if (t.vy > 0) {
                    t.vy = t.vy * 31 / 32;
                }
                if (t.vy < -16000) {
                    t.vy = t.vy * 63 / 64;
                }
                VecSetLength(&t, 12);
                if (kind) {
                    // b first: the original's b at 0x90, a at 0xA0 (D80b)
                    Vector3 b, a;
                    Vector3 *pat = &at;
                    Vector3 *pb = &b;

                    VecMulToK(&a, 0x4650, &t);
                    VecDivToV(pb, &a, 0x1000);
                    VecSubToV(pat, &pos, pb);
                    VecCopyL30(&c->m_104, &at);
                } else {
                    Vector3 b, a;
                    Vector3 *pat = &at;
                    Vector3 *pb = &b;

                    VecMulToK(&a, 0x88B8, &t);
                    VecDivToV(pb, &a, 0x1000);
                    VecSubToV(pat, &pos, pb);
                    VecCopyL30(&c->m_104, &at);
                }
                {
                    Vector3 a;
                    Vector3 *pat = &at;

                    VecMulToK(&a, d, &t);
                    VecDivToV(pat, &a, 0x1000);
                    VecCopyL30(&t, &at);
                }
                VecSubToV(&at, &pos, &t);
                pF8 = &c->m_F8;
                VecCopyL30(pF8, &at);
                c->m_F8.vy += 0x333;
                if (bk->m_189) {
                    VecDivToV(&at, &prev, 2);
                    VecCopyL30(&c->m_110, &at);
                }
                VecAddToV(&at, &pos, p110);
                c->m_F8.vy += c->m_190;
                if (c->m_144 || c->m_160.m_00) {
                    Vector3 dv;
                    MATRIX rm;
                    // Unused: it takes the 8 bytes left after rm (0xC0), so ang is a new slot at
                    // 0xE0 and eye at 0xE8, as the original's (D80b)
                    SVECTOR unused;
                    SVECTOR ang;
                    Vector3 eye;
                    Vector3 o1;
                    Vector3 o3;
                    Vector3 o2;
                    // eye's and o3's addresses set before the call ahead of their use, in the
                    // original's saved registers ($s1 both)
                    Vector3 *pe;
                    Vector3 *po3;

                    VecSubToV(&dv, pF8, &pos);
                    SetSv30(&ang, 0, c->m_144 + c->m_160.m_00, 0);
                    Rot30(&rm, &ang);
                    pe = &eye;
                    Apply30b(&rm, &dv, &o1);
                    VecAddToV(pe, &pos, &o1);
                    VecSubToV(&o1, &pos, &at);
                    po3 = &o3;
                    Apply30b(&rm, &o1, &o2);
                    VecSubToV(po3, &pos, &o2);
                    VecCopyL30(&at, &o3);
                    VecCopyL30(pF8, &eye);
                }
                VecCopyL30(&c->m_11C, &at);
                if (bk->m_189) {
                    VecCopyL30(&at, &bk->m_278);
                }
                if (kind != 3) {
                    p128 = &c->m_128;
                    if (bk->m_189) {
                        func_8004FE38_30(&D_800CB2F0, c, bk->m_2C4);
                        p128->vx = p128->vy = p128->vz = 0;
                    } else {
                        Vector3 e;

                        VecAdd(p104, p128);
                        e = c->m_F8;
                        if (func_8004FE38_30(&D_800CB2F0, c, BIKE30(bk)->m_220)) {
                            Vector3 dd, r, q, p;
                            // The three addresses set before the first call (the original's
                            // $s1, $s2, $s0): block locals that keep p128 off $s0-$s2, so it
                            // takes $s3 and m $s2
                            Vector3 *pp;
                            Vector3 *pr;
                            Vector3 *pq;

                            VecSubToV(&dd, pF8, &e);
                            dd.vx = CLAMP30(dd.vx, -0x800, 0x800);
                            dd.vy = CLAMP30(dd.vy, -0x800, 0x800);
                            dd.vz = CLAMP30(dd.vz, -0x800, 0x800);
                            pp = &p;
                            pr = &r;
                            pq = &q;
                            VecMulToK(pp, 15, p128);
                            VecAddToV(pq, pp, &dd);
                            VecDivToV(pr, pq, 16);
                            VecCopyL30(&c->m_128, &r);
                        } else {
                            Vector3 r, p;
                            Vector3 *pp = &p;
                            Vector3 *pr = &r;

                            VecMulToK(pp, 15, p128);
                            VecDivToV(pr, pp, 16);
                            VecCopyL30(p128, &r);
                        }
                        VecAdd(p104, p128);
                    }
                }
                func_80078458(c, &at);
            }
        }
        c->m_148.vz = -o->m_3F8[i];
    }
}

// Written in the shape of chunk_29's func_8004D068 (both turns in one inline, the eye through
// Apply30), its calls in the original's order.
// in turned about y by the camera's first angle into o1, then about x by
// the second into out, the translations carried along
static inline void Turn2_30(Cam30 *p, MATRIX *in, MATRIX *o1, MATRIX *out) {
    MATRIX r1;
    SVECTOR s1;
    MATRIX r2;
    SVECTOR s2;

    SetSv30(&s1, 0, p->m_144, 0);
    MatRotationSV_31_30(&r1, &s1.vx);
    r1.t[0] = r1.t[1] = r1.t[2] = 0;
    MatMul(in, &r1, o1);
    VecRotateGte((Vector3 *)r1.t, (Vector3 *)o1->t);
    VecAdd(MatTrans30(o1), MatTrans30(in));
    SetSv30(&s2, p->m_140, 0, 0);
    MatRotationSV_31_30(&r2, &s2.vx);
    r2.t[0] = r2.t[1] = r2.t[2] = 0;
    MatMul(o1, &r2, out);
    VecRotateGte((Vector3 *)r2.t, (Vector3 *)out->t);
    VecAdd(MatTrans30(out), MatTrans30(o1));
}

/* The camera that follows a bike from behind: the bike's matrix turned by
 * the camera's two angles, the eye from its offset, eased towards it and
 * kept at its distance, then aimed above the bike. */
void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");
// Group X2: MatRotationY called as void (112 -> 111 aligned).
// Group D26: the frame. The original's slots (0x130 bytes) put bp, op and l at 0x30-0x50 below
// out, then o1 at 0x80, then a and x at 0x80/0x90 (declared after o1's block, which frees its
// slot) and w, d, e above them; t2's block reuses w's. The vector copies are VecCopyL30's three
// loads (a struct copy goes through $t registers), and the second turn's VecRotate/VecAdd are
// written out (through Apply30, MatTrans30(&t2) was computed before the call and kept in a
// saved register). 111 to 6 aligned with the workaround on &d below.
// Group D26b: matches with o declared CModuleMr3 *const (the tail's copy of o + i * 4 into $s7
// scheduled into the load's delay slot, and &x set in the first VecRotate's delay slot) and the
// workaround on &x and the pin on m_190 below.
void func_8004E99C(CModuleMr3 *const o, int i) {
    int k = o->m_470[i];
    Body30 *m = 0;
    RaceEntry *b = Bike30At(o->m_race, o->m_race->m_1E24[k]);

    if (b && (b->m_flags & 0x7E) == 0x42) {
        m = BIKE30(b);
    }
    if (m) {
        Cam30 *p = (Cam30 *)o->m_43C[i];
        MATRIX r;
        Vector3 *pos;
        Vector3 *old;

        {
            MATRIX t;

            MatRotationYV(&t, m->m_34);
            r = t;
        }
        {
            Vector3 bp, op, l;
            MATRIX out;

            bp = m->m_64;
            op = p->m_F8;
            pos = &bp;
            old = &op;
            {
                MATRIX o1;

                Turn2_30(p, &r, &o1, &out);
            }
            Vector3 a, x;
            {
                Vector3 w, d, e;

                // A workaround: &x through a pointer set before the turn, so it's computed before
                // VecRotate's call, in its delay slot (with o const, 2 aligned without it).
                Vector3 *px = &x;
                Apply30(&out, &p->m_148, MatTrans30(&out), &w);
                VecAddTo(px, &w, pos);
                // &d through a pointer set before the copy: the original computes it before
                // VecSubTo (8 to 6 aligned).
                Vector3 *pd = &d;

                VecCopyL30(&p->m_F8, &x);
                VecSubTo(&e, &p->m_F8, old);
                VecDivTo(pd, &e, p->m_188);
                VecMulToK(&w, p->m_18C, pd);
                VecAddTo(&x, old, &w);
                VecCopyL30(&p->m_F8, &x);
                VecSubTo(&x, &p->m_F8, pos);
                VecNormalize(&x);
                VecMul(&x, -p->m_148.vz);
                VecShr(&x, 12);
                p->m_F8.vx = pos->vx + x.vx;
                p->m_F8.vz = bp.vz + x.vz;
            }
            {
                MATRIX t2;
                Vector3 c, up, h, f;

                MatRotationYV(&t2, &r);
                SetVec30(&up, 0, 0, 0x2000);
                VecRotate(&t2, &up, &c);
                VecAdd(&c, MatTrans30(&t2));
                VecCopyL30(&a, &c);
                // A pin: m_190 loaded into the original's $v0 (ours took $v1; 2 aligned to matching)
                register int hy asm("$2") = p->m_190;
                SetVec30(&h, 0, hy, 0);
                VecAddTo(&up, pos, &h);
                VecAddTo(&c, &up, &a);
                VecCopyL30(&l, &c);
                VecSubTo(&f, &l, &p->m_11C);
                VecMulToK(&h, 2, &f);
                VecDivTo(&up, &h, 3);
                VecAddTo(&c, &p->m_11C, &up);
                VecCopyL30(&l, &c);
                VecCopyL30(&p->m_11C, &l);
                func_80078458(p, &l);
            }
        }
        p->m_140 = o->m_400[i];
        p->m_144 = o->m_408[i];
        p->m_148.vz = -o->m_3F8[i];
    }
}

// A turn about z by an angle (4.12), from the sine table
static inline void RotZ30(MATRIX *m, int a) {
    int c = gSinCosTable[a & 0xFFF][1];
    int s = gSinCosTable[a & 0xFFF][0];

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
    int c = gSinCosTable[a & 0xFFF][1];
    int s = gSinCosTable[a & 0xFFF][0];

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
    VecRotateGte((Vector3 *)c->m_00.t, (Vector3 *)out->t);
    VecAdd((Vector3 *)out->t, (Vector3 *)r->t);
}

void func_8004EE10(CModuleMr3 *o, int i) {
    int k = o->m_470[i];
    Body30 *m = 0;
    RaceEntry *b = Bike30At(o->m_race, o->m_race->m_1E24[k]);

    if (b && (b->m_flags & 0x7E) == 0x42) {
        m = BIKE30(b);
    }
    if (m) {
        Path30 *p = (Path30 *)o->m_45C;

        if (p) {
            union {
                Vector3 v;
                SVECTOR a;
            } u;
            MATRIX r, out;
            Cam30 *c = (Cam30 *)o->m_43C[i];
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
            MatMul(&r, &c->m_00, &out);
            Move30(c, &out, &r);
            c->m_00 = out;
            f = p->m_6E;
            if (f < 100) {
                f = 100;
            }
            FrustumSetView((Frustum *)&gFrustumSmall, gFrustumFar, f, 0x800, 0);
            FrustumSetView(&o->m_49C[0], gFrustumFar, f, 0x800, 0);
        }
    }
}

// The fog set on the world's and the player's view frustums
static inline void Fog30(CModuleMr3 *o, int i, int far, int fog) {
    FrustumSetView((Frustum *)&gFrustumSmall, far, fog, 0x800, 0);
    FrustumSetView(&o->m_49C[i], far, fog, 0x800, 0);
}

/* Each camera by its mode: the fog set and the mode's own update, then the speed's vectors. */
void func_8004F0C4(CModuleMr3 *o, int i) {
    Cam30 *c = (Cam30 *)o->m_43C[i];
    int mode = o->m_430[i];

    o->m_488[i].b0 = func_8004C9D0(o, i);
    if (o->m_488[i].b0) {
        int far, fog;

        VecCopyL30(&c->m_E0, &c->m_F8);
        fog = (o->m_race->m_10
                   ->m_51C[DisplayTableGetDisplay(&gDisplayTable, o->m_display)->m_screens.m_layout]
               << 12) /
              360;
        far = gFrustumFar;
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
                RaceEntry *b = Bike30At(o->m_race, o->m_470[i]);

                CockpitPlaceCamera(b->m_31C, b, c);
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
            if (!((int *)o->m_464)[i]) {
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
            Vector3 d, b, a; // d lowest in the frame, as the original's
            int t = gTimerFrameRate;
            int len;
            Vector3 *pb = &b; // b's address made once, as a's; d's at each use

            VecSubTo(&a, &c->m_F8, &c->m_E0);
            VecMulTo(pb, &a, t >> 6);
            VecShrTo(&d, pb, 6);
            len = VecLength64(&d);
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

/* The data between chunk_29's vtables, the end of its file, and chunk_31's
 * (0x800C6518): tables chunk_37 reads, by bike and gear?, and a message
 * chunk_29 reads. This file's, the only one linked between them? */
int D_800C6518[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3E80, 0x36B0};
int D_800C6534[7] = {0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int D_800C6550[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3A98, 0x36B0};
int D_800C656C[7] = {0, 0, 0x157C, 0x1644, 0x1644, 0x157C, 0x1964};
int D_800C6588[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3E80, 0x36B0};
int D_800C65A4[7] = {0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int D_800C65C0[7] = {0, 0, 0x1F40, 0x2AF8, 0x36B0, 0x3E80, 0x36B0};
int D_800C65DC[7] = {0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int D_800C65F8[14] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7918, 0x36B0,
                      0, 0, 0x157C, 0x1770, 0x1964, 0x1964, 0x1964};
int D_800C6630[14] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7530, 0x36B0,
                      0, 0, 0x157C, 0x1644, 0x1644, 0x157C, 0x1964};
int D_800C6668[7] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7918, 0x36B0};
int D_800C6684[7] = {0, 0, 0x1964, 0x1D4C, 0x2134, 0x2134, 0x2134};
int D_800C66A0[7] = {0, 0, 0x59D8, 0x6590, 0x7148, 0x7918, 0x36B0};
int D_800C66BC[7] = {0, 0, 0x1964, 0x1D4C, 0x2134, 0x2134, 0x2134};
char D_800C66D8[] = "NOTHING TO TRACK";

/* The file's .sbss (0x800CB2F0-0x800CB368; docs/data_map.md, ".bss"), under
 * names of their own so the order is theirs. */
extern "C" {
int D_800CB2F0_def asm("D_800CB2F0");
int D_800CB2F4_def asm("D_800CB2F4");
char D_800CB2F8_def[0x70] asm("D_800CB2F8");
}

/* chunk_31's head, to MatRotationSV_31, this file's deferred inline (docs/source_files.md) */

/* A bike's state, the race's bikes (docs/matching/issue-32-langimg-chunk31.md) */

extern "C" {
// Four shorts, 2-aligned
struct SVec31 {
    short x;
    short y;
    short z;
    short pad;
};
// A vtable's entry
struct VtEntry31 {
    short m_delta;
    short m_index;
    void *m_func;
};
// A bike's model, an object with a virtual destructor (its vtable at 0x50)
struct Def31 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x3C];
    u8 m_44;
    u8 m_45[0xB];
    VtEntry31 *m_50;
    u8 m_54[0x10];
    Vector3 m_64;
    SVec31 m_70;
    u8 m_78[0x1A8];
    void *m_220[5];
};
// A virtual destructor called with 3 (destroy and free)
// A matrix: 3x3 shorts and a translation
// A bike, 0x568 bytes
// The race's lap data
// The track: its segments' starts and lengths
// A segment
// What moves along it
Def31 *MotoHumainInit(void *p) __asm__("__16CobjetMotoHumain"); // bike.h's, on this chunk's type
void *func_8001A62C(void *p);
// CName::Set(const char *)
// The menu-like object of func_8004F76C
struct Two31 {
    u8 m_00[0xBC];
    int m_BC[2];
    u8 m_C4[0x3C4];
    int m_488[2];
    u8 m_490[0xC];
    u8 m_49C[2][0x184];
};
// An entry of D_800C9EE0's table
struct Ent31 {
    int m_00;
    u8 m_04[4];
    u8 m_08[0xC];
};
extern int D_800C8868;
extern Ent31 *D_800C9EE0;
extern int gGamePoints; // a table of 5
int func_80050EBC(int k);
void func_8004F828(int a, int b);
void func_8004FE38(void *a, u8 *b, int c);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_31(void *a, short *v);
void func_800788D8(Camera *p);
void func_8007857C(Camera *p);
int func_80050EBC(int k);
void func_8004F6C8(Two31 *o, Camera *p, void *m);
void func_8004F76C(Two31 *o);
// Eight bytes a bike
// Both named for their fifth entry (the bikes are walked from the last)
struct Wk31;
int func_8004F908(void *o, Vector3 *v, struct Wk31 *c, Vector3 *n);
// A model's animation: its channels (0x80 bytes each)
// A bike's model and its box
extern short
    D_800C6724; // the channels at the box's corners (eight; a scalar for its address in one register)
int func_8004F83C(void *o, Vector3 *v, int c);
}

// A matrix's translation set, all three loads first
static inline void SetTrans31(MATRIX *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t[0] = x;
    m->t[1] = y;
    m->t[2] = z;
}

static inline void VecCopyL31(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A matrix from p's rotation and position, passed to FrustumTransform. */
void func_8004F6C8(Two31 *o, Camera *p, void *m) {
    MATRIX t;

    func_800788D8(p);
    func_8007857C(p);
    t = p->m_20;
    SetTrans31(&t, &p->m_pos);
    FrustumTransform((Frustum *)m, &t);
}

void func_8004F76C(Two31 *o) {
    int i = 0;
    u8 *m = o->m_49C[0];
    int *id = o->m_BC;
    int *f = o->m_488;

    for (; i < 2; i++) {
        if (*f & 1) {
            DisplayVtEntry *e = &gDisplay->m_vt[14];
            Screen *g = ((Screen * (*)(void *, int)) e->m_func)((char *)gDisplay + e->m_delta, *id);

            if (g->m_camera) {
                func_8004F6C8(o, g->m_camera, m);
            }
        }
        m += 0x184;
        id++;
        f++;
    }
}

void func_8004F828(int a, int b) {
    D_800C8868 = b + 0x40;
}

/* v moved by func_8004F908; when it hit (bit 1), pushed back out along the normal, flat. */
int func_8004F83C(void *o, Vector3 *v, int c) {
    Vector3 d;
    Vector3 n;
    Vector3 a;
    Vector3 b;
    Vector3 *pn = &n;
    Vector3 *pa;
    Vector3 *pb;
    int r;

    d = *v;
    r = func_8004F908(o, &d, (Wk31 *)c, pn);
    if (r & 2) {
        VecSub(&d, v);
        pa = &a;
        pb = &b;
        VecMulToK(pb, VecDotFix(&d, pn), pn);
        VecDivTo(pa, pb, 0x1000);
        a.vy = 0;
        VecAdd(v, pa);
    }
    return r;
}

// A walker on the floor's grids (chunk_04's Walk04): its cell, and where it is
struct Wk31 {
    char *m_00;
    int m_04;
    Vector3 m_08;
    Vector3 m_14; // the cell's side plane hit

    Wk31() asm("func_8001A62C");
    // _._4Wk31, func_8001A63C (its second name, below): with an asm label GCC 2.91 drops the
    // destructor's calls from an array's cleanup loop
    ~Wk31();
};
SECOND_NAME("_._4Wk31", "func_8001A63C");
// A point, with an empty constructor
struct P31 {
    Vector3 v;

    P31() {
    }
};
extern "C" {
// The five probes' offsets, in 256ths: x, y and z by 3 bytes
extern signed char D_800C66EC[], D_800C66ED, D_800C66EE[];
// The race kinds' flags, by track: const (its reads are unchanging, so sched2 may move them
// over stores), small so its address is one la
extern const signed char D_800C66FC_s[4] asm("D_800C66FC");
// The x and z offsets again, const (their reads unchanging), for the second loop
extern const signed char D_800C66EC_c[] asm("D_800C66EC");
extern const signed char D_800C66EE_c[] asm("D_800C66EE");
/* The start of the file's .data (0x800C66EC): the probes' offsets (one array,
 * D_800C66ED and D_800C66EE second names), the race kinds' flags and a level
 * pointer chunk_27, 28, 36c, 69 and 71 read */
signed char D_800C66EC_def[16] asm("D_800C66EC") = {0, -11, 0, 8,  0, 8, -8, 0,
                                                    8, -8,  0, -8, 8, 0, -8, 0};
SECOND_NAME("D_800C66ED", "D_800C66EC + 1");
SECOND_NAME("D_800C66EE", "D_800C66EC + 2");
signed char D_800C66FC_def[20] asm("D_800C66FC") = {0, 0, 0, 0, 1, 1, 0, 1, 1, 1,
                                                    1, 1, 1, 1, 1, 1, 1, 1, 0, 0};
int D_800C6710 = 0;
extern int gGameTrack;
int CollPosMove(Wk31 *w, Vector3 *v);
int CollFaceHeight(char *g, Vector3 *v, int a);
void func_80096E28(void *e, Vector3 *out, int shift);
// VecSubTo (a - b) as this function saw it: returning nothing
void VecSubTo31(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
}

static inline void WkCopy31(Wk31 *d, Wk31 *s) {
    d->m_00 = s->m_00;
    d->m_04 = s->m_04;
    VecCopyL31(&d->m_08, &s->m_08);
    VecCopyL31(&d->m_14, &s->m_14);
}

/* v kept on the floor: five probes around it walked to their cells; bit 0 when the centre one
 * is under the floor (v raised to it), bit 1 when a side one hit a wall (v moved to the nearest,
 * n its plane). What makes it match: the race kind's flag read from a const array (an unchanging
 * read, which sched2 lifts over the spill stores), VecSubTo declared void (its v0 set no longer
 * blocks d.vz's register), D_800C66ED and the flags declared small (their addresses whole in one
 * register), the walkers' array a class with its constructor and destructor (the loops are
 * GCC's), the copies field by field (a block move takes $t7-$t9 as spill registers, the original
 * reloads everything through $t6), the constant 1 tested (a pseudo that reload rematerialises),
 * separate counters for the loops, min and found declared in the second's block, the tables
 * through pointers. The second loop reads the x and z offsets from const aliases of the tables
 * (unchanging reads: sched2 may move the byte loads over d's and found's stores, which a read
 * through a pointer conflicts with) and its own pointers to them, set from the same aliases (the
 * same symbol name, so CSE gives the loop's givs the pointers as their base) and, like the first
 * loop's px and pz, kept live past it by KEEP_LIVE_G: spilled pseudos set to a symbol, which
 * reload rematerialises through $t6 for the givs as the original does. */
int func_8004F908(void *o, Vector3 *v, Wk31 *c, Vector3 *n) {
    int hit[5];
    P31 pos[5];
    Wk31 w[5];
    Vector3 best;
    Vector3 d;
    Vector3 t;
    int on;
    int r;
    int i;
    int y;
    int one;
    signed char *px;
    signed char *py;
    signed char *pz;
    int j;

    px = D_800C66EC;
    py = &D_800C66ED;
    pz = D_800C66EE;
    r = 0;
    one = 1;
    on = D_800C66FC_s[gGameTrack];
    for (i = 0; i < 5; i++) {
        int k;

        VecCopyL31(&pos[i].v, v);
        pos[i].v.vx += px[i * 3] << 8;
        pos[i].v.vy += py[i * 3] << 8;
        pos[i].v.vz += pz[i * 3] << 8;
        WkCopy31(&w[i], c);
        k = CollPosMove(&w[i], &pos[i].v);
        hit[i] = k >= 0;
        if (k >= 0) {
            func_80096E28(w[i].m_00 + (k * 4 + 0x1C), &w[i].m_14, 12);
        }
    }
    if (one) {
        int h;

        y = pos[0].v.vy;
        h = CollFaceHeight(w[0].m_00, &w[0].m_08, 0);
        if (y < h) {
            r = 1;
            v->vy += h - y;
        }
    }

    if (on) {
        u32 min;
        int found;
        signed char *qz;
        signed char *qx;

        qz = (signed char *)D_800C66EE_c;
        qx = (signed char *)D_800C66EC_c;
        min = -1;
        found = 0;
        for (j = 1; j < 5; j++) {
            if (hit[j]) {
                u32 l;
                signed char ox = D_800C66EC_c[j * 3];
                signed char oz = D_800C66EE_c[j * 3];

                found = 1;
                d.vx = w[j].m_08.vx - (ox << 8);
                d.vy = v->vy;
                d.vz = w[j].m_08.vz - (oz << 8);
                VecSubTo31(&t, &d, &c->m_08);
                l = VecLength64(&t);
                if (l < min) {
                    min = l;
                    VecCopyL31(&best, &d);
                    if (n) {
                        VecCopyL31(n, &w[j].m_14);
                    }
                }
            }
        }
        // The four table pointers live up to here, without a load (see above)
        KEEP_LIVE_G(pz);
        KEEP_LIVE_G(qz);
        KEEP_LIVE_G(qx);
        KEEP_LIVE_G(px);
        if (found) {
            r |= 2;
            v->vx = best.vx;
            v->vz = best.vz;
        }
    }
    return r;
}

void func_8004FE38(void *a, u8 *b, int c) {
    func_8004F83C(a, (Vector3 *)(b + 0xF8), c);
}

void MatRotationSV_31(void *a, short *v) {
    MatRotation(a, v[0], v[1], v[2]);
}
