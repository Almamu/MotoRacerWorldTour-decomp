#include "common.h"
#include "langimg/display.h"
#include "langimg/motor.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/gamestate.h"
#include "langimg/mr3.h"
#include "langimg/bike.h"
#include "langimg/rumble.h"
#include "langimg/anim.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "match.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/race.h"
#include "langimg/vtable.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-39-langimg-chunk38.md). */

extern "C" {
// A bike's controls (what func_8005F380 clears)
struct Ctl38 {
    short m_00;
    short m_02;
    s8 m_04;
    s8 m_05;
    s8 m_06;
    s8 m_07;
    s8 m_08;
    s8 m_09;
    s8 m_0A;
    s8 m_0B;
    s8 m_0C;
    s8 m_0D;
    s8 m_0E;
    s8 m_0F;
    struct {
        int m_00;
        int m_04;
        int m_08;
    } m_10[32];
    int m_190;
    int m_194;
    int m_198;
    u8 m_19C[8];
    short m_1A4;
    u8 m_1A6[6];
    struct {
        int m_00;
        int m_04;
        int m_08;
        int m_0C;
    } m_1AC[24];
};
// An 11-byte name ("n_curmotoX", copied as a block)
struct Name38 {
    s8 m_00[11];
};
struct Stat38 {
    u8 m_00[0x100];
    s8 *m_100;
};
// An entry's bike, a CobjetMotoHumain (race.h's m_bike is the bikes' common base)
#define BIKE38(e) ((CobjetMotoHumain *)(e)->m_bike)
// What Mr3ReplayRestore copies from
struct Rec38 {
    int m_00;
    int m_04;
    short m_08;
    short m_0A;
};
struct Blk38 {
    int m_00[0x28];
};
struct Blk38b {
    int m_00[5];
};
struct Cfg38 {
    u8 m_00[0x40];
    Blk38 m_40;
    u8 m_E0[8];
    int m_E8;
    u8 m_EC[4];
    int m_F0;
    u8 m_F4[4];
    Rec38 m_F8;
    int m_104;
    Blk38b m_108;
    u8 m_11C[0x14];
    int m_130;
};
// A GCC 2 vtable entry
struct Vt38 {
    short m_delta;
    short m_index;
    void *m_func;
};
// A camera: its matrix, its position at 0xF8
struct Cam38 {
    struct MATRIX m_00;
    u8 m_20[0xD8];
    Vector3 m_F8;
};
struct Ghost38 {
    u8 m_00[8];
    struct Ghm38 *m_08;
};
struct Ghm38 {
    u8 m_00[0x34];
    struct MATRIX *m_34;
};
// What Mr3Start is given
struct Arg38 {
    u8 m_00[4];
    int m_04;
    int m_08;
    int m_0C;
};
// The track's bump maps by surface
struct Bump38 {
    u8 *m_00[8];
    u8 m_20[8]; // each surface's map
};

extern int D_800D5F6C, gGameTrack, D_800D5F44, gGameRaceFlags, D_800D5EC4;
extern int D_800C4938, D_800CBE90, D_800CBE94;
extern int gReplayPathPlayed, gReplayPathRecorded; // tables, each addressed as one la
extern int D_800D5E70;                             // a record table, addressed as one la
// The records tables (0x98 bytes a track), declared small: each addressed as one la
extern int gGameRecords, D_800D53E0;
typedef u8 Rec38s[0x98];
extern int D_800D4974;    // each player's automatic setting, declared small (one la)
extern Name38 D_800C6AD4; // "n_curmotoX"
int func_8004AB7C(struct Cfg38 *r);
int func_80050E88(int a);
void ReplayPathAlloc(int *a);
void func_8006FE5C(int *a);
void ReplayPathClear(int *a);
void func_800505BC(Race *r, Arg38 *c);
void func_80050A4C(Race *r);
void func_80064AA0(CobjetMotoHumain *m, CModuleMr3 *o, struct RaceEntry *b, int k);
struct Ply40;
void func_800614C0(Ply40 *p, int i);
void func_80061510(Ply40 *p, Cobjet *o);
void SfxBikeSetup(int i, struct RaceEntry *b);
void func_800542A4(CModuleMr3 *o);
void func_80051060(struct RaceEntry *b, CModuleMr3 *o);
void func_800550C0(CModuleMr3 *o);
void func_80086A50(void *a, int b, int c);
void SceneSoundResolve(void);
int Mr3Start(CModuleMr3 *o, Arg38 *c);
extern int D_800CB3C8;
extern int D_800CB3D0;
extern int gGameMode;
// Reached with lui here and with $gp by the old chunk_39's code (its --small-externs), so a second
// name for the lui: ASPSX reached a symbol with lui until it knew its size, and evidently learned
// this one's between the two parts (a definition there? docs/data_map.md). A workaround.
extern int D_800CB410_lui;
__asm__(".set D_800CB410_lui, D_800CB410");
extern int gReplayDesyncs;
extern int D_800D5FD8;
extern int D_800C8DBC;

void func_8008788C(int *a, int b);
void func_8008784C(int *a);
void func_800643E4(CobjetMotoHumain *s);
void MotoPlace(CobjetMotoHumain *s);
void MotoReset(CobjetMotoHumain *s);
void MotoSetMotor(CobjetMotoHumain *s);
void MotoSetFrameTime(CobjetMotoHumain *s, short t);
int ReplayInputSetControls(void *m, int a, Ctl38 *c);
void ReplayInputSetParity(void *m, CobjetMotoHumain *s);
int func_8006C064(void *m, short t);
int ReplayInputRecord(void *m);
int ReplayInputPlay(void *m, Ctl38 *c, short *v);
void *ReplayInputEvent(void *m);
int ReplayInputCheckParity(void *m, CobjetMotoHumain *s);
void func_8005108C(RaceEntry *b, int a);
struct Ent39;
void func_8005F464(Ent39 *e);
void func_8005DAF4(void);
void func_8005DB30(void);
void RaceEntryControls(CModuleMr3 *o, int *f, RaceEntry *b);
int Mr3RecordControls(CModuleMr3 *o, int f, Ctl38 *c);
int Mr3ReplayRestore(CModuleMr3 *o, Cfg38 *c);
Ctl38 *func_8005F358(Ctl38 *c);
void func_8005F380(Ctl38 *c);

// A bike's settings (0x3C bytes) and a rider's (0x54), by index
struct Set38 {
    int m_00[0xF];
};
struct Rider38 {
    int m_00[0x15];
};
struct Pick38 {
    u8 m_00[8];
    Set38 m_08;
    Rider38 m_44;
};
// The game's options (chunk_51's)
struct Opts38 {
    u8 m_00[0x118];
    int m_118, m_11C; // each player's bike, or -1
    int m_120, m_124; // each player's rider, or -1
    int m_128, m_12C;
    u8 m_130[0x1574];
    int m_16A4; // two players
};
extern Pick38 *D_800C6FB8; // the picks by index (indexed by bytes)
extern Set38 D_800C71C4, D_800C725C;
extern Rider38 D_800C7200, D_800C7298;
void func_800AFB98(int n);
void func_8005F0D4(void);
void func_80096E28(void *e, Vector3 *out, int shift);
int MotoHitWall(CobjetMotoHumain *m, int front, int back, Vector3 n0, Vector3 n1, Vector3 p0,
                Vector3 p1, int k);
}

