#include "common.h"
#include "psyq.h"
#include "langimg/spadstack.h"
#include "langimg/vecmath.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/seq.h"
#include "langimg/race.h"
#include "langimg/rumble.h"
#include "langimg/mr3.h"

/* The game's code built with GCC 2.91.66: more of the race
 * (docs/matching/issue-36-langimg-chunk35.md). */

extern "C" {
struct Body35 {
    u8 m_00[8];
    Vector3 m_08;
    u8 m_14[0x20];
    MATRIX *m_34; // its matrix
    u8 m_38[0x20];
    s8 m_58;
    s8 m_59;
    u8 m_5A[0xA];
    Vector3 m_64; // its position
    u8 m_70[8];
    Vector3 m_78; // last frame's
    u8 m_84[0x18];
    Vector3 m_9C;
    Vector3 m_A8;
    u8 m_B4[0x30];
    int m_E4;
    u8 m_E8[0x24];
    int m_10C; // the lap's length
    int m_110; // the engine's revs
    int m_114; // last frame's
    u8 m_118[4];
    Vector3 m_11C; // its velocity
    u8 m_128[0x10];
    Vector3 m_138;
    u8 m_144[6];
    s8 m_14A;
    s8 m_14B;
    u8 m_14C[0xC];
    s8 m_158;
    u8 m_159[0x5B];
    RaceEntry *m_1B4;
    u8 m_1B8[0x373];
    u8 m_52B;
};
// An entry's bike, as chunk_35 reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX)
#define BIKE35(e) ((Body35 *)(e)->m_bike)
// The race's current step
struct Obj35 {
    u8 m_00[0x20];
    MATRIX m_20;
    u8 m_40[0xAC];
    Vector3 m_EC;
    Vector3 m_F8;
    u8 m_104[0x18];
    Vector3 m_11C;
};
// A line of text (chunk_57's)
struct Text35 {
    u8 m_00[0x1C];
    unsigned m_kind : 6;
    unsigned m_time : 16;
    unsigned m_1D : 5;
};
struct Group35 {
    u8 m_00[0x2C];
    int m_2C;
};

// A bike's model (chunk_12's)
struct Model35 {
    u8 m_00[0x59];
    s8 m_59;
};

extern int gReplayPathPlayed, gReplayPathRecorded; // tables, each addressed as one la
void func_8005108C(RaceEntry *b, int a);
void SfxSetListener(int i, Vector3 *pos, Vector3 *a, Vector3 *b, Vector3 *c);
void SceneSoundUpdate(int i, Obj35 *o);
void SfxBikeUpdate(int i, RaceEntry *b, int d);
void func_80057D14(CModuleMr3 *o, int all);
void ReplayPathRewind(void *a);
void ReplayPathClear(void *a);
void SfxRestartRace(void *a);
extern int D_800CB3C4;
extern int gGameTrack;
extern void *D_800C89FC;
void func_80083380(void *h, int who, u32 dt, int place);
void func_80057814(CModuleMr3 *o, int k, RaceEntry *b, int g, int f);
void func_8004FFE4(Race *r, int a);
void ReplayInputAddEvent(void *c, int a, int b);
void GameMenuShowCaption(CModuleGameMenu *o, char *name, int x, int y, int e, int force, int g);
void func_800591D4(CModuleMr3 *o);
int func_80058FCC(CModuleMr3 *o);
void func_80058070(CModuleMr3 *o);
void func_800574EC(CModuleMr3 *o, int k, RaceEntry *b);
extern int gGameCheats;
void func_800634BC(Body35 *m, void *a);
void func_80051AB0(void *s, int a, int b, int c, int d, int e);
void func_80051AE0(void *s, CModuleMr3 *o, int a);
void func_80054744(CModuleMr3 *o, void *s, int t, int i, int a, int c, int d);
void func_800627B8(RaceEntry *b);
int func_80062CF4(RaceEntry *a, RaceEntry *b, Track *c, int n);
void func_800627C0(RaceEntry *b, int i);
void func_800736BC(Group35 *g, RaceEntry *b);
int func_800627D8(RaceEntry *b);
int func_800627E4(RaceEntry *b);
void func_80062828(RaceEntry *b, Vector3 *p, Vector3 *v, Body35 *m);
void func_80068900(Body35 *m, Track *c);
void func_80063A68(Body35 *m, CModuleMr3 *o);
void func_8007356C(Group35 *g, Body35 *m, Track *c);
void func_800681A4(Body35 *m, RaceEntry *b, CModuleMr3 *o, RaceSettings *h, Track *c);
void func_800653F4(Body35 *m, int a, Track *c);
void func_80065954(Body35 *m, CModuleMr3 *o);
void func_80068B60(Body35 *m, void *a, CModuleMr3 *o);
void func_800663AC(Body35 *m, CModuleMr3 *o);
void func_800692EC(Body35 *m);
void func_800678C8(Body35 *m, Track *c);
void MotoSlipstream(Model35 *a, Model35 *b, int f);

int func_80057B18(CModuleMr3 *o);
void func_80057CF4(void *a);
int func_80057FC4(Vector3 *a, Vector3 *b);
void func_80058364(void *x, RaceEntry *a, RaceEntry *b, int d);
}

