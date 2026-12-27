#include "common.h"
#include "langimg/display.h"
#include "langimg/motor.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/gamestate.h"
#include "langimg/mr3.h"
#include "langimg/bike.h"
#include "langimg/rumble.h"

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
void func_800614C0(CModuleMr3 *o, int i);
void func_80061510(CModuleMr3 *o, CobjetMotoHumain *g);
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
extern int D_800CB410;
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
void func_8005F464(Ctl38 *c);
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
                func_800614C0(o, i);
            }
        }
    }
    if (o->m_race->m_1F58) {
        func_80061510(o, (CobjetMotoHumain *)o->m_race->m_1F58);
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
                if (!D_800CB410 && ReplayInputPlay(o->m_308, (Ctl38 *)b->m_28, &v)) {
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
    func_8005F464(c);
}

/* This file's .data (0x800C6AE0): the colours, the picks' tables of chunk_39's functions and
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