static inline void VecCopyL38(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

// The run's bike k, or 0
static inline RaceEntry *Bike38At(Race *r, int k) {
    RaceEntry *b = 0;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    return b;
}

int func_80044D0C__ret(CModuleMr3 *o, Arg38 *c) __asm__("CModuleKeepStart");

// Starts a race: the module's tables, the replay, the bikes and their places, the ghost, the
// background colour. What matched it: the background colour stored into both drawing
// environments as direct fields, a loop counter of its own in every loop, the loops over the bikes
// through a pointer set once before each, the tables declared small so each address is one `la`,
// the bikes' loop's first bike read before `n = 0; i = 0;`, the off loop's offset written
// `n * 0x330`, two do-whiles that weigh registers in global alloc (around the m_1E39 block and
// the ghost's CobjetListSet), and the name loop's `m = 0` set inside `if (x)`. Set before the
// test, the beqz's delay slot is filled from before it (fill_simple_delay_slots), which leaves a
// (use) marker for `m`'s $a1; reorg's liveness then counts $a1 live after the TrackHasGates loop,
// and that loop's `k = 0` ($a1) can't go in the bnez's delay slot, which takes the 0x44 instead.
int Mr3Start(CModuleMr3 *o, Arg38 *c) {
    int r = 1;
    int n;
    Race *run;

    gRace = (CModuleMr3 *)gModuleAdding;
    if (D_800D5F6C == 2) {
        if (o->m_2FC && func_8004AB7C((Cfg38 *)o->m_2FC) &&
            Mr3ReplayRestore(o, (Cfg38 *)o->m_2FC)) {
            *(int *)o->m_308 = ((Cfg38 *)o->m_2FC)->m_F0;
            o->m_304 = r;
        }
        c->m_04 = ((Cfg38 *)o->m_2FC)->m_E8;
        c->m_0C = func_80050E88(gGameTrack);
        c->m_08 = D_800D5F44;
    }
    gGameRaceFlags = 0;
    D_800D5EC4 = 0;
    gCobjetAnims = o->m_70;
    D_800C4938 = o->m_74;
    gModels = o->m_78;
    D_800CBE90 = o->m_7C;
    o->m_2F8 = 0;
    D_800CBE94 = o->m_80;
    func_80044D0C__ret(o, c);
    o->m_race->m_laps = c->m_08;
    {
        Vt38 *v = (Vt38 *)&o->m_vtable[25];

        r = ((int (*)(void *, Arg38 *))v->m_func)((char *)o + v->m_delta, c);
    }
    o->m_30C = -1;
    if (((Ghost38 *)o->m_464)->m_08) {
        MATRIX *src = ((Ghost38 *)o->m_464)->m_08->m_34;
        int k;

        for (k = 2; k >= 0; k--) {
            Vector3 v;
            int x, y, z;

            ((Cam38 *)o->m_444[k])->m_00 = *src;
            ((Cam38 *)o->m_444[k])->m_00.t[0] = ((Cam38 *)o->m_444[k])->m_00.t[1] =
                ((Cam38 *)o->m_444[k])->m_00.t[2] = 0;
            x = src->t[0];
            y = src->t[1];
            z = src->t[2];
            v.vx = x;
            v.vy = y;
            v.vz = z;
            VecCopyL38(&((Cam38 *)o->m_444[k])->m_F8, &v);
        }
    }
    o->m_race->m_1E39 = 0;
    o->m_race->m_1E3C = 0;
    run = o->m_race;
    if (!(run->m_00 & 0xA8)) {
        do {
            if (run->m_00 & 0x103) {
                run->m_1E3C = &D_800D5E70;
            } else {
                if (gGameMode == 4) {
                    run->m_1E3C = ((Rec38s *)&gGameRecords)[gGameTrack];
                } else {
                    run->m_1E3C = ((Rec38s *)&D_800D53E0)[gGameTrack];
                }
                o->m_race->m_1E39 = 2;
            }
            run = o->m_race;
        } while (0);
    }
    if (!run->m_1E3C || D_800D5F6C) {
        run->m_1E39 = 0;
    }
    o->m_304 = 0;
    if (o->m_race->m_00 & 0x102) {
        ReplayPathAlloc(&gReplayPathPlayed);
        func_8006FE5C(&gReplayPathPlayed);
        ReplayPathAlloc(&gReplayPathRecorded);
        ReplayPathClear(&gReplayPathRecorded);
    }
    func_800505BC(o->m_race, c);
    if (!TrackHasGates(o->m_3EC)) {
        int k = 0;
        RaceEntry *b = o->m_race->m_entries;

        for (; k < 5; k++, b++) {
            if ((b->m_flags & 0x7E) == 0x44) {
                b->m_flags &= ~0x40;
            }
        }
    }
    func_80050A4C(o->m_race);
    for (int i = 0; i < 5; i++) {
        Name38 name;
        void *x;
        CobjetMotoHumain *m;

        name = D_800C6AD4;
        name.m_00[9] = '1' + i;
        x = CobjetListFind((CobjetList *)o->m_74, (const char *)&name, 10);
        if (x) {
            RaceEntry *b;

            // m's 0 set here, not before the test: see the comment above
            m = 0;
            b = Bike38At(o->m_race, i);

            if (b && (((u32)b->m_flags >> 6) & 1)) {
                m = BIKE38(b);
            }
            if (m) {
                CobjetSetMatrix((Cobjet *)x, m->m_34, 0);
            }
        }
    }
    run = o->m_race;
    {
        RaceEntry *b = run->m_entries;

        for (int i = 0; i < 5; i++, b++) {
            if (((u32)b->m_flags >> 6) & 1) {
                Mr3ResetBike(o, i);
            }
        }
    }
    {
        int i = 0;

        run = o->m_race;
        for (; i < 2; i++) {
            RaceEntry *b = Bike38At(run, run->m_1E24[i]);

            if (b) {
                CobjetMotoHumain *m = BIKE38(b);

                if ((u32)(run->m_10->m_state - 1) < 3 && gGameTrack != 16 && gGameTrack != 17 &&
                    gGameMode != 4) {
                    m->m_automatic = (&D_800D4974)[i] == 0;
                } else {
                    m->m_automatic = 1;
                }
                run = o->m_race;
            }
        }
    }
    if (run->m_1F58) {
        RaceEntry *b = Bike38At(run, run->m_1E24[0]);

        ((CobjetMotoHumain *)run->m_1F58)->m_54 = b;
        Mr3SetupBike(o, (CobjetMotoHumain *)o->m_race->m_1F58, 2, b->m_08);
        run = o->m_race;
    }
    {
        int i;
        Motor *motor;
        RaceEntry *b;

        RaceEntry *e = Bike38At(run, run->m_1E24[0]);

        n = 0;
        i = 0;
        motor = BIKE38(e)->m_motor;
        b = run->m_entries;
        for (; i < 5; b++, i++) {
            if ((b->m_flags & 0x7E) == 0x44) {
                func_80064AA0(BIKE38(b), o, b, n);
                n++;
                BIKE38(b)->m_topSpeed = motor->m_topSpeed;
            }
        }
    }
    if (o->m_race->m_1F58) {
        func_80064AA0((CobjetMotoHumain *)o->m_race->m_1F58, o,
                      (RaceEntry *)((CobjetMotoHumain *)o->m_race->m_1F58)->m_54, 0);
    }
    TrackGroupAi(o->m_3EC, o);
    o->m_344 = CobjetListFreeSlot((CobjetList *)o->m_74);
    {
        RaceEntry *b = o->m_race->m_entries;

        for (int i = 0; i < 5; i++, b++) {
            if (b->m_bike) {
                CobjetListSet((CobjetList *)o->m_74, o->m_344, (Cobjet *)b->m_bike);
                o->m_344 = CobjetListFreeSlot((CobjetList *)o->m_74);
            }
        }
    }
    if (o->m_race->m_1F58) {
        do {
            CobjetListSet((CobjetList *)o->m_74, o->m_344, (Cobjet *)o->m_race->m_1F58);
            o->m_344 = CobjetListFreeSlot((CobjetList *)o->m_74);
        } while (0);
    }
    {
        int i = 0;
        RaceEntry *b = o->m_race->m_entries;

        for (; i < 5; i++, b++) {
            if (((u32)b->m_flags >> 6) & 1) {
                func_800614C0((Ply40 *)o, i);
            }
        }
    }
    if (o->m_race->m_1F58) {
        func_80061510((Ply40 *)o, (Cobjet *)o->m_race->m_1F58);
    }
    {
        int i = 0;
        RaceEntry *b = o->m_race->m_entries;

        for (; i < 5; i++, b++) {
            SfxBikeSetup(i, b);
        }
    }
    func_800542A4(o);
    {
        int i = 0;
        int n = 0;
        RaceEntry *b = o->m_race->m_entries;

        for (; i < 5; i++, b++) {
            if ((b->m_flags & 0x7E) == 0x42) {
                b->m_28 = (Ctl38 *)((u8 *)o->m_2F0 + n * 0x330);
                n++;
            }
        }
    }
    for (int i = 1; i >= 0; i--) {
        o->m_470[i] = -1;
    }
    Mr3RaceInit(o);
    o->m_2F4 = 1;
    {
        Display *h = gDisplay;
        u8 *col = h->m_bg;

        col[0] = o->m_race->m_10->m_534[0];
        col[1] = o->m_race->m_10->m_534[1];
        col[2] = o->m_race->m_10->m_534[2];
        h->m_draw[0].r0 = col[0];
        h->m_draw[0].g0 = col[1];
        h->m_draw[0].b0 = col[2];
        h->m_draw[1].r0 = col[0];
        h->m_draw[1].g0 = col[1];
        h->m_draw[1].b0 = col[2];
    }
    {
        RaceEntry *b = o->m_race->m_entries;

        for (int i = 0; i < 5; i++, b++) {
            func_80051060(b, o);
        }
    }
    func_800550C0(o);
    if (o->m_484) {
        func_80086A50(o->m_484, 20, 150);
    }
    gRace = 0;
    ((void (*)(CModuleMr3 *))func_8005F0D4)(o);
    SceneSoundResolve();
    return r;
}

void func_8005DAF4(void) {
    if (--D_800CB3C8 == 0) {
        func_8008788C(&D_800CB3D0, 2);
    }
}

void func_8005DB30(void) {
    if (++D_800CB3C8 == 1) {
        func_8008784C(&D_800CB3D0);
    }
}

void Mr3ResetBike(CModuleMr3 *o, int k) {
    Race *r = o->m_race;
    RaceEntry *b = 0;
    CobjetMotoHumain *s;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    s = BIKE38(b);
    if (b->m_28) {
        func_8005F380((Ctl38 *)b->m_28);
    }
    s->m_54 = b;
    Mr3SetupBike(o, s, (int)((u32)b->m_flags << 26) >> 27, b->m_08);
}

int Mr3SetupBike(CModuleMr3 *o, CobjetMotoHumain *s, int kind, int k) {
    int r = 0;
    MotorSetup *n; // the player's setup (GameStateCurrentSetup's)

    if (kind == 2) {
        r = 1;
        func_800643E4(s);
    } else if (kind == 1) {
        // The slot through a copy: with k itself cleared the mode took $a0, not $v1
        int slot = k;

        if (o->m_race->m_00 == 8 || o->m_race->m_00 == 4 || o->m_race->m_00 == 0x20 ||
            o->m_race->m_00 == 0x10 || gGameMode == 1 || gGameMode == 3) {
            slot = 0;
        }
        s->m_motor = &o->m_388[slot];
        n = GameStateCurrentSetup((GameState *)&gGameStateSmall);
        if (n) {
            s->m_motor->m_config.m_setups[1] = *n;
            s->m_motor->m_setup = 1;
            MotorApplySetup(&s->m_motor->m_config, s->m_motor->m_setup, s->m_motor);
        }
        MotoReset(s);
        MotoSetMotor(s);
        MotoPlace(s);
        r = 1;
    }
    return r;
}

int Mr3PlaceBike(CModuleMr3 *o, int k) {
    int ok = 0;
    Race *r = o->m_race;
    RaceEntry *b = 0;
    CobjetMotoHumain *s;

    if (k >= 0) {
        b = &r->m_entries[k];
    }
    s = BIKE38(b);
    if (*((Stat38 *)b->m_2C)->m_100) {
        int kind = (int)((u32)b->m_flags << 26) >> 27;

        if (kind == 2) {
            ok = 1;
            func_800643E4(s);
        } else if (kind == 1) {
            ok = 1;
            MotoPlace(s);
        }
    }
    return ok;
}

/* A bike's controls for the frame: the pressed and held buttons merged, the steering ones (4, 8)
 * dropped when the stick already points that way, and the bike's mode applied. The original reads
 * the run's word at 0x1E08 after the first call and drops it (a volatile read, in a do-while(0)
 * for its place); the flags are written through the parameter itself but for the 2 of modes 3
 * and 4, and the parameters are copied into locals in the order b, o, f (all the permuter's). */
void RaceEntryControls(CModuleMr3 *o_p, int *f_p, RaceEntry *b_p) {
    RaceEntry *b = b_p;
    CModuleMr3 *o = o_p;
    int *f = f_p;
    Ctl38 *c = (Ctl38 *)b->m_28;

    *f_p = (short)(c->m_02 | c->m_00);
    c->m_02 = 0;
    if ((*f_p & 4) && c->m_04 >= 0) {
        *f_p &= ~4;
    }
    if ((*f_p & 8) && c->m_04 <= 0) {
        *f_p &= ~8;
    }
    if (!(*f_p & 0xC)) {
        c->m_04 = 0;
    }
    switch (b->m_flagBytes[1]) {
    case 0:
    case 2:
        break;
    case 1:
        *f_p |= 2;
        break;
    case 3:
    case 4:
        *f = 2;
        c->m_09 = 0;
        c->m_05 = -0x7F;
        break;
    }
    Mr3RecordControls(o, *f_p, c);
    do {
        *(volatile int *)&o->m_race->m_1E08;
    } while (0);
    MotoSetFrameTime(BIKE38(b), gTimerFrameMs);
}

int Mr3RecordControls(CModuleMr3 *o, int f, Ctl38 *c) {
    int i;
    RaceEntry *b;

    if (!o->m_308) {
        return 0;
    }
    if (!(o->m_race->m_00 & 0x54) || o->m_304) {
        return 1;
    }
    i = 0;
    b = o->m_race->m_entries;
    do {
        if ((b->m_flags & 0x7E) == 0x42) {
            ReplayInputSetControls(o->m_308, f, c);
            break;
        }
        b++;
    } while (++i < 5);
    return 1;
}

// The record's two halves (its words are copied at their offsets by the caller)
static inline void RecHalves38(Rec38 *d, Rec38 *s) {
    d->m_08 = s->m_08;
    d->m_0A = s->m_0A;
}

int Mr3ReplayRestore(CModuleMr3 *o, Cfg38 *c) {
    int r = 0;

    if (c) {
        *(Blk38 *)o->m_race->m_F4 = c->m_40;
        *(Blk38b *)o->m_race->m_194 = c->m_108;
        {
            Race *run = o->m_race;

            ((Rec38 *)run->m_1DF8)->m_00 = c->m_F8.m_00;
            ((Rec38 *)run->m_1DF8)->m_04 = c->m_F8.m_04;
            RecHalves38((Rec38 *)run->m_1DF8, &c->m_F8);
        }
        o->m_race->m_1E04 = c->m_104;
        D_800C8DBC = c->m_130;
        r = 1;
    }
    return r;
}

int Mr3ReplayRecord(CModuleMr3 *o) {
    int r = 0;
    int i;
    RaceEntry *b;

    if (!o->m_308) {
        return 0;
    }
    if (!(o->m_race->m_00 & 0x54)) {
        return 0;
    }
    if (o->m_304) {
        return 0;
    }
    i = 0;
    b = o->m_race->m_entries;
    do {
        int one = 1;

        if (((u32)b->m_flags >> 6) & 1 && (int)((u32)b->m_flags << 26) >> 27 == one) {
            int t = gTimerFrameMs;

            if (t) {
                ReplayInputSetParity(o->m_308, BIKE38(b));
                func_8006C064(o->m_308, t);
                r = ReplayInputRecord(o->m_308);
            }
            break;
        }
        b++;
    } while (++i < 5);
    return r;
}

int Mr3ReplayPlay(CModuleMr3 *o) {
    short v;
    int r = -1;
    int i;
    RaceEntry *b;

    if (o->m_304) {
        int one = 1;

        i = 0;
        b = o->m_race->m_entries;
        do {
            if (((u32)b->m_flags >> 6) & 1 && (int)((u32)b->m_flags << 26) >> 27 == one) {
                if (!D_800CB410_lui && ReplayInputPlay(o->m_308, (Ctl38 *)b->m_28, &v)) {
                    r = v;
                    ReplayInputEvent(o->m_308);
                } else {
                    func_8005108C(b, 3);
                }
                break;
            }
            b++;
        } while (++i < 5);
    }
    return r;
}

void Mr3ReplayCheck(CModuleMr3 *o) {
    int i;
    RaceEntry *b;

    if (o->m_304) {
        i = 0;
        b = o->m_race->m_entries;
        do {
            int one = 1;
            int two = 2;

            if (((u32)b->m_flags >> 6) & 1 && (int)((u32)b->m_flags << 26) >> 27 == one) {
                if (!gTimerFrameMs) {
                    continue;
                }
                ReplayInputCheckParity(o->m_308, BIKE38(b));
                if (gReplayDesyncs > 0x28 && b->m_flagBytes[1] == two) {
                    D_800D5FD8 |= 2;
                    func_8005108C(b, 3);
                }
                break;
            }
            b++;
        } while (++i < 5);
    }
}

extern "C" {
int ReplayPathHasFrames(int *t);
int ReplayPathHasRoom(int *t);
int ReplayPathPlay(int *t, int dt, Vector3 *pos, SVECTOR *rot);
void ReplayPathRecord(int *t, int dt, Vector3 pos, SVECTOR rot);
// Codegen: declared void (vecmath.h's returns d), as its caller matches
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void func_80051884(RaceEntry *b);
void MotoFrameStart(CobjetMotoHumain *m);
void MotoDriveStep(CobjetMotoHumain *m, int a, int b);
void MotoGravity(CobjetMotoHumain *m);
void MotoSteer(CobjetMotoHumain *m, int a, int b);
void MotoGroundForce(CobjetMotoHumain *m);
void MotoAirDrag(CobjetMotoHumain *m);
void MotoSprings(CobjetMotoHumain *m);
void MotoGroundDrag(CobjetMotoHumain *m);
void func_8002E7EC(CobjetMotoHumain *m);
void func_8002A260(CobjetMotoHumain *m);
void MotoSpinStep(CobjetMotoHumain *m);
void MotoVelocityStep(CobjetMotoHumain *m);
void MotoMove(CobjetMotoHumain *m);
void MotoAirPitch(CobjetMotoHumain *m, int a, int b);
void MotoAccelPitch(CobjetMotoHumain *m);
void func_800634BC(CobjetMotoHumain *m, int a);
void MotoGroundContacts(CobjetMotoHumain *m, Vector3 *a, Vector3 *na, Vector3 *b, Vector3 *nb);
void MotoSuspensionPitch(CobjetMotoHumain *m);
void func_8002FF34(CobjetMotoHumain *m);
void MotoPitchStep(CobjetMotoHumain *m);
void MotoLanding(CobjetMotoHumain *m, int a, int b);
void MotoLimitStep(CobjetMotoHumain *m);
void MotoSurfaceGrip(CobjetMotoHumain *m);
void MotoGearbox(CobjetMotoHumain *m);
void MotoPoseParts(CobjetMotoHumain *m, RaceEntry *b, int a);
void MotoFrameEnd(CobjetMotoHumain *m);
void func_800642D0(CobjetMotoHumain *m);
int RaceEntryStep(CModuleMr3 *o, RaceEntry *b);
}

// The bump under a point, from the surface's map
static inline int Bump38At(CModuleMr3 *o, CollPos *c, Vector3 *p) {
    int s = ((s8 *)c->m_face)[4];
    u8 *map = ((Bump38 *)o->m_C64)->m_00[((Bump38 *)o->m_C64)->m_20[s & 7] & 7];

    int h;

    if (!map) {
        h = 0;
    } else {
        int x = (p->vx >> 9) & 0x3F;
        int z = (p->vz >> 3) & 0xFC0;

        h = (map[z + x] - 0x80) * 4;
    }
    return h;
}

/* A bike's step: the replay's bike set from the recording, a player's
 * bike through its physics, its wheels kept on the track. */
int RaceEntryStep(CModuleMr3 *o, RaceEntry *b) {
    int one = 1;
    int kind = (int)((u32)b->m_flags << 26) >> 27;

    if (kind == 3) {
        Race *r;

        o->m_race->m_1E0C &= ~4;
        r = o->m_race;
        if (b == Bike38At(r, r->m_1E2B[0]) && (r->m_00 & 0x102) && r->m_1E08 == kind) {
            if (ReplayPathHasFrames(&gReplayPathPlayed)) {
                r = o->m_race;
                if (r->m_00 != 2 || Bike38At(r, r->m_1E24[0])->m_lap >= 0) {
                    Vector3 pos;
                    SVECTOR rot;
                    MATRIX mt;
                    Vector3 d;
                    int dt = gTimerFrameMs;

                    if (ReplayPathPlay(&gReplayPathPlayed, dt, &pos, &rot)) {
                        CobjetMotoHumain *m;
                        int v;

                        rot.vz = -rot.vz;
                        m = BIKE38(b);
                        MatRotationV(&mt, &rot);
                        VecCopyL38((Vector3 *)mt.t, &pos);
                        *(SVECTOR *)&m->m_rx = rot;
                        m->m_rx = rot.vx;
                        m->m_ry = rot.vy;
                        m->m_rz = -rot.vz;
                        VecCopyL38(&m->m_pos, &pos);
                        *(MATRIX *)m->m_34 = mt;
                        VecSubToV(&d, &m->m_pos, &m->m_lastPos);
                        v = VecLength(&d);
                        v *= 1000;
                        v /= dt;
                        if (m->m_110 < v) {
                            m->m_braking = 0;
                            m->m_throttleHeld = 1;
                        } else {
                            m->m_braking = 1;
                            m->m_throttleHeld = 0;
                        }
                        m->m_110 = v;
                        m->m_10C = v;
                        VecCopyL38(&m->m_lastPos, &m->m_pos);
                        o->m_race->m_1E0C |= 4;
                    }
                }
            } else {
                func_8005108C(b, 3);
            }
        }
    } else if (kind == one) {
        CobjetMotoHumain *m;

        if (o->m_race->m_10->m_state == 5) {
            func_80051884(b);
        }
        m = BIKE38(b);
        if (m) {
            Ctl38 *c;
            int k7;
            int i, hit;
            Vector3 front, back, nf, nb, at;
            Vector3 *n;

            RaceEntryControls(o, (int *)m->m_state, b);
            MotoFrameStart(m);
            c = (Ctl38 *)b->m_28;
            MotoDriveStep(m, -c->m_05, c->m_09);
            MotoGravity(m);
            MotoSteer(m, c->m_04, c->m_08);
            MotoGroundForce(m);
            MotoAirDrag(m);
            MotoSprings(m);
            MotoGroundDrag(m);
            func_8002E7EC(m);
            func_8002A260(m);
            MotoSpinStep(m);
            MotoVelocityStep(m);
            MotoMove(m);
            k7 = c->m_07;
            MotoAirPitch(m, k7, c->m_0A);
            MotoAccelPitch(m);
            front = m->m_frontWheel;
            VecShr(&front, 5);
            back = m->m_rearWheel;
            VecShr(&back, 5);
            hit = RaceEntryHitWalls(o, b);
            if (m->m_61 && hit) {
                func_800634BC(m, (int)gRace->m_C6C);
            }
            i = CollPosMove(m->m_frontColl, &front);
            if (i != -1) {
                if (m->m_61 && i >= 0) {
                    func_800634BC(m, (int)gRace->m_C6C);
                    VecCopyL38(&front, &m->m_frontWheel);
                    VecShr(&front, 5);
                    CollPosMove(m->m_frontColl, &front);
                } else {
                    VecCopyL38(&front, &m->m_frontWheel);
                    front.vy = m->m_frontGroundY;
                    VecShr(&front, 5);
                    if (front.vy < 0) {
                        front.vy = 0;
                    }
                    nf.vx = 0;
                    nf.vy = 0x4000000;
                    nf.vz = 0;
                }
            }
            n = &nf;
            if (m->m_528) {
                front.vy = CollFaceHeight(m->m_frontColl->m_face, &front, n);
            } else {
                CollFacePushOut(m->m_frontColl->m_face, &front, &front, n);
            }
            front.vy += Bump38At(o, m->m_frontColl, &front);
            i = CollPosMove(m->m_rearColl, &back);
            if (i != -1) {
                if (m->m_61 && i >= 0) {
                    func_800634BC(m, (int)gRace->m_C6C);
                    VecCopyL38(&front, &m->m_frontWheel);
                    VecShr(&front, 5);
                    VecCopyL38(&back, &m->m_rearWheel);
                    VecShr(&back, 5);
                    CollPosMove(m->m_frontColl, &front);
                    CollPosMove(m->m_rearColl, &back);
                } else {
                    VecCopyL38(&back, &m->m_rearWheel);
                    back.vy = m->m_rearGroundY;
                    VecShr(&back, 5);
                    if (back.vy < 0) {
                        back.vy = 0;
                    }
                    nb.vx = 0;
                    nb.vy = 0x4000000;
                    nb.vz = 0;
                }
            }
            n = &nb;
            if (m->m_528) {
                back.vy = CollFaceHeight(m->m_rearColl->m_face, &back, n);
            } else {
                CollFacePushOut(m->m_rearColl->m_face, &back, &back, n);
            }
            back.vy += Bump38At(o, m->m_rearColl, &back);
            at = m->m_pos;
            i = CollPosMove(m->m_bodyColl, &at);
            if (m->m_61 && i >= 0) {
                func_800634BC(m, (int)gRace->m_C6C);
                VecCopyL38(&front, &m->m_frontWheel);
                VecShr(&front, 5);
                VecCopyL38(&back, &m->m_rearWheel);
                VecShr(&back, 5);
                CollPosMove(m->m_frontColl, &front);
                CollPosMove(m->m_rearColl, &back);
                VecCopyL38(&at, &m->m_pos);
                CollPosMove(m->m_bodyColl, &at);
            }
            m->m_61 = 0;
            MotoGroundContacts(m, &front, &nf, &back, &nb);
            MotoSuspensionPitch(m);
            func_8002FF34(m);
            MotoPitchStep(m);
            MotoLanding(m, k7, c->m_0A);
            MotoLimitStep(m);
            MotoSurfaceGrip(m);
            MotoGearbox(m);
            MotoPoseParts(m, b, 1);
            MotoFrameEnd(m);
            o->m_race->m_1E0C &= ~1;
            {
                Race *r = o->m_race;

                if (r->m_1E08 == 3 || ((unsigned int)(r->m_1E08 - 5) < 4 && m->m_110 > 0)) {
                    if ((r->m_00 & 0x100) || (r->m_00 == 2 && b->m_lap >= 0)) {
                        if (!ReplayPathHasRoom(&gReplayPathRecorded)) {
                            ReplayPathRecord(&gReplayPathRecorded, gTimerFrameMs, m->m_pos,
                                             *(SVECTOR *)&m->m_rx);
                            o->m_race->m_1E0C |= 1;
                        } else {
                            o->m_race->m_1E0C |= 2;
                        }
                    }
                }
            }
        }
    }
    func_800642D0(BIKE38(b));
    return 1;
}

int RaceEntryHitWalls(CModuleMr3 *o, RaceEntry *b) {
    CobjetMotoHumain *m = BIKE38(b);
    Vector3 a, c, n0, n1, p0, p1;
    int r = 0;

    a = m->m_frontWheel;
    VecShr(&a, 5);
    c = m->m_rearWheel;
    VecShr(&c, 5);
    if (m->m_224 && m->m_228) {
        int again = 0;
        Vector3 *pa;

        {
            int i, j;

        top:
            pa = &a;
            VecCopyL38(&p0, pa);
            i = CollPosMove(m->m_224, &p0);
            if (i >= 0) {
                func_80096E28((u8 *)m->m_224->m_face + (i * 4 + 0x1C), &n0, 26);
            }
            VecCopyL38(&p1, &c);
            j = CollPosMove(m->m_228, &p1);
            if (j >= 0) {
                func_80096E28((u8 *)m->m_228->m_face + (j * 4 + 0x1C), &n1, 26);
            }
            if (i < 0 && j < 0) {
                goto out;
            }
            r = 1;
            if (m->m_61) {
                goto out;
            }
            {
                int v = MotoHitWall(m, i >= 0, j >= 0, n0, n1, p0, p1, 0x333);

                if (b->m_188 || !v || again) {
                    goto out;
                }
            }
            again = 1;
            VecCopyL38(pa, &m->m_frontWheel);
            VecShr(pa, 5);
            VecCopyL38(&c, &m->m_rearWheel);
            VecShr(&c, 5);
            goto top;
        }
    }
out:
    return r;
}

// rumble.h's gRumbleEnabled[0] and [1] as two words: written through the array, the
// stores' addresses are built apart and func_8005F0D4's registers change
extern "C" int gRumbleEnabled0 asm("gRumbleEnabled");
extern "C" int gRumbleEnabled1 asm("D_800D11BC");

// The pick of index i
static inline Pick38 *Pick38At(int i) {
    return *(Pick38 **)((u8 *)&D_800C6FB8 + (i << 2));
}

void func_8005F0D4(void) {
    gRumbleEnabled0 = ((Opts38 *)gGameStatePtr)->m_128;
    if (((Opts38 *)gGameStatePtr)->m_118 != -1) {
        Set38 *d = &D_800C71C4;

        *d = Pick38At(((Opts38 *)gGameStatePtr)->m_118)->m_08;
    }
    if (((Opts38 *)gGameStatePtr)->m_120 != -1) {
        Rider38 *d = &D_800C7200;

        *d = Pick38At(((Opts38 *)gGameStatePtr)->m_120)->m_44;
    }
    if (((Opts38 *)gGameStatePtr)->m_16A4) {
        gRumbleEnabled1 = ((Opts38 *)gGameStatePtr)->m_12C;
        if (((Opts38 *)gGameStatePtr)->m_11C != -1) {
            Set38 *d = &D_800C725C;

            *d = Pick38At(((Opts38 *)gGameStatePtr)->m_11C)->m_08;
        }
        if (((Opts38 *)gGameStatePtr)->m_124 != -1) {
            Rider38 *d = &D_800C7298;

            *d = Pick38At(((Opts38 *)gGameStatePtr)->m_124)->m_44;
        }
        func_800AFB98(2);
    } else {
        if (((Opts38 *)gGameStatePtr)->m_11C != -1) {
            memset(&D_800C725C, 0, sizeof(Set38));
        }
        if (((Opts38 *)gGameStatePtr)->m_124 != -1) {
            memset(&D_800C7298, 0, sizeof(Rider38));
        }
        func_800AFB98(1);
    }
}

Ctl38 *func_8005F358(Ctl38 *c) {
    func_8005F380(c);
    return c;
}

void func_8005F380(Ctl38 *c) {
    int i;

    c->m_0B = 1;
    c->m_08 = 0;
    c->m_09 = 0;
    c->m_0A = 0;
    c->m_0C = 0;
    c->m_00 = 0;
    c->m_02 = 0;
    c->m_04 = 0;
    c->m_05 = 0;
    c->m_06 = 0;
    c->m_07 = 0;
    c->m_0D = -1;
    c->m_0E = 0;
    c->m_0F = 0;
    c->m_190 = 0;
    c->m_194 = 0;
    for (i = 0; i < 32; i++) {
        c->m_10[i].m_00 = 0;
        c->m_10[i].m_04 = 0;
        c->m_10[i].m_08 = 0;
    }
    for (i = 0; i < 24; i++) {
        c->m_1AC[i].m_00 = 0;
        c->m_1AC[i].m_04 = -1;
        c->m_1AC[i].m_08 = -1;
        c->m_1AC[i].m_0C = -1;
    }
    c->m_198 = 0;
    c->m_1A4 = 0;
    func_8005F464((Ent39 *)c);
}

/* This file's .data (0x800C6AE0): the colours, the picks' tables of the old chunk_39's functions and
 * the picks by index (read through the declarations above) */
static int sColours[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
extern "C" {
void func_800608A8();
void func_8005FEB0();
void func_8005FF34();
void func_8005FB98();
void func_8005FC40();
void func_80060298();
void func_8005FFB8();
void func_80060038();
void func_8006022C();
void func_800601B0();
void func_80060340();
void func_80060134();
void func_800600B8();
void func_80060668();
void func_80060660();
void func_8005FCE8();
void func_80060410();
void func_800605A4();
void func_800604D0();
}
int D_800C6AF0[1] = {0};
int D_800C6AF4[1] = {1};
void *D_800C6AF8[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_80060298,
                        (void *)func_8005FFB8,
                        (void *)func_80060038,
                        (void *)func_8006022C,
                        (void *)func_800601B0,
                        (void *)func_80060340,
                        (void *)func_80060134,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_800601B0,
                        (void *)func_8005FFB8,
                        (void *)func_80060038,
                        (void *)func_80060134,
                        (void *)func_80060298,
                        (void *)func_80060340,
                        (void *)func_8006022C,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_80060340,
                        0,
                        (void *)func_80060410,
                        (void *)func_800605A4,
                        0,
                        0,
                        (void *)func_8005FCE8};
void *D_800C6B90[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_800601B0,
                        (void *)func_8005FFB8,
                        (void *)func_80060038,
                        (void *)func_80060134,
                        (void *)func_80060298,
                        (void *)func_80060340,
                        (void *)func_8006022C,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_80060298,
                        0,
                        0,
                        (void *)func_8006022C,
                        (void *)func_800601B0,
                        (void *)func_80060340,
                        (void *)func_80060134,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        0,
                        0,
                        (void *)func_80060410,
                        (void *)func_800605A4,
                        0,
                        (void *)func_800604D0,
                        (void *)func_8005FCE8};
void *D_800C6C28[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_80060298,
                        (void *)func_8005FFB8,
                        (void *)func_80060038,
                        (void *)func_8006022C,
                        (void *)func_800601B0,
                        (void *)func_800600B8,
                        (void *)func_80060134,
                        (void *)func_80060340,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_80060298,
                        0,
                        0,
                        (void *)func_8006022C,
                        (void *)func_800601B0,
                        (void *)func_80060340,
                        (void *)func_80060134,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        0,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_800604D0,
                        (void *)func_8005FCE8};
void *D_800C6CC0[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_80060298,
                        (void *)func_8005FFB8,
                        (void *)func_80060038,
                        (void *)func_8006022C,
                        (void *)func_800600B8,
                        (void *)func_80060340,
                        (void *)func_800601B0,
                        (void *)func_80060134,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_80060298,
                        0,
                        0,
                        (void *)func_8006022C,
                        (void *)func_800601B0,
                        0,
                        (void *)func_80060134,
                        0,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_80060340,
                        (void *)func_800600B8,
                        0,
                        (void *)func_800604D0,
                        (void *)func_80060410,
                        (void *)func_800605A4,
                        (void *)func_8005FCE8};
void *D_800C6D58[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_8006022C,
                        (void *)func_8005FFB8,
                        (void *)func_80060038,
                        (void *)func_800600B8,
                        (void *)func_800601B0,
                        (void *)func_80060340,
                        (void *)func_80060134,
                        (void *)func_80060298,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        0,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_80060298,
                        0,
                        0,
                        (void *)func_800601B0,
                        (void *)func_80060340,
                        (void *)func_80060134,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8006022C,
                        (void *)func_800600B8,
                        (void *)func_80060410,
                        (void *)func_800605A4,
                        0,
                        (void *)func_800604D0,
                        (void *)func_8005FCE8};
void *D_800C6DF0[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_80060038,
                        (void *)func_8006022C,
                        (void *)func_80060298,
                        (void *)func_8005FFB8,
                        (void *)func_800601B0,
                        (void *)func_80060340,
                        (void *)func_80060134,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_800601B0,
                        0,
                        0,
                        (void *)func_80060134,
                        (void *)func_80060298,
                        (void *)func_80060340,
                        (void *)func_8006022C,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        0,
                        0,
                        0,
                        (void *)func_800604D0,
                        (void *)func_80060410,
                        (void *)func_800605A4,
                        (void *)func_8005FCE8};
void *D_800C6E88[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_80060038,
                        (void *)func_800601B0,
                        (void *)func_80060134,
                        (void *)func_8005FFB8,
                        (void *)func_80060298,
                        (void *)func_80060340,
                        (void *)func_8006022C,
                        (void *)func_800600B8,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_80060298,
                        0,
                        0,
                        (void *)func_8006022C,
                        (void *)func_800601B0,
                        (void *)func_800600B8,
                        (void *)func_80060134,
                        (void *)func_80060340,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        0,
                        0,
                        0,
                        (void *)func_800604D0,
                        (void *)func_80060410,
                        (void *)func_800605A4,
                        (void *)func_8005FCE8};
void *D_800C6F20[38] = {(void *)D_800C6AF0,
                        (void *)func_800608A8,
                        (void *)func_8005FEB0,
                        (void *)func_8005FF34,
                        (void *)func_8005FB98,
                        (void *)func_8005FC40,
                        (void *)func_8006022C,
                        (void *)func_8005FFB8,
                        (void *)func_80060038,
                        (void *)func_80060298,
                        (void *)func_80060340,
                        (void *)func_800601B0,
                        (void *)func_800600B8,
                        (void *)func_80060134,
                        (void *)func_80060668,
                        (void *)func_80060660,
                        (void *)func_8005FCE8,
                        0,
                        0,
                        0,
                        0,
                        0,
                        0,
                        0,
                        0,
                        (void *)func_800601B0,
                        (void *)func_800600B8,
                        (void *)func_80060134,
                        (void *)func_80060340,
                        0,
                        0,
                        (void *)func_8006022C,
                        (void *)func_80060298,
                        (void *)func_80060410,
                        (void *)func_800605A4,
                        0,
                        (void *)func_800604D0,
                        (void *)func_8005FCE8};
void *D_800C6FB8_tab[8] __asm__("D_800C6FB8") = {
    (void *)D_800C6AF8, (void *)D_800C6B90, (void *)D_800C6C28, (void *)D_800C6CC0,
    (void *)D_800C6D58, (void *)D_800C6DF0, (void *)D_800C6E88, (void *)D_800C6F20};

/* Was chunk_39 (docs/matching/issue-40-langimg-chunk39.md) */

/* Entries of 0x330 bytes and their flags (docs/matching/issue-40-langimg-chunk39.md) */

extern "C" {
// A record of the ring
struct Rec39 {
    int m_00; // the key
    int m_04; // when pressed
    int m_08; // when released, -1 while held
};
// A button sequence being entered: how far, and when its last key came
struct Combo39 {
    int m_00; // keys entered so far
    int m_04; // when the last was taken, -1 when none
    int m_08; // the last key's press
    int m_0C; // and its release
};
// An entry, 0x330 bytes
struct Ent39 {
    u16 m_00; // flags
    u16 m_02; // more flags
    s8 m_04;
    s8 m_05;
    u8 m_06;
    s8 m_07;
    u8 m_08;
    u8 m_09;
    u8 m_0A;
    u8 m_0B;
    u8 m_0C;
    s8 m_0D; // the sequence finished this frame, -1 when none
    s8 m_0E;
    s8 m_0F;        // the last frame's m_0E
    Rec39 m_10[32]; // a ring
    int m_190;      // its newest
    int m_194;      // how many
    int m_198;      // a bit per sequence: its last key taken from the record before the newest
    int m_19C;
    u8 m_1A0[4];
    u16 m_1A4; // bits set this frame
    u16 m_1A6;
    u16 m_1A8;
    u16 m_1AA; // the last frame's
    Combo39 m_1AC[24];
    u8 m_32C[4];
};
// A vtable's entry as the old chunk_39 calls it, with an argument (module.h's ModuleVtEntry)
struct VtEntry39 {
    short m_delta;
    short m_index;
    void (*m_func)(void *self, int a);
};
#define VCALL39(o, i, a) VT39(o)[i].m_func((char *)(o) + VT39(o)[i].m_delta, a)
#define VT39(o) ((VtEntry39 *)(o)->m_vtable)
// A lap's counter (the module's m_43C)
struct Lap39 {
    u8 m_00[0x15C];
    int m_15C;
};
// What an entry's m_2C points at, as the old chunk_39 reads it (chunk_41's Mode41)
struct Mode39 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// The module's lists, as the old chunk_39 reads them (mr3.h leaves them untyped), and an entry's bike
// (race.h's RaceEntryX)
#define ENTS39(o) ((Ent39 *)(o)->m_2F0)
#define CHARS39(o) ((Cobjet **)(o)->m_464)
#define BIKE39(e) ((Def39 *)(e)->m_bike)
struct Vec39 {
    int x;
    int y;
    int z;
};
struct Def39 {
    u8 m_00[8];
    Vec39 m_08;
    u8 m_14[0x45];
    s8 m_59;
    u8 m_5A[0x1A];
    short m_74;
    u8 m_76[0xA6];
    Vec39 m_11C;
    u8 m_128[0x25];
    s8 m_14D;
    s8 m_14E;
    u8 m_14F[9];
    s8 m_158;
};
// A trick's name and sounds, 12 bytes
struct Trick39 {
    char *m_00;
    u16 m_04;
    short m_06;
    u8 m_08[4];
};
// The trick's text (HudListAddText)
struct Text39 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x34];
    int m_3C;
    u8 m_40[0xA];
    short m_4A;
};
struct Ctl39 {
    u8 m_00[4];
    struct Sel39 *m_04;
    u8 m_08[4];
    int m_0C;
    u8 m_10[0x26];
    u16 m_36;
};
struct Sel39 {
    u8 m_00[0x10];
    int m_10;
};
struct Hud39 {
    u8 m_00[0x100];
    Ctl39 m_100;
};
struct Lnk39 {
    u8 m_00[8];
    Hud39 *m_08;
    u8 m_0C[0x28];
    u8 m_34;
};
// A pad's buttons, now and before
struct Pad39 {
    int m_00;
    u8 m_04[4];
    u16 m_08;
    u16 m_0A;
    u16 m_0C;
    u16 m_0E;
};
// A sprite's frames
struct Prim39 {
    u8 m_00[0xC];
    u16 m_0C;
    u16 m_0E;
    u16 m_10;
    u8 m_12[2];
    u16 m_14;
    u16 m_16;
};
struct Uv39 {
    u16 m_00;
    u16 m_02;
    u16 m_04;
    u16 m_06;
    u16 m_08;
};
struct Anim39 {
    u8 m_00; // frames a row
    u8 m_01; // a frame's width
    u8 m_02; // its height
    u8 m_03; // how many prims
    s8 m_04; // the clut moves too
    u8 m_05[3];
    Prim39 **m_08;
    Uv39 *m_0C;
};
void func_80061284(RaceEntry *o);
void func_8005F464(Ent39 *e);
void func_8005F480(Ent39 *e, int bits, int st);
Rec39 *func_8005F4A4(Ent39 *e, int key);
void func_800600B8(int *st, CModuleMr3 *o, int *i);
void func_80060134(int *st, CModuleMr3 *o, int *i);
void func_800601B0(int *st, CModuleMr3 *o, int *i);
void func_8006022C(int *st, CModuleMr3 *o, int *i);
void func_8005FEB0(int *st, CModuleMr3 *o, int *i);
void func_8005FF34(int *st, CModuleMr3 *o, int *i);
void func_8005FFB8(int *st, CModuleMr3 *o, int *i);
void func_80060038(int *st, CModuleMr3 *o, int *i);
void func_8005FB98(int *st, CModuleMr3 *o, int *i);
void func_8005FC40(int *st, CModuleMr3 *o, int *i);
void func_80060298(int *st, CModuleMr3 *o, int *i);
void func_800605A4(int *st, CModuleMr3 *o, int *i);
void func_80060410(int *st, CModuleMr3 *o, int *i);
void func_800608A8(int *st, CModuleMr3 *o, int *i);
void func_8004C430(CModuleMr3 *o, int i);
void func_80060668(int *st, CModuleMr3 *o, int *i);
// The button sequences (u16 [][9], 0-terminated), declared small: one la each time
/* The table itself, the first of this file's .data (0x800C6FD8), before the functions' literals */
short D_800C6FD8[218] = {
    0x40, 0x10, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x80, 0x40, 0x20, 0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x40, 0x40, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x80, 0x10, 0x20, 0x0,  0x0,
    0x0,  0x0,  0x0,  0x0,  0x40, 0x10, 0x20, 0x40, 0x0,  0x0,  0x0,  0x0,  0x0,  0x10, 0x40, 0x10,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x80, 0x20, 0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x0,  0x20,
    0x10, 0x80, 0x10, 0x20, 0x0,  0x0,  0x0,  0x0,  0x80, 0x10, 0x20, 0x10, 0x80, 0x0,  0x0,  0x0,
    0x0,  0x20, 0x40, 0x80, 0x40, 0x20, 0x0,  0x0,  0x0,  0x0,  0x80, 0x40, 0x20, 0x40, 0x80, 0x0,
    0x0,  0x0,  0x0,  0x40, 0x80, 0x10, 0x40, 0x20, 0x10, 0x0,  0x0,  0x0,  0x80, 0x10, 0x20, 0x40,
    0x0,  0x0,  0x0,  0x0,  0x0,  0x40, 0x10, 0x40, 0x40, 0x10, 0x0,  0x0,  0x0,  0x0,  0x20, 0x40,
    0x80, 0x10, 0x0,  0x0,  0x0,  0x0,  0x0,  0x20, 0x80, 0x40, 0x10, 0x40, 0x0,  0x0,  0x0,  0x0,
    0x40, 0x10, 0x10, 0x80, 0x40, 0x20, 0x10, 0x0,  0x0,  0x10, 0x10, 0x0,  0x0,  0x0,  0x0,  0x0,
    0x0,  0x0,  0x20, 0x20, 0x80, 0x80, 0x0,  0x0,  0x0,  0x0,  0x0,  0x20, 0x40, 0x80, 0x10, 0x20,
    0x80, 0x20, 0x80, 0x0,  0x10, 0x10, 0x80, 0x40, 0x40, 0x40, 0x0,  0x0,  0x0,  0x10, 0x10, 0x40,
    0x40, 0x80, 0x80, 0x20, 0x20, 0x0,  0x20, 0x80, 0x40, 0x10, 0x80, 0x0,  0x0,  0x0,  0x0,  0x40,
    0x80, 0x10, 0x10, 0x80, 0x40, 0x0,  0x0,  0x0,  0x18, 0x0,
};
extern int D_800C6FD8_s asm("D_800C6FD8");
void func_80073E54(int a, RaceEntry *b, Track *c);
void CockpitReset(void *a, RaceEntry *b);
void RiderReset(int *p);
void func_80081F28(void *c, Vec39 *v);
void func_80060340(int *st, CModuleMr3 *o, int *i);
void func_800604D0(int *st, CModuleMr3 *o, int *i);
void func_8005FAB8(Ent39 *e, Pad39 *p);
void func_8005F514(Ent39 *e, int key, int st);
void func_8006139C(Anim39 *a, int f);
extern int D_800D5F6C;
void func_80048CFC(CModuleMr3 *o);
void func_8005F638(Ent39 *e);
void func_8005FCE8(Pad39 *p, CModuleMr3 *o, int *i);
extern int D_800D5FC8;
extern int gGameMode;
extern int D_800CB410;
void func_8005663C(CModuleMr3 *o);
void GameMenuOpenMenu(CModuleGameMenu *m, char *name, int a, int b);
void func_80040034(CModuleGameMenu *m, int a);
void func_80060650(void);
void func_80060658(void);
void func_80060660(void);
int func_8006095C(int *a, int *b);
void func_80061250(RaceEntry *o);
extern void *D_800C8A00;
extern void *gHud;
extern int D_800C7570;
extern int D_800C75D0[];
extern int D_800C75D0_s asm("D_800C75D0");
extern s8 D_800C75F4[];
extern int D_800C75F4_s asm("D_800C75F4");
extern s8 D_800C75F6;
extern s8 D_800C75F7;
extern Trick39 D_800C72C0[];
extern char D_800C7638[];
void func_80060980(RaceEntry *o, u8 *p);
void func_80022CCC(int *p, int v);
void MotoCrash(Def39 *d, void *v);
void func_800673CC(Def39 *d);
void func_80083D40(void *h, int i, int k);
void func_80083E14(void *h, int i, int a, int t, int v);
int SfxPlay(int id, int a);
Text39 *HudListAddText(void *c, int a, char *s, int d, int e, int f, int g);
int sprintf(char *d, const char *f, ...);
void RiderAnimFromInput(int *p, RaceEntry *o, u8 *a);
void RiderAnimHold(int *p, RaceEntry *o, u8 *a);
void RiderAnimRide(int *p, RaceEntry *o, u8 *a, int f);
}