// The run's bike k, or 0
static inline RaceEntry *Bike35At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

static inline void VecCopyL35(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// A bike back at the start, with racer n's times cleared
static inline void Restart35(CModuleMr3 *o, RaceEntry *b, TrackSections *t, int n) {
    int j;

    func_8005108C(b, 2);
    b->m_42 = 1;
    if (t->m_lastGate <= 0) {
        b->m_42 = 0;
    }
    b->m_lap = 0;
    b->m_04 = 0;
    for (j = 0; j < 8; j++) {
        u32 *tt = o->m_race->m_lapTimes[n];

        tt[j] = -1;
    }
    for (j = 0; j < 8; j++) {
        // The race's address moved j splits along, then row n of that: the original adds j * 8
        // to the race and then the row's base (0x1E8 / 0x1A8). Through m_1A8[n][j] GCC adds the
        // base first; written as one sum, CSE folds the base into the stores' offsets.
        RaceSplit *q = (RaceSplit *)(j * 8 + (int)o->m_race);

        q = ((Race *)q)->m_1A8[n];
        q->m_00 = -1;
        q->m_04 = 0;
    }
}

#define IABS35(x) (((x) ^ ((x) >> 31)) - ((x) >> 31))

// The race restarted (and the ghost kept, in a ghost race); with the cheat, the last lap's time
// shown. The -1 test kept in an if of its own (GCC folds tm > 0 && tm != -1 to the first test).
void func_800574EC(CModuleMr3 *o, int k, RaceEntry *b) {
    TrackSections *t = &o->m_race->m_sections;

    if (o->m_race->m_00 == 2) {
        RaceEntry *c;

        Mr3KeepGhost(o);
        Mr3ShowGhost(o);
        ReplayPathRewind(&gReplayPathPlayed);
        ReplayPathClear(&gReplayPathRecorded);
        c = Bike35At(o->m_race, o->m_race->m_1E2B[0]);
        b->m_3C = 0;
        b->m_3E = 0;
        c->m_3C = 0;
        c->m_3E = 0;
        Restart35(o, c, t, 1);
        c->m_22 = o->m_race->m_sections.m_gates[0].m_pt;
        c->m_20 = o->m_race->m_sections.m_gates[0].m_sec;
        c->m_327 = -1;
        VecCopyL35(&BIKE35(c)->m_64, &BIKE35(b)->m_64);
        VecCopyL35(&BIKE35(c)->m_78, &BIKE35(c)->m_64);
        func_800634BC(BIKE35(c), o->m_C6C);
        func_80051AB0((void *)o->m_494, 0, 0, 5000, 0, 0);
        func_80051AB0((void *)o->m_494, 1, 1, -1, 0, 0);
        func_80051AE0((void *)o->m_494, o, 0);
    }
    if (gGameCheats & 0x10) {
        int lap = b->m_lap;

        if (lap == 1) {
            int tm = o->m_race->m_lapTimes[k][0];

            if (tm > 0) {
                if (tm != -1) {
                    char buf[16];

                    TimeToStr(buf, tm, 0);
                    func_80054744(o, buf, 12000, b->m_43, lap, 0xFFFF, -1);
                }
            }
        }
    }
    Restart35(o, b, t, 0);
}

/* A gate passed: its time and lap stored, then, with f, the gap to the racer one place ahead
 * kept in the hooked racer's pair and shown. other, the
 * racer at the other end of the gap, is also the place passed to func_80083380 (group D29): it
 * then prefers the argument's $a3, which it holds from its -1 on, as the original's (where the
 * -1 tests compare with it), and the lap and j take $t2 and $t1. */
void func_80057814(CModuleMr3 *o, int k, RaceEntry *b, int g, int f) {
    Mr3Pair *gp;
    RaceSplit *e = &o->m_race->m_1A8[k][g];
    u32 now = b->m_04;
    int lap, who, other;
    u32 dt;

    e->m_00 = now;
    lap = b->m_lap;
    e->m_04 = lap;
    if (f) {
        other = -1;
        who = b->m_43;
        gp = 0;
        if (who != -1) {
            if (o->m_race->m_placeOf[k] > 0) {
                int j = o->m_race->m_byPlace[o->m_race->m_placeOf[k] - 1];
                RaceSplit *q = &o->m_race->m_1A8[j][g];
                u32 t = q->m_00;

                if (t != (u32)-1 && q->m_04 == lap) {
                    other = j;
                    gp = &o->m_360[who];
                    gp->m_00 = other;
                    {
                        int p2 = o->m_race->m_placeOf[gp->m_00];

                        gp->m_02 = p2;
                    }
                    gp->m_04 = q->m_00;
                    gp->m_01 = k;
                    {
                        int p3 = o->m_race->m_placeOf[gp->m_01];

                        gp->m_03 = p3;
                    }
                    dt = t - now;
                    gp->m_08 = e->m_00;
                }
            }
        } else if (o->m_race->m_placeOf[k] > 0) {
            int j = o->m_race->m_byPlace[o->m_race->m_placeOf[k] - 1];
            int w = Bike35At(o->m_race, j)->m_43;

            if (w != -1) {
                RaceSplit *q = &o->m_race->m_1A8[j][g];
                u32 t = q->m_00;

                if (t != (u32)-1 && q->m_04 == lap) {
                    who = w;
                    gp = &o->m_360[who];
                    gp->m_00 = j;
                    {
                        int p2 = o->m_race->m_placeOf[gp->m_00];

                        gp->m_02 = p2;
                    }
                    other = k;
                    gp->m_04 = q->m_00;
                    gp->m_01 = other;
                    {
                        int p3 = o->m_race->m_placeOf[gp->m_01];

                        gp->m_03 = p3;
                    }
                    dt = now - t;
                    gp->m_08 = e->m_00;
                }
            }
        }
        if (other != -1) {
            u32 t8 = gp->m_08;

            if (t8 < gp->m_04) {
                int x = gp->m_00;

                gp->m_00 = t8;
                gp->m_08 = x;
            }
            if (!o->m_304) {
                other = o->m_race->m_placeOf[other] + '1'; // the place, as the call's character
                if (D_800C89FC) {
                    func_80083380(D_800C89FC, who, dt, other);
                }
            } else {
                int x = 0;

                if ((u32)(o->m_race->m_10->m_state - 1) < 3 && gGameTrack != 14) {
                    x = gGameTrack != 15;
                }
                GameMenuShowCaption(o->m_B8, "Replay_DifPilot", 5000, 1, (int)gp, 0, x);
            }
        }
    }
}

// A gate's time cleared, through its address
static inline void PairClear35(RaceSplit *p) {
    p->m_00 = -1;
    p->m_04 = 0;
}

int func_80057B18(CModuleMr3 *o) {
    int i, j;
    RaceEntry *b = o->m_race->m_entries;

    for (i = 0; i < 5; b++, i++) {
        if (((u32)b->m_flags >> 6) & 1) {
            func_8005108C(b, 2);
            b->m_04 = 0;
            b->m_lap = -1;
            if (o->m_race->m_10->m_4E4 || (o->m_race->m_00 & 0x3C)) {
                b->m_lap = 0;
            }
            for (j = 0; j < 8; j++) {
                o->m_race->m_lapTimes[i][j] = -1;
            }
            for (j = 0; j < 8; j++) {
                PairClear35(&o->m_race->m_1A8[i][j]);
            }
        }
    }
    SeqSetReset(o->m_6C, 5);
    SeqSetReset(o->m_6C, 6);
    SeqSetReset(o->m_6C, 7);
    if (o->m_498->m_seqs[9]) {
        SeqStart(o->m_498->m_seqs[9], 1, 0, -1);
    }
    o->m_race->m_1E3A = 1;
    o->m_498->m_17 = 1;
    if (o->m_race->m_00 & 0x102) {
        ReplayPathRewind(&gReplayPathPlayed);
        ReplayPathClear(&gReplayPathRecorded);
    }
    return 1;
}

void func_80057CF4(void *a) {
    SfxRestartRace(a);
}

static inline void SetVec35(Vector3 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// A unit vector turned by the matrix and moved by its translation
static inline void Axis35(MATRIX *m, Vector3 *tr, Vector3 *u, Vector3 *w, Vector3 *out) {
    VecRotate(m, u, w);
    VecAdd(w, tr);
    VecCopyL35(out, w);
}

// The matrix's translation through a pointer local declared in a block around the two axes:
// the original spills it to a slot of its own after the matrix's and the first vector's (as
// (Vector3 *)m.t GCC kept it as the matrix plus 0x14; declared at the loop's top, its slot came
// first).
void func_80057D14(CModuleMr3 *o, int all) {
    int n = 1;
    int i;

    if ((u32)(DisplayTableGetDisplay(&gDisplayTable, o->m_display)->m_screens.m_layout - 2) < 2) {
        n = 2;
    }
    for (i = 0; i < n; i++) {
        Obj35 *ob = (Obj35 *)o->m_43C[i];
        Vector3 pos, a, b, c;
        MATRIX m;
        Vector3 w, u, t;

        if (!ob) {
            continue;
        }
        m = ob->m_20;
        VecCopyL35(&pos, &ob->m_F8);
        VecCopyL35(&a, &ob->m_EC);
        SetVec35(&u, 0, 0, 0x1000);
        {
            Vector3 *tr = (Vector3 *)m.t;

            Axis35(&m, tr, &u, &w, &b);
            SetVec35(&t, 0, 0x1000, 0);
            Axis35(&m, tr, &t, &w, &c);
        }
        SfxSetListener(i, &pos, &a, &b, &c);
        SceneSoundUpdate(i, ob);
        if (all) {
            int j;
            RaceEntry *p = o->m_race->m_entries;

            for (j = 0; j < 5; j++, p++) {
                if (((u32)p->m_flags >> 6) & 1) {
                    int d;

                    VecSubTo(&w, &BIKE35(p)->m_64, &pos);
                    d = VecLength(&w);
                    if (n == 1 || (n == 2 && i == j)) {
                        SfxBikeUpdate(j, p, d);
                    }
                }
            }
        }
    }
}

// The squared distance between two vectors, each axis in 64ths and clamped to
// 0x6882 so the sum can't overflow. dy's square in a variable of its own (t):
// squared in place it took another register.
int func_80057FC4(Vector3 *a, Vector3 *b) {
    int dx = a->vx;
    int dy = a->vy;
    int dz = a->vz;
    int r, t;

    dx -= b->vx;
    dy -= b->vy;
    dz -= b->vz;

    dx = IABS35(dx);
    dx >>= 6;
    if (dx > 0x6882) {
        dx = 0x6882;
    }
    r = dx * dx;
    dy = IABS35(dy);
    dy >>= 6;
    if (dy > 0x6882) {
        dy = 0x6882;
    }
    t = dy * dy;
    dz = IABS35(dz);
    dz >>= 6;
    if (dz > 0x6882) {
        dz = 0x6882;
    }
    dz *= dz;
    return r + t + dz;
}

/* The bikes' collisions, pair by pair. func_80062828 takes the other bike's model itself as a
 * fourth argument, after its two vectors. */
void func_80058070(CModuleMr3 *o) {
    int i, k;
    RaceEntry *b, *a;

    b = o->m_race->m_entries;
    for (i = 0; i < 5; i++, b++) {
        if (((u32)b->m_flags >> 6) & 1) {
            func_800627B8(b);
            if (BIKE35(b)->m_59) {
                BIKE35(b)->m_52B = 0;
            }
        }
    }
    a = o->m_race->m_entries;
    for (k = 0; k < 4; k++, a++) {
        if ((((u32)a->m_flags >> 6) & 1) && (int)(a->m_flags << 26) >> 27 != 3) {
            for (i = k + 1, b = &o->m_race->m_entries[i]; i < 5; i++, b++) {
                if ((((u32)b->m_flags >> 6) & 1) && (int)(b->m_flags << 26) >> 27 != 3) {
                    Body35 *p = BIKE35(a);
                    Body35 *q = BIKE35(b);

                    if (!TrackHasGates(o->m_3EC) || func_80062CF4(a, b, o->m_3EC, 5)) {
                        int d = func_80057FC4(&p->m_64, &q->m_64);

                        if (d < 0x1000) {
                            func_800627C0(a, i);
                            func_800627C0(b, k);
                        }
                        if (p->m_59 || q->m_59) {
                            func_80058364(o, a, b, d);
                        }
                    }
                }
            }
        }
    }
    b = o->m_race->m_entries;
    for (i = 0; i < 5; i++, b++) {
        if (((u32)b->m_flags >> 6) & 1) {
            func_800736BC((Group35 *)o->m_3F4, b);
        }
    }
    b = o->m_race->m_entries;
    for (i = 0; i < 5; i++, b++) {
        if ((((u32)b->m_flags >> 6) & 1) && func_800627D8(b)) {
            int k = func_800627E4(b);

            if (k != -1) {
                Body35 *m = (Body35 *)o->m_race->m_entries[k].m_bike;

                if (!b->m_189 && !o->m_race->m_entries[k].m_189) {
                    func_80062828(b, &m->m_64, &m->m_11C, m);
                }
            }
        }
    }
}

void func_80058364(void *x, RaceEntry *a, RaceEntry *b, int d) {
    if (d <= 0x31000) {
        Model35 *p = (Model35 *)a->m_bike;

        if (!p->m_59) {
            RaceEntry *t = a;

            a = b;
            b = t;
            p = (Model35 *)a->m_bike;
        }
        MotoSlipstream(p, (Model35 *)b->m_bike, 1);
    }
}

// The sounds by kind (the skid's, then the engine's by the bike's kind). The
// functions read them through the small declarations below, as the original.
int D_800C68BC_tab[8] asm("D_800C68BC") = {0, -1, -1, -1, -1, -1, -1, -1};
int D_800C68DC_tab[8] asm("D_800C68DC") = {0, 2, 10, 10, -1, -1, -1, -1};

extern "C" {
struct Snd35;
extern Snd35 gParticles; // particle.h's, on this chunk's type
extern int D_800C68BC;   // the skid's sound
// the engine's sound by the bike's kind, declared small: cc1 then keeps its address as one la
// (not split), which the scheduler places after the index's sll, as the original
extern int D_800C68DC_s asm("D_800C68DC");
struct Pool35 {
    int m_00; // on
};
extern Pool35 *gSkidMarks; // the particles
void ParticlesEmit(Snd35 *s, int id, Vector3 *pos, Vector3 *vel, Vector3 *dir, int pitch);
int func_80063A30(Body35 *m);
// chunk_37's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_37(MATRIX *m, SVECTOR *a);
int func_800B6318(void); // rand
int SkidMarksStart(Pool35 *p, MATRIX *m, Vector3 *pos, int c);
int SkidMarksAdd(Pool35 *p, int h, MATRIX *m, Vector3 *pos, int c);
void func_800583BC(CModuleMr3 *o);
}

/* The bikes' sounds and smoke: a crash's sound, the skid when braking hard (by the race's kind),
 * the smoke behind, and the engine by its revs. */
void VecNegToV(Vector3 *d, Vector3 *s) __asm__("VecNegTo");
// d: (0, 0, -0x1000) turned by e into r, plus r's translation (zeroed). The two turns take
// their slots from two forms: the first block's r and e at 0x48 and 0x68 with z (0x70) the
// inline's, which stays allocated, so the second block's r and z go to 0x80 and 0xA0.
static inline void Rot35r(MATRIX *r, SVECTOR *e, Vector3 *d) {
    Vector3 z;

    MatRotationSV_37(r, e);
    r->t[0] = r->t[1] = r->t[2] = 0;
    SetVec35(&z, 0, 0, -0x1000);
    VecRotate(r, &z, d);
    VecAdd(d, (Vector3 *)r->t);
}
// The same with r the inline's own (the second block's form)
static inline void Rot35(SVECTOR *e, Vector3 *d) {
    MATRIX r;
    Vector3 z;

    MatRotationSV_37(&r, e);
    r.t[0] = r.t[1] = r.t[2] = 0;
    SetVec35(&z, 0, 0, -0x1000);
    VecRotate(&r, &z, d);
    VecAdd(d, (Vector3 *)r.t);
}
// |x| as the original's sra, xor, subu (__builtin_abs branches)
static inline int Abs35(int x) {
    int s = x >> 31;

    return (x ^ s) - s;
}
// A vector turned by m and moved by its translation. Through the inline the out address is
// the argument itself, rebuilt at each call (addiu $a2/$a0, $sp, 0x38), not one register.
static inline void Xform35(MATRIX *m, Vector3 *in, Vector3 *out) {
    VecRotate(m, in, out);
    VecAdd(out, (Vector3 *)m->t);
}
void func_800583BC(CModuleMr3 *o) {
    int i;
    RaceEntry *b;

    for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
        Body35 *m;
        MATRIX *mat;
        int kind;
        int f;
        int rev;
        int dr;
        Vector3 *pos;
        Vector3 *vel;
        Vector3 *ang;
        Vector3 a; // 0x18
        Vector3 c; // 0x28
        Vector3 d; // 0x38

        if (((u32)b->m_flags >> 6) & 1) {
            m = BIKE35(b);
            mat = m->m_34;
            kind = func_80063A30(m) & 7;
            if (b->m_188) {
                int id;

                SetVec35(&a, 0, 0x1000, 0);
                // m_58 tested twice: the original's second test (bnez) after the 5
                id = m->m_58 ? 5 : 6;
                if (m->m_58 || kind == 1) {
                    ParticlesEmit(&gParticles, id, &m->m_64, &m->m_64, &a, 0x1000);
                }
            }
            if (b->m_189) {
                continue;
            }
            f = m->m_158;
            SetVec35(&c, 0, 0, 0x1800);
            VecRotate(mat, &c, &a);
            VecAdd(&a, (Vector3 *)mat->t);
            {
                MATRIX r;
                SVECTOR e;

                e.vx = 0x155;
                e.vy = 0;
                e.vz = 0;
                Rot35r(&r, &e, &d);
            }
            VecCopyL35(&c, &d);
            VecRotate(mat, &c, &c);
            rev = m->m_110;
            // The address in a local declared after `pos` and `vel`, set here: its spill slot
            // (0xBC) then comes before `mat->t`'s (0xC0), as the original's.
            ang = &m->m_138;
            // dr before the call, as the original (its subu in the call's delay slot)
            dr = rev - m->m_114;
            VecNegToV(&d, ang);
            VecCopyL35(&c, &d);
            pos = &m->m_9C;
            vel = &m->m_A8;
            if (m->m_14A && (f & 2)) {
                switch (o->m_race->m_10->m_state) {
                case 1:
                case 2:
                case 6:
                    // A workaround: the do { } while (0) weighs this use of dr as a loop's,
                    // so dr's priority (3 * 10 / 73) beats b's (4 * 29 / 327) and dr takes $s5
                    // before b, as the original. Without it b takes $s5 (11 off).
                    do {
                        if (dr < -0x800) {
                            ParticlesEmit(&gParticles, 4, pos, vel, &c, rev + 0x333);
                        }
                    } while (0);
                    break;
                case 3:
                case 4:
                case 7:
                case 8:
                    if (dr < -0x1000 && !kind) {
                        int s = D_800C68BC;

                        // The original's dead `andi $v0, $v0, 0x3` after the call: two
                        // identical arms that jump2 cross-jumps (a workaround; the source's
                        // arms presumably differed).
                        if (func_800B6318() & 3) {
                            ParticlesEmit(&gParticles, s, pos, vel, &c, rev);
                        } else {
                            ParticlesEmit(&gParticles, s, pos, vel, &c, rev);
                        }
                    }
                    break;
                }
            }
            {
                Pool35 *pl = gSkidMarks;

                if (pl->m_00) {
                    if (!m->m_14A) {
                        b->m_538 = -1;
                    } else if (!(f & 2) || !(dr < -0x333)) {
                        b->m_538 = -1;
                    } else {
                        int c = b->m_53C;
                        MATRIX *mm = m->m_34;

                        if (m->m_14B && b->m_538 != -1) {
                            if (Abs35(pos->vy - vel->vy) >= 0x334) {
                                b->m_538 = -1;
                            } else {
                                b->m_538 = SkidMarksAdd(pl, b->m_538, mm, pos, c);
                            }
                        } else {
                            b->m_538 = SkidMarksStart(pl, mm, pos, c);
                        }
                    }
                }
            }
            if (f & 2) {
                int s;
                int g;
                int v;
                Vector3 h; // 0x48
                Vector3 k; // 0x58
                int top;

                // m_E4 read before s's clamp into its own value: the subtraction on both
                // sides of the branch (one in the delay slot), g in $s3
                s = m->m_110;
                top = m->m_E4;
                if (s < 0) {
                    s = 0;
                }
                g = top - s;
                v = g < 0 ? 0 : g;
                if (m->m_58) {
                    if (v < s) {
                        v = s;
                    }
                } else {
                    v >>= 2;
                }
                v >>= 4;
                if (!(u8)m->m_58 && !kind) {
                    v >>= 9;
                }
                if (v <= 0) {
                    continue;
                }
                SetVec35(&h, 0, 0, 0x1800);
                Xform35(mat, &h, &d);
                {
                    SVECTOR e;

                    e.vx = 0x155;
                    e.vy = 0;
                    e.vz = 0;
                    Rot35(&e, &k);
                }
                VecCopyL35(&h, &k);
                VecRotate(mat, &h, &h);
                switch (o->m_race->m_10->m_state) {
                case 1:
                case 2:
                case 6:
                    VecNegToV(&k, ang);
                    VecCopyL35(&h, &k);
                    if (g > 0x2000) {
                        ParticlesEmit(&gParticles, 4, pos, vel, &h, s);
                    }
                    ParticlesEmit(&gParticles, 9, pos, vel, &h, s);
                    break;
                case 3:
                case 4:
                case 7:
                case 8: {
                    int id = (&D_800C68DC_s)[kind];

                    if (id < 0) {
                        continue;
                    }
                    s = (func_800B6318() & 0xFFF) + 0x800;
                    ParticlesEmit(&gParticles, id, pos, vel, &h, s);
                    break;
                }
                }
            }
        }
    }
}

extern "C" {
extern s8 D_800C5E09;
void func_80062440(RaceEntry *b);
void RaceEntryStep(CModuleMr3 *o, RaceEntry *b);
int func_800593CC(CModuleMr3 *o, int i, RaceEntry *b);
int func_80063A5C(Body35 *b);
int func_80056B68(CModuleMr3 *o, int i);
int func_80056CD4(CModuleMr3 *o, int i, RaceEntry *b);
void func_80060980(RaceEntry *b, u8 *p);
void MotoCrashedStep(Body35 *b);
void func_80062098(RaceEntry *b, void *c);
void func_800583BC(CModuleMr3 *o);
void func_80051114(RaceEntry *b);
int func_80059ECC(CModuleMr3 *o);
int func_800589B0(CModuleMr3 *o);
}

/* The race's frame: the camera, then the bikes' updates in turn, several on the scratchpad's
 * stack. */
int func_800589B0(CModuleMr3 *o) {
    int pl = o->m_race->m_1E24[0];

    SPAD_STACK(0x1F8003F8);
    TrackUpdate(o->m_3EC, (CModuleMr3 *)o);
    SPAD_STACK_END();
    {
        int i;
        RaceEntry *b;

        for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
            if (((u32)b->m_flags >> 6) & 1) {
                b->m_188 = 0;
                b->m_185 = 0;
                if (b->m_18A) {
                    b->m_18A = 0;
                    b->m_185 = 1;
                    func_80062440(b);
                }
            }
        }
    }
    if (!(o->m_race->m_00 & 0x3D)) {
        func_800591D4(o);
    }
    SPAD_STACK(0x1F8003F8);
    func_80058FCC(o);
    SPAD_STACK_END();
    {
        int i;
        RaceEntry *b;

        for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
            if ((((u32)b->m_flags >> 6) & 1) && !b->m_189) {
                SPAD_STACK(0x1F8003F8);
                RaceEntryStep(o, b);
                SPAD_STACK_END();
            }
        }
    }
    {
        Race *r = o->m_race;

        if (!(r->m_00 & 0x3C)) {
            {
                int i;
                RaceEntry *b;

                for (i = 0, b = r->m_entries; i < 5; b++, i++) {
                    if (((u32)b->m_flags >> 6) & 1) {
                        func_800593CC(o, i, b);
                    }
                }
            }
        }
    }
    {
        int i;
        RaceEntry *b;

        for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
            if (((u32)b->m_flags >> 6) & 1) {
                int t = func_80063A5C(BIKE35(b));

                if (b->m_34 < t) {
                    b->m_34 = t;
                    if (b->m_43 != -1) {
                        o->m_race->m_1E14[b->m_43] = gTimerNow.m_t;
                        o->m_race->m_1E1C[b->m_43] = -1;
                    }
                }
                func_80056B68(o, i);
            }
        }
    }
    {
        Race *r = o->m_race;

        if (!(r->m_00 & 0x3C)) {
            {
                int i;
                RaceEntry *b;

                for (i = 0, b = r->m_entries; i < 5; b++, i++) {
                    if ((((u32)b->m_flags >> 6) & 1) && (u32)(b->m_flagBytes[1] - 3) >= 2) {
                        func_80056CD4(o, i, b);
                    }
                }
            }
        }
    }
    {
        int i;
        RaceEntry *b;

        for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
            if (((u32)b->m_flags >> 6) & 1) {
                SPAD_STACK(0x1F8003F8);
                func_80060980(b, (u8 *)o->m_3E4 + 4);
                SPAD_STACK_END();
                if (i == pl && !o->m_304) {
                    if (b->m_326) {
                        ReplayInputAddEvent(o->m_308, 4, b->m_3DD);
                    } else if (b->m_3D2 > 0) {
                        ReplayInputAddEvent(o->m_308, 6, b->m_3D2);
                    }
                }
                b->m_0E += b->m_3D2;
                b->m_3D2 = 0;
                if (b->m_0E > 0) {
                    if (b->m_0E > 100) {
                        b->m_0C += 10;
                        b->m_0E -= 10;
                    } else if (b->m_0E > 50) {
                        b->m_0C += 5;
                        b->m_0E -= 5;
                    } else if (b->m_0E > 30) {
                        b->m_0C += 2;
                        b->m_0E -= 2;
                    } else {
                        b->m_0C += 1;
                        b->m_0E -= 1;
                    }
                }
            }
        }
    }
    {
        int i;
        RaceEntry *b;

        for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
            if (((u32)b->m_flags >> 6) & 1) {
                if (i == pl && D_800C5E09) {
                    D_800C5E09 = 0;
                    b->m_188 = 1;
                }
                if (b->m_189 && BIKE35(b)->m_59) {
                    MotoCrashedStep(BIKE35(b));
                }
                if (b->m_188 && i == pl && !o->m_304) {
                    ReplayInputAddEvent(o->m_308, 2, 0);
                }
                SPAD_STACK(0x1F8003F8);
                func_80062098(b, o->m_C6C);
                SPAD_STACK_END();
            }
        }
    }
    SPAD_STACK(0x1F8003F8);
    func_800583BC(o);
    SPAD_STACK_END();
    {
        int i;
        RaceEntry *b;

        for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
            if (((u32)b->m_flags >> 6) & 1) {
                SPAD_STACK(0x1F8003F8);
                func_80051114(b);
                SPAD_STACK_END();
            }
        }
    }
    SPAD_STACK(0x1F8003F8);
    func_80058070(o);
    SPAD_STACK_END();
    {
        int n = 0;

        {
            int i;
            RaceEntry *b;

            for (i = 0, b = o->m_race->m_entries; i < 5; b++, i++) {
                if ((b->m_flags & 0x7E) == 0x42) {
                    RumbleUpdate(&o->m_rumble, n, b);
                    n++;
                }
            }
        }
    }
    func_80059ECC(o);
    return 1;
}