void func_8005F464(Ent39 *e) {
    u16 v = e->m_1A4;

    e->m_1A4 = 0;
    e->m_1A6 = 0;
    e->m_1A8 = 0;
    e->m_19C = 0;
    e->m_1AA = v;
}

void func_8005F480(Ent39 *e, int bits, int st) {
    if (st == 0xFF) {
        e->m_1A4 |= bits;
    }
}

/* The ring's newest record with the key, going back; 0 when none. */
Rec39 *func_8005F4A4(Ent39 *e, int key) {
    int found = 0;
    int i = e->m_190;
    int n = e->m_194;
    Rec39 *r = &e->m_10[i];

    goto test;
    // A workaround (the permuter): inside a do/while (0), GCC keeps i live
    // when found, and undoes the i-- it took into the delay slot
    do {
    next:
        i--;
        n--;
        if (i < 0) {
            i = 31;
            r = &e->m_10[31];
        } else {
            r--;
        }
    test:
        if (n > 0) {
            if (r->m_00 != key) {
                goto next;
            }
            found = 1;
        }
        if (found) {
            return r;
        }
    } while (0);
    return 0;
}

/* A key pressed (0xFF) pushed on the ring unless still held; released (0), its record closed. */
void func_8005F514(Ent39 *e, int key, int st) {
    Rec39 *r = func_8005F4A4(e, key);
    int held = 0;

    if (r) {
        held = (u32)r->m_08 >> 31;
    }
    if (st == 0xFF) {
        if (!held) {
            if (++e->m_190 >= 32) {
                e->m_190 = 0;
            }
            if (++e->m_194 > 32) {
                e->m_194 = 32;
            }
            e->m_10[e->m_190].m_00 = key;
            e->m_10[e->m_190].m_04 = gTimerFrames;
            e->m_10[e->m_190].m_08 = -1;
        }
    } else if (st == 0) {
        if (held) {
            r->m_08 = gTimerFrames;
        }
    }
}

// The table through a small alias (one la, which -fmove-all-movables leaves in the loop) read
// through a local so that its address stays in $t1 across the call, as the original's; the
// previous key's offset added to it as an int. m_0D is set before best so that CSE doesn't share
// the -1; the flags shifted into a local (the permuter's) for $a3 and $t2.
/* The button sequences followed: each takes its next key from the ring when it was pressed in
 * time after the last, and is dropped when another key came in between or it waited too long. A
 * finished one, while 0x0E has just been let go, is the frame's (0x0D), and every sequence starts
 * again. */
void func_8005F638(Ent39 *e) {
    int best;
    int most;
    int i;
    int now;

    e->m_0D = -1;
    best = -1;
    most = 0;
    now = gTimerFrames;
    for (i = 23; i >= 0; i--) {
        u32 n = e->m_1AC[i].m_00;
        int key;
        u16 *tab;
        int miss;

        if (n >= 9) {
            continue;
        }
        {
            int o = n * 2 + i * 18;
            tab = (u16 *)&D_800C6FD8_s;
            key = *(u16 *)(o + (char *)tab);
        }
        miss = 1;
        if (!key) {
            if (!n) {
                continue;
            }
            if (e->m_0F && !e->m_0E && (!best || most < (int)n)) {
                best = i;
                most = n;
            }
        } else {
            Rec39 *r = func_8005F4A4(e, key);
            int ok = 0;

            if (r && (r->m_08 < 0 || r->m_08 >= now - 2)) {
                ok = 1;
            }
            if (ok) {
                int t = r->m_04;

                if (e->m_1AC[i].m_04 >= t) {
                    ok = 0;
                }
                if (t < now - 6) {
                    ok = 0;
                }
                if (e->m_1AC[i].m_08 != -1 && t < e->m_1AC[i].m_08 - 1) {
                    ok = 0;
                }
                if (!n && !e->m_0E) {
                    ok = 0;
                }
                if (ok) {
                    e->m_1AC[i].m_00 = ++n;
                    e->m_1AC[i].m_04 = now;
                    e->m_1AC[i].m_08 = r->m_04;
                    miss = 0;
                    e->m_1AC[i].m_0C = r->m_08;
                }
            }
        }
        if (miss && e->m_194 && n) {
            int m = n - 1;
            int o = m * 2 + i * 18;
            int prev = *(u16 *)(o + (int)tab);
            int k = e->m_190;
            int drop = 0;

            if (e->m_10[k].m_00 != prev) {
                drop = e->m_10[k].m_04 > e->m_1AC[i].m_08;
            }
            if (drop) {
                if (e->m_194 >= 2) {
                    int f = e->m_198;
                    int j = k - 1;
                    int s;

                    if (j < 0) {
                        j = 31;
                    }
                    s = f >> i;
                    if (e->m_10[j].m_00 == prev && !(s & 1) && e->m_10[k].m_04 >= e->m_10[j].m_04 &&
                        (e->m_10[k].m_08 == -1 || e->m_10[j].m_08 == -1 ||
                         e->m_10[k].m_08 < e->m_10[j].m_08)) {
                        drop = 0;
                        e->m_198 = f | (1 << i);
                    }
                }
                if (drop) {
                    e->m_1AC[i].m_00 = 0;
                    e->m_1AC[i].m_04 = -1;
                    e->m_198 &= ~(1 << i);
                }
            }
        }
        if (e->m_1AC[i].m_00 && e->m_1AC[i].m_04 < now - 14) {
            e->m_1AC[i].m_00 = 0;
            e->m_1AC[i].m_04 = -1;
            e->m_198 &= ~(1 << i);
        }
    }
    if (best >= 0) {
        int j;
        int k;

        e->m_0D = best;
        for (j = 0; j < 24; j++) {
            e->m_1AC[j].m_00 = 0;
            e->m_1AC[j].m_04 = now;
            e->m_1AC[j].m_08 = -1;
            e->m_1AC[j].m_0C = -1;
        }
        e->m_198 = 0;
        for (k = 0; k < 32; k++) {
            if (e->m_10[k].m_08 == -1) {
                e->m_10[k].m_08 = now;
            }
        }
    }
    e->m_0F = e->m_0E;
}