int func_80058FCC(CModuleMr3 *o) {
    Track *c = o->m_3EC;

    if (c->m_enabled) {
        RaceEntry *b = c->m_74->m_bike->m_pos.m_next;

        if (b && (int)(b->m_flags << 26) >> 27 == 2) {
            Body35 *m = BIKE35(b);
            int st, v;

            func_80068900(m, c);
            func_80063A68((Body35 *)c->m_74->m_bike, o);
            if (((Group35 *)o->m_3F4)->m_2C) {
                int i;
                RaceEntry *p = o->m_race->m_entries;

                for (i = 0; i < 5; i++, p++) {
                    if ((p->m_flags & 0x7E) == 0x44) {
                        func_8007356C((Group35 *)o->m_3F4, BIKE35(p), c);
                    }
                }
            }
            func_800681A4(m, b, o, o->m_race->m_10, c);
            st = o->m_race->m_1E08;
            if (st == 5 || st == 7 || st == 3 || st == 4) {
                v = 0xFF;
            } else {
                v = 0;
            }
            switch (b->m_flagBytes[1]) {
            case 1:
                func_800653F4(m, 0, c);
                break;
            case 2:
                func_800653F4(m, v, c);
                break;
            case 3:
            case 4:
                func_800653F4(m, v, c);
                break;
            default:
                break;
            }
            func_80065954(m, o);
            func_80068B60(m, o->m_C6C, o);
            func_800663AC(m, o);
            func_800692EC(m);
            func_800678C8(m, c);
        }
    }
    return 1;
}