/* Unless pressed (0x0E), the held records closed now; else each changed button passed on. */
void func_8005FAB8(Ent39 *e, Pad39 *p) {
    int i;

    if (!e->m_0E) {
        int j;

        for (j = 0; j < 32; j++) {
            if (e->m_10[j].m_08 == -1) {
                e->m_10[j].m_08 = gTimerFrames;
            }
        }
    } else {
        int bit = 1;

        for (i = 0; i < 20; i++) {
            if (!(bit & 0xFF06)) {
                int a = p->m_08 & bit;

                if (a != (p->m_0E & bit)) {
                    func_8005F514(e, bit, a ? 0xFF : 0);
                }
            }
            bit <<= 1;
        }
    }
}

void func_8005FB98(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_08 = 0;
        e->m_0B = 1;
        if (v == 0xFF) {
            e->m_04 = -0x7F;
            e->m_00 |= 4;
        } else if (v == 0) {
            e->m_00 &= ~4;
            if (e->m_00 & 8) {
                e->m_04 = 0x7F;
            } else {
                e->m_04 = 0;
            }
        }
        func_8005F480(e, 0x80, v);
    }
}

void func_8005FC40(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_08 = 0;
        e->m_0B = 1;
        if (v == 0xFF) {
            e->m_04 = 0x7F;
            e->m_00 |= 8;
        } else if (v == 0) {
            e->m_00 &= ~8;
            if (e->m_00 & 4) {
                e->m_04 = -0x7F;
            } else {
                e->m_04 = 0;
            }
        }
        func_8005F480(e, 0x20, v);
    }
}

/* The frame's input: the analogue values past 85 as directions, then the pad's buttons. */
void func_8005FCE8(Pad39 *p, CModuleMr3 *o, int *i) {
    Ent39 *e;

    if (D_800D5F6C && p->m_08) {
        func_80048CFC(o);
        VCALL39(o, 24, 0);
        VCALL39(o, 23, 0);
        VCALL39(o, 22, 0);
    }
    e = &ENTS39(o)[*i];
    if (!o->m_304) {
        Pad39 t;

        func_8005F464(e);
        if (e->m_04 < -84) {
            func_8005F480(e, 0x80, 0xFF);
        } else if (e->m_04 >= 85) {
            func_8005F480(e, 0x20, 0xFF);
        }
        if (e->m_05 < -84) {
            func_8005F480(e, 0x1000, 0xFF);
        } else if (e->m_05 >= 85) {
            func_8005F480(e, 0x4000, 0xFF);
        }
        if (e->m_07 < -84) {
            func_8005F480(e, 0x10, 0xFF);
        } else if (e->m_07 >= 85) {
            func_8005F480(e, 0x40, 0xFF);
        }
        func_8005FAB8(e, (Pad39 *)&e->m_19C);
        t.m_0A = 0;
        t.m_0C = 0;
        t.m_00 = 0;
        t.m_08 = p->m_08;
        t.m_0E = p->m_0E;
        t.m_08 &= ~0x100;
        t.m_0E &= ~0x100;
        // The copy without bit 8 is never used: the pad goes on as it is
        func_8005FAB8(e, p);
        func_8005F638(e);
    }
}

void func_8005FEB0(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_07 = -0x7F;
            e->m_00 |= 0x100;
        }
        if (v == 0) {
            e->m_07 = 0;
            e->m_00 &= ~0x100;
        }
        e->m_0A = 0;
        func_8005F480(e, 0x10, v);
    }
}

void func_8005FF34(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_07 = 0x7F;
            e->m_00 |= 0x200;
        }
        if (v == 0) {
            e->m_07 = 0;
            e->m_00 &= ~0x200;
        }
        e->m_0A = 0;
        func_8005F480(e, 0x40, v);
    }
}

void func_8005FFB8(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_09 = 0;
        if (v == 0xFF) {
            e->m_00 |= 0x1;
        }
        if (v == 0) {
            e->m_00 &= ~0x1;
        }
        func_8005F480(e, 0x4000, v);
    }
}

void func_80060038(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        e->m_09 = 0;
        if (v == 0xFF) {
            e->m_00 |= 0x2;
        }
        if (v == 0) {
            e->m_00 &= ~0x2;
        }
        func_8005F480(e, 0x8000, v);
    }
}

void func_800600B8(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_00 |= 0x80;
        }
        if (v == 0) {
            e->m_00 &= ~0x80;
        }
        func_8005F480(e, 0x200, v);
    }
}

void func_80060134(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_00 |= 0x10;
        }
        if (v == 0) {
            e->m_00 &= ~0x10;
        }
        func_8005F480(e, 0x800, v);
    }
}

void func_800601B0(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        if (v == 0xFF) {
            e->m_00 |= 0x20;
        }
        if (v == 0) {
            e->m_00 &= ~0x20;
        }
        func_8005F480(e, 0x400, v);
    }
}

void func_8006022C(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int v = *st;

        func_8005F480(e, 0x2000, v);
        e->m_0C = v == 0xFE || v == 0xFF;
    }
}

void func_80060298(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int k = *i;
        int v = *st;

        func_8005F480(&ENTS39(o)[k], 0x1000, v);
        if (!o->m_304 && (u32)(o->m_race->m_1E08 - 2) < 2 && v == 0xFF) {
            func_8004C430(o, k);
        }
    }
}

void func_80060340(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int k = *i;
        Ent39 *e = &ENTS39(o)[k];
        int v = *st;

        func_8005F480(e, 0x100, v);
        e->m_0E = v != 0;
        if (v == 0xFF) {
            Race *r = o->m_race;
            RaceEntry *b = 0;

            if (k >= 0) {
                b = &r->m_entries[k];
            }
            b->m_324 = 1;
            func_80073E54(o->m_3F4, b, o->m_3EC);
        }
    }
}

void func_80060410(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        Ent39 *e = &ENTS39(o)[*i];
        int x = *st;

        e->m_08 = 1;
        e->m_0B = 0;
        e->m_02 &= ~0xC;
        e->m_04 = x * 127 / 98;
        if (x < 0) {
            e->m_00 = (e->m_00 | 4) & ~8;
        } else if (x > 0) {
            e->m_00 = (e->m_00 | 8) & ~4;
        } else {
            e->m_00 &= ~0xC;
        }
    }
}

void func_800604D0(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int x = *st;
        Ent39 *e = &ENTS39(o)[*i];
        u16 f = e->m_02 & ~3;

        e->m_02 = f;
        e->m_05 = x * 127 / 98;
        if (e->m_05 >= 64) {
            e->m_02 = f | 2;
            e->m_09 = 1;
        } else if (e->m_05 < -15) {
            e->m_02 = f | 1;
            e->m_09 = 1;
        } else if (e->m_00 & 2) {
            e->m_05 = 0x7F;
        } else if (e->m_00 & 1) {
            e->m_05 = -0x7F;
        } else {
            e->m_05 = 0;
        }
    }
}

/* A value from -98 to 98 scaled to a byte; past 21 either way, a direction's bit. */
void func_800605A4(int *st, CModuleMr3 *o, int *i) {
    if (o) {
        int x = *st;
        Ent39 *e = &ENTS39(o)[*i];
        u16 f = e->m_02 & ~0x300;

        e->m_02 = f;
        e->m_07 = x * 127 / 98;
        if (e->m_07 >= 22) {
            e->m_02 = f | 0x200;
        } else if (e->m_07 < -21) {
            e->m_02 = f | 0x100;
        } else {
            e->m_07 = 0;
        }
        e->m_0A = 1;
    }
}

void func_80060650(void) {
}

void func_80060658(void) {
}

void func_80060660(void) {
}

/* Start pressed: a choice made when a list is up; else the pause menu, by the race's kind. */
void func_80060668(int *st, CModuleMr3 *o, int *i) {
    // A workaround (the permuter): the body in a do/while (0) for the registers
    do {
        if (o && *st == 0xFF) {
            CModuleGameMenu *m = o->m_B8;
            int none = m->m_keys.m_found;

            if (none == -1) {
                Mr3Step *l;
                int k;

                if (o->m_304) {
                    m->m_150 = none;
                }
                l = o->m_498;
                k = l->m_idx;
                if ((u32)k < 7) {
                    Seq *c = l->m_seqs[k];

                    if (*CHARS39(o)) {
                        CobjetStopAnims(*CHARS39(o), -1);
                    }
                    SeqResetLinks(c, -1);
                    o->m_498->m_idx = 7;
                    func_8005663C(o);
                } else if (o->m_B8 && o->m_B8->m_170 <= 0) {
                    int f = 1;

                    if (o->m_304) {
                        if (o->m_race->m_1E08 == 4) {
                            D_800CB410 = f;
                        }
                        f = 0;
                    } else if (o->m_race->m_00 & 0xA8) {
                        GameMenuOpenMenu(o->m_B8, "PauseTwoPlayers", 3, 0);
                        func_80040034(o->m_B8, 2);
                    } else {
                        func_80040034(o->m_B8, 1);
                        if (D_800D5FC8 != none || (gGameMode != 8 && gGameMode != 4)) {
                            GameMenuOpenMenu(o->m_B8, "PauseWithRestart", 3, 0);
                        } else {
                            GameMenuOpenMenu(o->m_B8, "PauseRetire", 3, 0);
                        }
                    }
                    if (f) {
                        int j;

                        VCALL39(o, 22, 0);
                        VCALL39(o, 24, 0);
                        for (j = 0; j < 2; j++) {
                            func_8005F380((Ctl38 *)&ENTS39(o)[j]);
                        }
                    }
                }
            }
        }
    } while (0);
}

void func_800608A8(int *st, CModuleMr3 *o, int *i) {
    int buf[4];

    if (o) {
        if (i && o->m_2F0) {
            func_8005F380((Ctl38 *)&ENTS39(o)[*i]);
        }
        if (*st == 0) {
            memset(buf, 0, sizeof(buf));
            buf[0] = 0xFF;
            o->m_B8->m_170 = 0;
            func_80060668(buf, o, i);
        }
    }
}

int func_8006095C(int *a, int *b) {
    int x = *a;
    int y = *b;
    int r = -1;

    if (x >= y) {
        r = y < x;
    }
    return r;
}

// A vector copied, all three loads first
static inline void VecCopy39(Vec39 *d, Vec39 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

// The model held (0x14D) and not let go (0x14E)
static inline int Held39(Def39 *d) {
    return d->m_14D && !d->m_14E;
}

/* A bike's animation each frame: its pose, a crash's and a trick's clips, the trick's name
 * shown (never: show stays 0, but the original keeps the block), then the pose's next step.
 * The clip table, the font's name and D_800C75D0 through small aliases, one la each as the
 * original's. */
void func_80060980(RaceEntry *o, u8 *p) {
    Ent39 *e = (Ent39 *)o->m_28;
    u32 now = gTimerGameTime;
    int show;
    int none;
    int still;
    Vec39 v;
    char buf[0x80];
    Lnk39 *l = (Lnk39 *)&o->m_anim;
    AnimTrackPlayer *pl;

    AnimSetPoseListed((Anim *)l, (Pose *)(p + 0xE0), 0x18, &D_800C7570);
    o->m_3DC = 0;
    if (now - o->m_530 < 250) {
        if (o->m_534) {
            func_80022CCC(&o->m_3EC, 0x320);
        } else {
            func_80022CCC(&o->m_3EC, -0x320);
        }
    } else {
        func_80022CCC(&o->m_3EC, 0);
    }
    show = 0;
    still = BIKE39(o)->m_158;
    if (!still) {
        o->m_186++;
    }
    if (o->m_185) {
        o->m_curPose = (Pose *)(p + 0x1C);
    }
    if (o->m_187 > 0) {
        Def39 *d = BIKE39(o);

        o->m_187 = 0;
        v = d->m_11C;
        if (d->m_59) {
            MotoCrash(d, 0);
        } else {
            func_800673CC(d);
        }
        o->m_3F4 = 0;
    } else {
        none = -1;
        if ((u8)(o->m_187 + 4) < 4) {
            if (!o->m_189) {
                Def39 *d;

                VecCopy39((Vec39 *)&o->m_1E0, &BIKE39(o)->m_11C);
                if ((u8)(o->m_187 + 2) < 2) {
                    o->m_187 = 2;
                    if (still & 1) {
                        if (o->m_1E0.vy & 1) {
                            o->m_2FC = 0;
                        } else {
                            o->m_2FC = 1;
                        }
                        TrackStart(&o->m_player,
                                   (AnimTrack *)o->m_3E0[((s8 *)&D_800C75F4_s)[o->m_2FC]], now,
                                   (int)o->m_curPose);
                    } else {
                        o->m_2FC = 2;
                        TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[D_800C75F6], now,
                                   (int)o->m_curPose);
                    }
                    o->m_2F8 = 0;
                } else if (o->m_187 == -3) {
                    o->m_187 = 2;
                    o->m_2FC = 3;
                    TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[D_800C75F7], now,
                               (int)o->m_curPose);
                    o->m_2F8 = 0;
                } else if (o->m_187 == -4) {
                    o->m_187 = 2;
                    if (BIKE39(o)->m_74 <= 0) {
                        o->m_2FC = 5;
                    } else {
                        o->m_2FC = 4;
                    }
                    TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[((s8 *)&D_800C75F4_s)[o->m_2FC]],
                               now, (int)o->m_curPose);
                    o->m_2F8 = 0;
                }
                d = BIKE39(o);
                o->m_187 = 0;
                if (d->m_59) {
                    MotoCrash(d, 0);
                } else {
                    func_800673CC(d);
                }
                o->m_3F4 = 0;
                if (!o->m_player.m_on) {
                    o->m_187 = 0;
                }
            } else {
                o->m_187 = 0;
            }
        } else {
            int k = o->m_327;

            if (k != none) {
                pl = &o->m_player;
                if (!o->m_player.m_on) {
                    TrackStart(pl, (AnimTrack *)o->m_3E0[k], now, (int)o->m_curPose);
                }
                o->m_327 = none;
            } else if (e) {
                if (o->m_326) {
                    e->m_0D = k;
                } else {
                    if (e->m_0D != k) {
                        if (e->m_0D < o->m_3DE - 26) {
                            o->m_3DD = e->m_0D + 26;
                            if (!still && !o->m_3D8) {
                                if (o->m_43 != k && D_800C8A00) {
                                    func_80083D40(D_800C8A00, o->m_43, o->m_3DD - 26);
                                }
                                o->m_3D8 = gTimerGameTime;
                            }
                        }
                        e->m_0D = -1;
                    }
                    if (still) {
                        o->m_3D8 = 0;
                        o->m_3D4 = now;
                    } else if (o->m_3D8 && o->m_3D4 + 100 < now) {
                        TrackStart(&o->m_player, (AnimTrack *)o->m_3E0[o->m_3DD], now,
                                   (int)o->m_curPose);
                        o->m_326 = 1;
                        o->m_3D1 = 0;
                        ((Lap39 *)gRace->m_43C[o->m_43])->m_15C = 1;
                    }
                }
            }
        }
    }
    pl = &o->m_player;
    if (show && o->m_3DE > 26 && o->m_3DD >= 26) {
        Trick39 *t = &D_800C72C0[o->m_3DD];

        if (t->m_00) {
            int id;
            Screen *f;
            Text39 *x;

            if (o->m_3E4) {
                ((Text39 *)o->m_3E4)->m_04 = 1;
            }
            id = gRace->m_C4[0];
            f = ScreenListGet(&DisplayTableGetDisplay(&gDisplayTable, gRace->m_display)->m_screens,
                              id);
            sprintf(buf, D_800C7638, t->m_00, t->m_04);
            {
                int fx = f->m_cx;
                int fy = f->m_bottom - 10;

                x = HudListAddText(gHud, id, buf, fx, fy, -1, 0);
            }
            if (x) {
                x->m_04 = 1000;
                x->m_3C = 0x210;
                x->m_4A = 0x13;
                o->m_3E4 = x;
            }
            show = 0;
        }
    }
    if (o->m_player.m_on) {
        int done;

        TrackPlay(pl, now);
        o->m_curPose = &o->m_player.m_pose; // the pose the track plays
        AnimEasePoseListed((Anim *)l, o->m_curPose, 1, &D_800C75D0_s);
        o->m_3DC = pl->m_track->m_0C;
        done = !o->m_player.m_on;
        if (o->m_326) {
            Trick39 *t = &D_800C72C0[o->m_3DD];
            u32 start = pl->m_start;
            u32 len = pl->m_track->m_length;
            u32 el = now - start; // before the still test: the branch's delay slot

            if (!still) {
                if (el > len >> 1 && !o->m_3D1) {
                    SfxPlay(t->m_06, 0x7F);
                    o->m_3D1 = 1;
                }
                if (done) {
                    o->m_3D2 = t->m_04;
                    if (o->m_43 != -1 && D_800C8A00) {
                        func_80083E14(D_800C8A00, o->m_43, 3, 2000, o->m_3D2);
                    }
                }
            } else {
                u32 q = len >> 2;
                u32 a = start + q;
                u32 end = start + len - q;

                if (a < now && now < end) {
                    done = 1;
                    o->m_player.m_on = 0;
                    o->m_187 = -1;
                }
                if (o->m_326 == 1 && now >= end) {
                    int h = t->m_04 >> 1;

                    o->m_3D2 = h;
                    if (o->m_43 != -1 && D_800C8A00) {
                        func_80083E14(D_800C8A00, o->m_43, 4, 2000, h);
                    }
                    o->m_326++;
                }
            }
        }
        if (done) {
            o->m_3D8 = 0;
            o->m_3D4 = now;
            o->m_326 = 0;
            o->m_3D1 = 0;
        }
    } else if ((int)(o->m_flags << 26) >> 27 == 1) {
        if (o->m_3F4 || !o->m_curPose) {
            if (o->m_189) {
                o->m_curPose = (Pose *)(p + 0x1C);
            } else {
                int k = ((Mode39 *)o->m_2C)->m_3EC;

                if ((u32)(k - 5) < 2) {
                    RiderAnimFromInput(&o->m_3EC, o, p);
                } else {
                    RiderAnimRide(&o->m_3EC, o, p, k != 1);
                }
                if (!o->m_187) {
                    o->m_3DC = 0xF;
                }
            }
        }
    } else {
        Def39 *d = BIKE39(o);
        int free = !d->m_14D;

        if (free) {
            int k = ((Mode39 *)o->m_2C)->m_3EC;

            if ((u32)(k - 5) < 2) {
                RiderAnimHold(&o->m_3EC, o, p);
            } else {
                RiderAnimRide(&o->m_3EC, o, p, k == 2);
                if (!o->m_187) {
                    o->m_3DC = 0xF;
                }
            }
        } else if (Held39(d)) {
            o->m_curPose = (Pose *)(p + 0x1C);
        }
    }
    if (still) {
        o->m_186 = 0;
    }
    if (o->m_3F4) {
        AnimEasePoseListed((Anim *)l, o->m_curPose, 0x18, &D_800C7570);
    } else {
        AnimSetAnglesListed((Anim *)l, o->m_curPose, 0x18, &D_800C7570);
        o->m_3F4 = 1;
    }
}

void func_80061250(RaceEntry *o) {
    func_80061284(o);
    o->m_185 = 0;
    o->m_3E4 = 0;
    o->m_3DD = 0x1A;
}

// The channel at 0x100 of a link's object
static inline Ctl39 *Chan39Of(Lnk39 *l) {
    return &l->m_08->m_100;
}

// Both cameras placed at a model's position
static inline void Cams39(RaceEntry *o, Def39 *d) {
    Vec39 v = d->m_08;

    func_80081F28(o->m_54, &v);
    func_80081F28(o->m_C8, &v);
}

/* A bike's state reset: its sound stopped, its controls cleared, its cameras placed. */
void func_80061284(RaceEntry *o) {
    Lnk39 *l;
    Ctl39 *c;

    o->m_325 = 0;
    o->m_530 = -10000;
    o->m_534 = 0;
    if (o->m_31C) {
        CockpitReset(o->m_31C, o);
    }
    RiderReset(&o->m_3EC);
    o->m_3F4 = 0;
    o->m_187 = 0;
    o->m_188 = 0;
    o->m_189 = 0;
    o->m_18A = 0;
    l = (Lnk39 *)&o->m_anim;
    Chan39Of(l)->m_36 &= ~0x1000;
    c = Chan39Of(l);
    if (!(c->m_36 & 0x1000)) {
        c->m_0C = c->m_04 ? c->m_04->m_10 : 0;
    }
    l->m_34 = 0;
    o->m_player.m_on = 0;
    o->m_3D8 = 0;
    o->m_3D4 = 0;
    o->m_326 = 0;
    o->m_3D1 = 0;
    o->m_3D2 = 0;
    if (BIKE39(o)) {
        Cams39(o, BIKE39(o));
    }
    o->m_184 = 0;
    o->m_538 = -1;
}

// The division by hand: the original has the two scales' loads between its div and the
// mfhi, and mfhi before mflo, which a C division (one insn to GCC, its moves together)
// can't give: each step is a volatile asm (docs/matching_techniques.md, "Divides and
// multiplies by hand").
#define DIV39(a, b) __asm__ volatile("div\t$0,%0,%1" : : "r"(a), "r"(b))
#define MFLO39(x) __asm__ volatile("mflo %0" : "=r"(x))
#define MFHI39(x) __asm__ volatile("mfhi %0" : "=r"(x))

/* Frame f's texture coordinates (and clut row) set on the prims. The coordinates are read
 * first and added after: with the add in each read, the m_06 or m_08 giv is the one left
 * out of the combined pointer, and the adds go in another order. */
void func_8006139C(Anim39 *a, int f) {
    int n = a->m_03;

    if (n) {
        int clut = 0;
        int uv;
        Prim39 **p;
        Uv39 *u;

        if (a->m_04) {
            clut = ((f >> 2) << 6) | (f & 3);
        }
        {
            int q, r, w, h;

            DIV39(f, a->m_00);
            w = a->m_01;
            h = a->m_02;
            MFHI39(r);
            MFLO39(q);
            uv = (r * w) | ((q * h) << 8);
        }
        u = a->m_0C;
        p = a->m_08;
        for (; n != 0; n--) {
            Prim39 *q = *p++;
            int u0 = u->m_02;
            int u1 = u->m_04;
            int u2 = u->m_06;
            int u3 = u->m_08;
            int c = u->m_00;

            u0 += uv;
            u1 += uv;
            u2 += uv;
            u3 += uv;
            c += clut;
            q->m_0E = c;
            q->m_0C = u0;
            q->m_10 = u1;
            q->m_14 = u2;
            q->m_16 = u3;
            u++;
        }
    }
}

/* The rest of the file's data before the old chunk_40's: chunk_27's D_800C71BC, the
 * picks' second tables (chunk_38's functions read them), the tricks' table (from
 * D_800C72C0) and the tricks' names and scores (chunk_57's func_80083D40 reads them). */
void *D_800C71BC_def[2] __asm__("D_800C71BC") = {(void *)D_800C6AF0, (void *)func_800608A8};
void *D_800C71C4_def[15] __asm__("D_800C71C4") = {(void *)func_8005FEB0, (void *)func_8005FF34,
                                                  (void *)func_8005FB98, (void *)func_8005FC40,
                                                  (void *)func_80060298, (void *)func_8005FFB8,
                                                  (void *)func_80060038, (void *)func_8006022C,
                                                  (void *)func_800601B0, (void *)func_80060340,
                                                  (void *)func_80060134, (void *)func_800600B8,
                                                  (void *)func_80060668, 0,
                                                  (void *)func_8005FCE8};
void *D_800C7200_def[23] __asm__("D_800C7200") = {0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  (void *)func_8005FFB8,
                                                  (void *)func_80060038,
                                                  0,
                                                  (void *)func_800601B0,
                                                  (void *)func_80060340,
                                                  (void *)func_80060134,
                                                  (void *)func_800600B8,
                                                  (void *)func_80060668,
                                                  0,
                                                  0,
                                                  0,
                                                  (void *)func_80060410,
                                                  (void *)func_800605A4,
                                                  0,
                                                  (void *)func_800604D0,
                                                  (void *)func_8005FCE8,
                                                  (void *)D_800C6AF4,
                                                  (void *)func_800608A8};