/* The places after a step, and the text when the player's changes. */
void func_800591D4(CModuleMr3 *race) {
    CModuleMr3 *o = race;
    int k = -1;
    int place = -1;
    int on = 0;

    if (!o->m_304) {
        if (o->m_race->m_00 & 0x54) {
            on = 1;
        }
    } else {
        o->m_468[0] = o->m_race->m_placeOf[o->m_470[0]];
    }
    if (on) {
        k = o->m_race->m_1E24[0];
        place = o->m_race->m_placeOf[k];
    }
    func_8004FFE4(o->m_race, o->m_304);
    if (place != -1 && on && o->m_race->m_placeOf[k] != place) {
        ReplayInputAddEvent(o->m_308, 1, o->m_race->m_placeOf[k]);
    }
    if (o->m_304) {
        Race *r = o->m_race;

        if ((u32)r->m_1DF4 < (u32)(r->m_1E04 * 5) / 6) {
            int i = o->m_470[0];
            int was = o->m_468[0];
            int now = r->m_placeOf[i];

            if (was >= 0 && now >= 0 && now != was) {
                if (was < now) {
                    on = r->m_byPlace[was];
                } else {
                    on = i;
                }
                if (D_800CB3C4 != on) {
                    int f = 0;

                    if ((u32)(r->m_10->m_state - 1) < 3 && gGameTrack != 14) {
                        f = gGameTrack != 15;
                    }
                    GameMenuShowCaption(o->m_B8, "Replay_Pilote", 3000, 0, on, 0, f);
                    D_800CB3C4 = on;
                }
            }
        }
    }
}