void *D_800C725C_def[15] __asm__("D_800C725C") = {(void *)func_8005FEB0, (void *)func_8005FF34,
                                                  (void *)func_8005FB98, (void *)func_8005FC40,
                                                  (void *)func_80060298, (void *)func_8005FFB8,
                                                  (void *)func_80060038, (void *)func_8006022C,
                                                  (void *)func_800601B0, (void *)func_80060340,
                                                  (void *)func_80060134, (void *)func_800600B8,
                                                  (void *)func_80060668, 0,
                                                  (void *)func_8005FCE8};
void *D_800C7298_def[10] __asm__("D_800C7298") = {0,
                                                  0,
                                                  0,
                                                  0,
                                                  0,
                                                  (void *)func_8005FFB8,
                                                  (void *)func_80060038,
                                                  0,
                                                  (void *)func_80060650,
                                                  (void *)func_80060340};
void *D_800C72C0_def[12] __asm__("D_800C72C0") = {(void *)func_80060658,
                                                  (void *)func_800600B8,
                                                  (void *)func_80060668,
                                                  0,
                                                  0,
                                                  0,
                                                  (void *)func_80060410,
                                                  (void *)func_800605A4,
                                                  0,
                                                  (void *)func_800604D0,
                                                  (void *)func_8005FCE8,
                                                  (void *)2};
char D_800C72F0[] = "SPLIT";
char D_800C72F8[] = "SPLIT X";
char D_800C7300[] = "TAILSTAND";
char D_800C730C[] = "CUFFED";
char D_800C7314[] = "TWIST";
char D_800C731C[] = "BARNEY";
char D_800C7324[] = "AERIAL";
char D_800C732C[] = "DOUBLE CAN CAN";
char D_800C733C[] = "NAC NAC";
char D_800C7344[] = "SUPERMAN";
char D_800C7350[] = "NOTHING";
char D_800C7358[] = "WINDSURF";
char D_800C7364[] = "SARAN WRAP";
char D_800C7370[] = "CLIFFHANGER";
char D_800C737C[] = "DOUBLE CANDY BAR";
char D_800C7390[] = "FRONT FENDER GRAB";
char D_800C73A4[] = "HELL CLICKER";
char D_800C73B4[] = "LOOPING";
char D_800C73BC[] = "CORDOBES";
char D_800C73C8[] = "STAYING ALIVE";
char D_800C73D8[] = "HART ATTACK";
char D_800C73E4[] = "SUPERMAN SEAT GRAB";
struct TrickName38 {
    char *m_name;
    short m_score;
    short m_06;
    int m_08;
};
// clang-format off
TrickName38 D_800C73F8_def[24] __asm__("D_800C73F8") = {
    {D_800C72F0, 100, -1, 0x100},
    {D_800C72F8, 150, -1, 0x100},
    {D_800C7300, 100, -1, 0x100},
    {D_800C730C, 150, -1, 0x100},
    {D_800C7314, 200, -1, 0x100},
    {D_800C731C, 150, -1, 0x100},
    {D_800C7324, 100, -1, 0x100},
    {D_800C732C, 300, -1, 0x100},
    {D_800C732C, 300, -1, 0x100},
    {D_800C733C, 350, -1, 0x100},
    {D_800C733C, 350, -1, 0x100},
    {D_800C7344, 500, -1, 0x100},
    {D_800C7350, 200, -1, 0x100},
    {D_800C7358, 300, -1, 0x100},
    {D_800C7364, 200, -1, 0x100},
    {D_800C7370, 500, -1, 0x100},
    {D_800C737C, 650, -1, 0x100},
    {D_800C7390, 100, -1, 0x100},
    {D_800C73A4, 250, -1, 0x100},
    {D_800C73B4, 1600, -1, 0x100},
    {D_800C73BC, 1200, -1, 0x100},
    {D_800C73C8, 1400, -1, 0x100},
    {D_800C73D8, 1000, -1, 0x100},
    {D_800C73E4, 1200, -1, 0x100},
};
// clang-format on
int D_800C7518 = 24; // the count

/* Was chunk_40 (docs/matching/issue-41-langimg-chunk40.md) */

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecDivToV(Vector3 *d, Vector3 *s, int k) __asm__("VecDivTo");

// A frame's texture coordinates (the old chunk_39's Anim39)
struct Anim40 {
    u8 m_00[0x10];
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
    Vector3 m_548;      // its start
    struct Rot40 m_554; // its start's angles
    u8 m_55C[0xC];
};

// A shape: a position at 0x14
struct Shp40 {
    u8 m_00[0x14];
    Vector3 m_14;
};
struct Mdl40 {
    u8 m_00[0x1C];
    short m_1C; // its points' shift
};
struct Mod40 {
    u8 m_00[0x128];
    Vector3 m_128;
};
// A matrix: rotation then translation
struct Mat40 {
    short m[9];
    short pad;
    Vector3 t;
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
    Vector3 m_278;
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
// The lists to sort: their words and how many, in pairs
extern int *D_800C75D4;
extern int D_800C75D8;
extern short D_800C7644; // three tables of speeds, by kind
extern short D_800C7650;
extern short D_800C765C;
extern int D_800C766C; // the vtable
extern int D_800CB418; // the sorts done once

extern Cobjet *CobjetCtor40(Cobjet *o) asm("__6Cobjet");
extern void CobjetDtor40(Cobjet *o, int f) asm("_._6Cobjet");

extern "C" {
// What AnimSolveChains is given: the model at 8
struct Holder40 {
    u8 m_00[8];
    void *m_08;
};
extern int D_800CB420;
void AnimSolveChains(void *x, struct Holder40 *o, int f);
void qsort(void *base, int n, int size, int (*cmp)(int *, int *));
int func_8006095C(int *a, int *b);
void func_8006348C(Obj40 *o, int *a, int *b);
int func_80063A30(Obj40 *o);
int func_80062CF4(Ply40 *a, Ply40 *b, Track *t, int w);
void func_80062DB4(void);
// bike.h declares these on CobjetMotoHumain (the constructor as void): the definitions under second names
Obj40 *func_80062E40_40(Obj40 *o) __asm__("func_80062E40");
void func_80062EEC_40(Obj40 *o, int f) __asm__("func_80062EEC");
void func_80062FB4(Obj40 *o);
void func_800630D8(Obj40 *o);
void func_800631A4(Obj40 *o);
void func_80063250(Obj40 *o);
void func_80063398(Obj40 *o);
void CrashBodyStart(u8 *a, u8 *b, int c, int d, Ply40 *p, u8 *e);
void func_80061484(Anim40 *a, int f, int g);
void func_800614C0(Ply40 *p, int i);
void func_80061510(Ply40 *p, Cobjet *o);
void func_80061540(Cobjet *o, int n, int *parts);
void func_800623DC(Ply40 *p);
extern short gAcosTable[]; // angles by cosine
void func_80036850(void *a);
// VecSubTo returns its destination; func_80062440 was built against a void declaration
void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");
void MotoPutBack(Obj40 *o);
void func_800673DC(Obj40 *o);
void func_800672F0(Obj40 *o);
void func_80062440(Ply40 *p);
void func_800627B8(Ply40 *p);
void func_800627C0(Ply40 *p, int b);
int func_800627D8(Ply40 *p);
int func_800627E4(Ply40 *p);
extern int D_800C7570;
void CrashBodyStep(void *o, int a);
void CrashBodyMatrix(void *v, Shp40 *s);
void func_80062098(Bike40 *p, int dt);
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

/* Two animations' frames set. */
void func_80061484(Anim40 *a, int f, int g) {
    func_8006139C((Anim39 *)a, f);
    func_8006139C((Anim39 *)(a + 1), g);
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

    if (CobjetAllocLods(o, n)) {
        for (i = 0; i < n; i++) {
            o->m_lods[i] = parts[i];
        }
        o->m_flags &= ~0x12;
    }
}

// A vector of the model m at byte offset off
#define MVEC40(m, off) ((Vector3 *)((u8 *)(m) + (off)))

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
        IkSolveTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x580), 8);
    }
    if (f2) {
        IkSolveTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x680), 8);
    }
    if (f4) {
        IkSolveTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x200), 8);
    }
    if (f8) {
        IkSolveTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x300), 8);
    }
    if (f1) {
        IkTurnTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x580), 8);
    }
    if (f2) {
        IkTurnTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x680), 8);
    }
    if (f4) {
        IkTurnTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x200), 8);
    }
    if (f8) {
        IkTurnTwoBones((AnimChannel *)((u8 *)o->m_08 + 0x300), 8);
    }
    D_800CB420 = 2;
}

// The bike's model object as BikeDraw sees it
struct Obj40d {
    u8 m_00[0x34];
    MATRIX *m_34;
    short *m_38; // the models by detail
    u8 m_3C[0xB];
    u8 m_47;
    int m_48; // its colour
};
struct Lod40 {
    u8 m_00[0x290];
    int m_290[1][2];
    Anim40 m_298[2][2];
};
// An entry's bike as BikeDraw reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX),
// and the module's models by detail (mr3.h's CModuleMr3::m_3E4)
#define BIKE40(e) ((Obj40d *)(e)->m_bike)
#define LOD40(o) ((Lod40 *)(o)->m_3E4)
struct Spr40 {
    int m_00;
    int m_04;
    u8 m_08[0xC];
    MATRIX *m_14;
};
extern "C" {
extern Spr40 D_800CBCA0_40 asm("D_800CBCA0");
extern MATRIX *D_800CBCB4; // its matrix, stored directly
extern int gReplayPathPlayed;
extern int D_800CC2A8[]; // the clut, read as an array
int ReplayPathHasFrames(int *t);
void func_8007F000(Spr40 *s);
void BikeDraw(CModuleMr3 *p, int x, RaceEntry *b, MATRIX *eye, int noAnim, int mode, int draw);
}

static inline int Kind40(RaceEntry *b) {
    int k = b->m_bits.m_kind;

    return k;
}

static inline RaceEntry *Player40(Race *r, int i) {
    RaceEntry *e;

    if (i < 0) {
        e = 0;
    } else {
        e = &r->m_entries[i];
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

static inline int Colour40(CModuleMr3 *p, RaceEntry *b) {
    int c = 0x808080;

    if ((unsigned int)(p->m_race->m_08 - 5) < 2) {
        int k = func_80063A30((Obj40 *)b->m_bike) & 7;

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
static inline Vector3 *VecSub40(Vector3 *d, Vector3 *a, Vector3 *b) {
    long ax = a->vx;
    long ay = a->vy;
    long az = a->vz;
    long bx = b->vx;
    long by = b->vy;
    long bz = b->vz;

    ax -= bx;
    ay -= by;
    az -= bz;
    d->vx = ax;
    d->vy = ay;
    d->vz = az;
    return d;
}

static inline Anim40 *Anims40(Anim40 (*a)[2], int s) {
    return a[s];
}

/* A bike drawn: its animation through its pointer to member (twice with a
 * shadow), or its model alone. */
void BikeDraw(CModuleMr3 *p, int x, RaceEntry *b, MATRIX *eye, int noAnim, int mode, int draw) {
    int on = 1;
    Anim *a = &b->m_anim;
    int f, n, kind, lod;

    gAnimDrawByKind[1] = p->m_304 ? &Anim::DrawKind1Lit : &Anim::DrawKind1;
    f = b->m_08 & 7;
    n = b->m_0A;
    kind = Kind40(b);
    lod = 0;
    if (kind == 3) {
        Race *r;

        do {
            r = p->m_race;
        } while (0);
        on = 0;
        if (b == Player40(r, r->m_1E2B[0])) {
            if (ReplayPathHasFrames(&gReplayPathPlayed) || b->m_flagBytes[1] == kind) {
                r = p->m_race;
                if ((r->m_00 & 0x100) || (r->m_00 == 2 && Player40(r, r->m_1E24[0])->m_lap >= 0)) {
                    on = 1;
                }
            }
        }
    }
    if (on) {
        MATRIX out, r1, m6;
        Vector3 d;

        r1 = *BIKE40(b)->m_34;
        m6 = *(MATRIX *)((u8 *)eye + 0x60);
        MatMul(&m6, &r1, &out);
        {
            Vector3 *mt, *et;

            mt = (Vector3 *)r1.t;
            et = (Vector3 *)m6.t;
            VecSub40(&d, mt, et);
        }
        VecRotateGte(&d, (Vector3 *)out.t);
        VecMulFix((Vector3 *)out.t, 0x100);
        if (Kind40(b) == 1) {
            if (p->m_race->m_00 & 0xA8) {
                mode = 2;
            } else {
                mode = 3;
            }
        }
        if ((unsigned int)(mode - 2) < 2) {
            int sel = mode == 2;

            AnimSetModel(a, (AnimModel *)LOD40(p)->m_290[lod][sel]);
            func_80061484(Anims40(LOD40(p)->m_298, sel), n, f);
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

                int v;

                // A workaround: in two do { } while (0)s the clut's value weighs two loops
                // deep (local alloc's priority 2 * 4 / 6, the 0x9E's 2 / 2), so it takes $v1
                // before the 0x9E does, as the original's. Plain, the 0x9E takes $v1 and the
                // value $a0. One do is not enough, and with the load alone inside, the clut's
                // lui can't move above the colour's store.
                do {
                    do {
                        a->m_color = Colour40(p, b);
                        v = D_800CC2A8[0];
                    } while (0);
                } while (0);
                D_800CBCA0 = 0x9E;
                D_800CBCA4 = v;
                spr = (Spr40 *)&D_800CBCA0;
                if (p->m_304) {
                    D_800CBCB4 = BIKE40(b)->m_34;
                    func_8007F000(spr);
                }
                if (a->m_34) {
                    a->m_mask = 1;
                    {
                        MATRIX *po = &out;
                        (a->*a->m_draw)(po);
                    }
                    {
                        MATRIX *po = &out;

                        r1 = b->m_2A4;
                        m6 = *(MATRIX *)((u8 *)eye + 0x60);
                        MatMul(&m6, &r1, po);
                        {
                            Vector3 *mt, *et;

                            mt = (Vector3 *)r1.t;
                            et = (Vector3 *)m6.t;
                            VecSub40(&d, mt, et);
                        }
                        VecRotateGte(&d, (Vector3 *)po->t);
                        VecMulFix((Vector3 *)po->t, 0x100);
                        if (p->m_304) {
                            spr->m_14 = &r1;
                            func_8007F000(spr);
                        }
                        a->m_mask = 2;
                        (a->*a->m_draw)(po);
                    }
                } else {
                    a->m_mask = 0;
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
            BIKE40(b)->m_48 = c;
            BIKE40(b)->m_47 = f;
            o = BIKE40(b);
            D_800C88FC = o->m_47 << 24;
            func_8007C354(gModels->m_items[o->m_38[i]], o->m_34);
        }
    }
}

// A short vector widened, all three loads first
static inline void SVecToVec40(Vector3 *d, short *s) {
    int x = s[0];
    int y = s[1];
    int z = s[2];

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void SetTrans40(Mat40 *m, Vector3 *v) {
    int x = v->vx;
    int y = v->vy;
    int z = v->vz;

    m->t.vx = x;
    m->t.vy = y;
    m->t.vz = z;
}

/* A bike's crash steps. The crash state is re-read through its byte field (its sign extension),
 * the shape's position copied field by field, the translation set through an inline taking the
 * matrix (offsets from it in $s0), and the timeline's address in a local before the first call.
 * No do { } while (0) around VecAdd: its loop note made the copy's first insn a barrier, so the
 * load of w.vx couldn't take &p->m_328's addiu into its delay slot. */
void func_80062098(Bike40 *p, int dt) {
    Vector3 t, u, w, y, x;
    Vector3 *py;
    int done = 0;

    if (p->m_188) {
        p->m_189 = 1;
        func_800623DC((Ply40 *)p);
    }
    if (p->m_189) {
        CrashBodyStep(p->m_190, dt);
        CrashBodyMatrix(p->m_190, p->m_30->m_34);
        VecCopyL40(&p->m_30->m_78, &p->m_30->m_64);
        {
            Obj40 *o = p->m_30;

            Shp40 *s = o->m_34;
            int tx = s->m_14.vx;
            int ty = s->m_14.vy;
            int tz = s->m_14.vz;

            t.vx = tx;
            t.vy = ty;
            t.vz = tz;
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
                    VecShlTo(&t, &u, 12 - p->m_32C->m_1C);
                    TrackStart((AnimTrackPlayer *)g, (AnimTrack *)p->m_3E0[k], gTimerGameTime, 0);
                    TrackPlay((AnimTrackPlayer *)g, gTimerGameTime);
                    p->m_3C4 = sq;
                    SVecToVec40(&w, sq->m_10 + 8);
                    VecShlTo(&u, &w, 12 - p->m_32C->m_1C);
                    // The sum's address taken before VecNegTo: the original's slot holds its addiu.
                    py = &y;
                    VecNegTo(&x, &u);
                    VecAddTo(py, (Vector3 *)&x, (Vector3 *)&t);
                    VecRotate((MATRIX *)&p->m_2A4, &y, &w);
                    VecAdd(&w, &p->m_2A4.t);
                    VecCopyL40(&p->m_278, &w);
                    SetTrans40(&p->m_2A4, &p->m_278);
                    AnimSetAnglesListed((Anim *)p->m_328, (Pose *)p->m_3C4, 0x18, &D_800C7570);
                    VecSet40(&p->m_330->m_128, 0, 0, 0);
                } else if (k >= 0) {
                    TrackStart((AnimTrackPlayer *)p->m_360b, (AnimTrack *)p->m_3E0[k],
                               gTimerGameTime, (int)p->m_2E4->m_3C4);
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

void func_800623DC(Ply40 *p) {
    u8 *q;

    p->m_318 = 0;
    p->m_321 = p->m_320;
    p->m_320 = 0;
    p->m_323 = p->m_322;
    p->m_322 = 0;
    q = (u8 *)p->m_30;
    CrashBodyStart(p->m_190, q + 0x11C, *(int *)(q + 0x220), *(s8 *)(q + 0x158), p, p->m_304);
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
        CModuleMr3 *g = gRace;

        ok = 0;
        if (g->m_race->m_10->m_state == 5) {
            VecCopyL40(&m->m_64, &b->m_548);
            *(Rot40 *)b->m_30->m_70 = b->m_554;
            if (!b->m_540) {
                m->m_52A = 0;
            }
        } else if (g) {
            Track *c = g->m_3EC;

            if (c && TrackHasGates(c) && c->m_listCount) {
                int k = m->m_1F8;
                int sg = m->m_1F4;

                if (!k && sg == 1) {
                    k = 1;
                }
                if (k >= 0) {
                    TrackGateList *e = &c->m_lists[sg];
                    Vector3 v, d, q, t, t2, r;

                    v = e->m_gates[k].m_pos;
                    VecCopyL40(&b->m_30->m_64, &v);
                    ok = 1;
                    if (k > 0) {
                        q = e->m_gates[k - 1].m_pos;
                        VecSubToV(&t, &v, &q);
                        VecCopyL40(&d, &t);
                    } else if (!k) {
                        q = e->m_gates[1].m_pos;
                        VecSubToV(&t2, &q, &v);
                        VecCopyL40(&d, &t2);
                    }
                    VecNormalize(&d);
                    if (b->m_44) {
                        Vector3 *pt = &t;

                        q.vy = 0;
                        q.vx = d.vz;
                        q.vz = -d.vx;
                        VecMulToK(&r, b->m_44 * 3, &q);
                        VecDivToV(pt, &r, 2);
                        VecCopyL40(&q, &t);
                        VecAdd(&b->m_30->m_64, &q);
                    }
                    {
                        int a = gAcosTable[(d.vz + 0x1000) >> 1];

                        if (d.vx < 0) {
                            a = -a;
                        }
                        b->m_30->m_70[0] = 0;
                        b->m_30->m_70[1] = a;
                        b->m_30->m_70[2] = 0;
                    }
                }
            }
        }
        MotoPutBack(m);
        if (ok && gRace) {
            b->m_30->m_61 = 1;
        }
    } else {
        func_800673DC(m);
        func_800672F0(m);
    }
    func_80061284((RaceEntry *)b);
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
void VecAddToV(Vector3 *d, Vector3 *a,
               Vector3 *b) __asm__("VecAddTo"); // void, as the original was built
void VecPerpY(Vector3 *a, Vector3 *b);
void func_80067230(Obj40 *o, Vector3 *v, int f);
void MotoSetHitVelocity(Obj40 *o, Vector3 *v, int f);
void func_80062828(Bike40 *b, Vector3 *p, Vector3 *q, Obj40 *o);
}

/* Two bikes' models hitting: their speeds along the line between them traded (o, the other
 * bike's model, may be null: a wall), cut when they're fast, and each pushed. The struct copies
 * are the original's mix: VecCopyL40 where its loads go to $v0-$a3, plain assignments (block
 * moves through $t2-$t5) for the others. hit's 0 is set after the first cross product, and f's
 * address is taken into pf after the first dot product, so it's in $s1 before the call. */
void func_80062828(Bike40 *b, Vector3 *p, Vector3 *q, Obj40 *o) {
    Vector3 u;  // 0x10
    Vector3 c;  // 0x20
    Vector3 d;  // 0x30
    Vector3 a;  // 0x40
    Vector3 h;  // 0x50
    Vector3 f;  // 0x60
    Vector3 e;  // 0x70
    Vector3 g;  // 0x80
    Vector3 g2; // 0x90
    Obj40 *m;
    int hit;
    int hit2;
    int s;
    int t;
    int k;
    int dv;
    Vector3 *pf;

    m = b->m_30;
    VecCopyL40(&u, &m->m_11C);
    VecAddToV(&a, &u, q);
    hit = 0;
    VecCopyL40(&c, &a);
    VecCopyL40(&d, &a);
    VecPerpY(&a, &d);
    VecCopyL40(&d, &a);
    VecNormalize(&d);
    k = VecDotShift(&u, &d, 12);
    pf = &f;
    VecMulToK(&e, -k, &d);
    VecDivToV(pf, &e, 0x1000);
    VecCopyL40(&a, &f);
    k = VecDotShift(q, &d, 12);
    VecMulToK(&g, -k, &d);
    VecDivToV(&f, &g, 0x1000);
    VecCopyL40(&h, &f);
    f = c;
    VecNormalize(&f);
    s = VecDotShift(&u, &f, 12);
    t = VecDotShift(q, &f, 12);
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
    if (gRace->m_race->m_10->m_state == 3 || gRace->m_race->m_10->m_state == 7) {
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
        VecSubToV(&e, &m->m_64, &o->m_64);
        VecNormalize(&e);
        VecAdd(&a, &e);
        VecSub(&h, &e);
    }
    e = f;
    VecMulFix(&e, s);
    g2 = f;
    VecMulFix(&g2, t);
    VecAdd(&a, &e);
    VecAdd(&h, &g2);
    if (*(s8 *)&m->m_59 == 0) {
        func_80067230(m, &a, hit);
    } else {
        MotoSetHitVelocity(m, &a, hit);
    }
    if (o) {
        if (*(s8 *)&o->m_59 == 0) {
            func_80067230(o, &h, hit2);
        } else {
            MotoSetHitVelocity(o, &h, hit2);
        }
    }
}

/* Whether b is within w of a, on the same segment of the track. */
int func_80062CF4(Ply40 *a, Ply40 *b, Track *t, int w) {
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
    len = t->m_lists[sa].m_count;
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

/* The lists of indices (AnimSetAnglesListed's), this file's .data (0x800C751C), and the lists with
 * their lengths, sorted by qsort; D_800C75D8, each length, is a second name for D_800C75D4 + 4 */
int D_800C751C[6] = {0, 1, 21, 22, 23, 24};
int D_800C7534[15] = {3, 10, 2, 8, 9, 4, 5, 6, 7, 11, 12, 13, 14, 15, 16};
int D_800C7570_tab[24] __asm__("D_800C7570") = {0,  19, 20, 17, 18, 2, 3, 8, 9,  10, 11, 13,
                                                12, 14, 15, 16, 4,  6, 5, 7, 27, 28, 29, 30};
int D_800C75D0[1] = {1};
struct List40 {
    int *m_list;
    int m_n;
};
List40 D_800C75D4_tab[4] __asm__("D_800C75D4") = {
    {D_800C751C, 6},
    {D_800C7534, 15},
    {D_800C7570_tab, 24},
    {D_800C75D0, 1},
};
SECOND_NAME("D_800C75D8", "D_800C75D4 + 4");

/* The file's last data (0x800C75F4): the poses its tricks start (chunk_17
 * reads them too; D_800C75F6 and D_800C75F7, read with $gp, are second
 * names), chunk_18's crash shapes (6 rows of two 5-byte halves; D_800C7601,
 * the second halves, a second name), a format, the three tables of speeds,
 * then the vtables: chunk_38's bike part (its functions chunk_38's and
 * chunk_41's), chunk_41's (chunk_41's and chunk_43's) and chunk_44's HUD
 * items. Vtables end a file, and chunk_41 to chunk_44 have no other data:
 * they look like this file's too. */
s8 D_800C75F4_def[8] __asm__("D_800C75F4") = {0x00, 0x06, 0x0C, 0x11, 0x0C, 0x06, 0x00, 0x00};
__asm__(".globl D_800C75F6\n.globl D_800C75F7");
SECOND_NAME("D_800C75F6", "D_800C75F4 + 2");
SECOND_NAME("D_800C75F7", "D_800C75F4 + 3");
// clang-format off
s8 D_800C75FC_def[60] __asm__("D_800C75FC") = {
    0x01, 0x02, 0xFF, 0x00, 0x00, 0x03, 0x04, 0x05, 0xFF, 0x00,
    0x07, 0x08, 0xFF, 0x00, 0x00, 0x09, 0x0A, 0x0B, 0xFF, 0x00,
    0x0D, 0x0E, 0xFF, 0x00, 0x00, 0x0F, 0x10, 0xFF, 0x00, 0x00,
    0x12, 0x13, 0xFF, 0x00, 0x00, 0x14, 0x15, 0x16, 0xFF, 0x00,
    0x0D, 0x0E, 0xFF, 0x00, 0x00, 0x0F, 0xFF, 0x10, 0xFF, 0x00,
    0x07, 0x08, 0xFF, 0x00, 0x00, 0x09, 0x0A, 0xFF, 0x00, 0x00,
};
// clang-format on
__asm__(".globl D_800C7601");
SECOND_NAME("D_800C7601", "D_800C75FC + 5");
char D_800C7638[] = "%s: %d PTS";
short D_800C7644_def[6] __asm__("D_800C7644") = {0x07D7, 0x0999, 0x0B85, 0x0D47, 0x0F33, 0x1000};
short D_800C7650_def[6] __asm__("D_800C7650") = {0x0666, 0x0999, 0x0B85, 0x0DEB, 0x1000, 0x0000};
short D_800C765C_def[8] __asm__("D_800C765C") = {0x0666, 0x08CC, 0x0C00, 0x0EB8, 0x1000, 0, 0, 0};

extern "C" {
void func_8006347C();
void func_800643BC();
void func_8006741C();
// chunk_44's HUD items' methods (hud.h)
void HudItemReset(), HudItemUpdate(), HudItemDraw(), HudItemAdded(), HudItemRelease();
void HudItemIsUsed(), HudItemPlace(), HudSpriteReset(), HudSpriteDraw(), HudSpriteIsUsed();
void HudTextReset(), HudTextDraw(), HudTextRelease(), HudTextIsUsed(), HudTextDrawAt();
// clang-format off
VtEntry D_800C766C_def[3] __asm__("D_800C766C") = {VT_NONE, VT_FUNC(func_80062EEC), VT_FUNC(func_8006347C)};
VtEntry D_800C7684_def[3] __asm__("D_800C7684") = {VT_NONE, VT_FUNC(func_800643BC), VT_FUNC(func_8006741C)};
// clang-format on
VtEntry gHudSpriteVtable_def[8] __asm__("gHudSpriteVtable") = {
    VT_NONE,
    VT_FUNC(HudSpriteReset),
    VT_FUNC(HudItemUpdate),
    VT_FUNC(HudSpriteDraw),
    VT_FUNC(HudItemAdded),
    VT_FUNC(HudItemRelease),
    VT_FUNC(HudSpriteIsUsed),
    VT_FUNC(HudItemPlace),
};
VtEntry gHudTextVtable_def[9] __asm__("gHudTextVtable") = {
    VT_NONE,
    VT_FUNC(HudTextReset),
    VT_FUNC(HudItemUpdate),
    VT_FUNC(HudTextDraw),
    VT_FUNC(HudItemAdded),
    VT_FUNC(HudTextRelease),
    VT_FUNC(HudTextIsUsed),
    VT_FUNC(HudItemPlace),
    VT_FUNC(HudTextDrawAt),
};
VtEntry gHudItemVtable_def[8] __asm__("gHudItemVtable") = {
    VT_NONE,
    VT_FUNC(HudItemReset),
    VT_FUNC(HudItemUpdate),
    VT_FUNC(HudItemDraw),
    VT_FUNC(HudItemAdded),
    VT_FUNC(HudItemRelease),
    VT_FUNC(HudItemIsUsed),
    VT_FUNC(HudItemPlace),
};
}
