#include "common.h"
#include "langimg/font.h"
#include "langimg/vecmath.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/gamestate.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/racepanel.h"
#include "langimg/motor.h"
#include "langimg/timer.h"
#include "langimg/bike.h"
#include "langimg/rumble.h"
#include "langimg/anim.h"
#include "langimg/seq.h"
#include "match.h"
#include "langimg/cobjet.h"
#include "mulshift.h"
#include "langimg/vtable.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses: the race module's start-up,
 * chunk_37's tail and chunk_38's head (docs/source_files.md; docs/matching/issue-38-langimg-chunk37.md,
 * docs/matching/issue-39-langimg-chunk38.md). */

/* A header's colours nothing reads, the start of this file's .data (0x800C6AB8) */
static int sColours[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};

extern "C" {
struct Vec37 {
    int x;
    int y;
    int z;
};
struct Mat37 {
    short m[3][3];
    Vec37 t; // 0x14
};
// A bike's body (a Cobjet subclass)
struct Body37 {
    u8 m_00[0x34];
    Mat37 *m_34;
    u8 m_38[0x2C];
    Vec37 m_64;   // where it is
    SVECTOR m_70; // how it's turned
    Vec37 m_78;
    u8 m_84[0x19C];
    struct Hist37 *m_220;
};
// A node of a grid, 0x38 bytes
struct Node37 {
    u8 m_00[0x38];
};
// Where a body was: its node now and before, and its position
struct Hist37 {
    Node37 *m_00;
    Node37 *m_04;
    Vec37 m_08;
};
// A camera, 0x5C bytes (chunk_58's Cam58)
// An entry's bike, as chunk_37 reads it (race.h's RaceEntry::m_bike is its base, RaceEntryX)
// What HudListAddText returns
struct Spr37 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x34];
    int m_3C;
    short m_40;
    short m_42;
    int m_44;
    u8 m_48[2];
    short m_4A;
};
// An entry of the run's list at 0x1E40
struct Ent37 {
    u8 m_00[2];
    s8 m_02;
    u8 m_03[5];
    u16 m_08; // its laps
    u8 m_0A[0x46];
    Ent37 *m_50; // the next
};
struct Snd37 {
    int m_00;
};

// What func_8008280C returns: its flags, and the same as a word
struct Pic37 {
    u8 m_00[8];
    int m_08;
    u16 m_0C;
};
extern int D_800D5E70;
extern int D_800D5F10;
extern int D_800D5F6C;
extern int D_800CBD50;
void func_80048CF4(CModuleMr3 *o, void *a, void *b, int c);
Pic37 *func_8008280C(int l, int a, int b, int c);
void func_8008422C(Pic37 *p);
extern int D_800C6AB0[];                   // "n_motoX"
extern int D_800CB400;                     // a table of ints, declared small
extern int D_800CBD58[];                   // the fonts
extern int D_800CBD58_s asm("D_800CBD58"); // the same, small to cc1: one la
extern u8 *D_800CC088[];
extern int D_800D49A4;
extern int gGameMode;
extern Snd37 gReplayPathPlayed;
extern Snd37 gReplayPathRecorded;
extern int D_800C8C0C;
extern int D_800C9EFC;
extern int D_800D5F34;
extern int gGameTrack;
extern int D_800D5F70; // four ints, declared small

Spr37 *HudListAddText(void *c, int a, int b, int d, int e, int f, int g);
void func_8005108C(RaceEntry *b, int a);
void MotoReset(Body37 *s);
Ent37 *func_8007142C(TrackSections *l, int i);
int func_80071464(TrackSections *l, short *i, short *j, Vec37 *pos, int *dist, int b, int c, int d,
                  void *e);
Body37 *CobjetListFind_37(int l, const char *name, int len) asm("CobjetListFind");
int func_80050E88(int i);
void SfxLoadRace(int a, int b, int c);
void func_8005B788(CModuleMr3 *o);
int Mr3Text(CModuleMr3 *o, int i);
// this chunk's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void func_8005CD9C(CModuleMr3 *o);
// The race's settings (what Mr3SetupRace is given)
struct Cfg37 {
    u8 m_00[4];
    int m_04, m_08, m_0C;
};
// One of chunk_51's objects (0x194 bytes)
struct C37 {
    u8 m_00[0x140];
    int m_140, m_144;
    u8 m_148[8];
    int m_150;
    u8 m_154[0x40];
};
struct Pool37 {
    u8 m_00[4];
    int m_04, m_08;
};
extern Pool37 *D_800C5F28;
extern void *gSkidMarks;
extern int *D_800CB2F4, *D_800CB2F8;
extern int D_800C6518[], D_800C6534[], D_800C6550[], D_800C656C[], D_800C6588[], D_800C65A4[],
    D_800C65C0[], D_800C65DC[], D_800C65F8[], D_800C6630[], D_800C6668[], D_800C6684[],
    D_800C66A0[], D_800C66BC[];
C37 *func_80078244(C37 *o);
void func_800783A8(C37 *o, int *src, int *t1, int *t2, int i);
int SkidMarksAlloc(void *p, void *mem, u32 size);
void ReplayInputAlloc(void *c, int a, int b, int d, void *e, int f);
void func_8006CA78(int a);
int Mr3SetupRace(CModuleMr3 *o, Cfg37 *c);
}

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

extern int D_800D5F6C, gGameTrack, D_800D5F44, gGameRaceFlags, D_800D5EC4;
extern int D_800C4938, D_800CBE90, D_800CBE94;
// tables, each addressed as one la
extern int gReplayPathPlayed_38 asm("gReplayPathPlayed");
extern int gReplayPathRecorded_38 asm("gReplayPathRecorded");
extern int D_800D5E70; // a record table, addressed as one la
// The records tables (0x98 bytes a track), declared small: each addressed as one la
extern int gGameRecords, D_800D53E0;
typedef u8 Rec38s[0x98];
extern int D_800D4974; // each player's automatic setting, declared small (one la)
extern Name38 D_800C6AD4_38 asm("D_800C6AD4"); // "n_curmotoX"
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

void func_8008788C(int *a, int b);
void func_8008784C(int *a);
void MotoReset_38(CobjetMotoHumain *s) asm("MotoReset");
void func_8005108C(RaceEntry *b, int a);
void func_8005DAF4(void);
void func_8005DB30(void);
int Mr3ReplayRestore(CModuleMr3 *o, Cfg38 *c);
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
extern Pick38 *D_800C6FB8; // the picks by index (indexed by bytes)
void func_8005F0D4(void);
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

void RaceLoadSounds(void) {
    SfxLoadRace(func_80050E88(gGameTrack), D_800D5F34, gGameTrack);
}

// The laps to run times the riders (one fewer when a rider is out)
static inline void Laps37(Race *r) {
    int n = r->m_laps;

    if (r->m_00 != 2 && r->m_10->m_4E4) {
        n--;
    }
    r->m_14 *= n;
}

// The race started: the sprites' flags by mode, the laps to run, the bikes numbered
int Mr3RaceInit(CModuleMr3 *o) {
    int r0 = 0;
    int i;
    Race *run; // the run once more: the original's copy of it for the laps
    int j, k;
    Race *r;

    o->m_race->m_1E08 = 1;
    o->m_498->m_idx = 0;
    if (o->m_race->m_00 & 0xA8) {
        o->m_498->m_idx = 7;
    }
    RecordTableClear((RecordTable *)&D_800D5E70);
    func_80048CF4(o, "BonusTrack", &D_800D5F10, -1);
    if (D_800D5F6C == 2) {
        o->m_304 = 1;
    } else {
        if (gGameMode != 8 || !ChampProgressCurrent()->m_race) {
            func_800A1268((GameState *)&gGameStateSmall);
        }
        func_8005B788(o);
        r0 = 1;
    }
    o->m_race->m_10->m_574 = Mr3TrackName(o, gGameTrack);
    for (i = 1; i >= 0; i--) {
        for (j = 0; j < 9; j++) {
            Pic37 *e = func_8008280C(D_800CBD50, o->m_race->m_00, j, i);

            if (e) {
                if (D_800D49A4 == 1 && o->m_race->m_00 == 8) {
                    int f = e->m_0C;

                    f &= ~4;
                    f &= ~8;
                    f &= ~0x10;
                    f &= ~1;
                    f &= ~2;
                    e->m_0C = f;
                    e->m_08 = (short)f;
                }
                if (o->m_race->m_laps == 1 || (o->m_race->m_00 & 2)) {
                    int f = e->m_0C;

                    f &= ~0x80;
                    f &= ~0x100;
                    e->m_0C = f;
                    e->m_08 = (short)f;
                }
                if (gGameMode == 2) {
                    int f = e->m_0C;

                    f &= ~1;
                    f &= ~2;
                    e->m_0C = f;
                    e->m_08 = (short)f;
                }
                func_8008422C(e);
            }
        }
    }
    if (gGameTrack == 2 && o->m_race->m_00 == 2) {
        o->m_race->m_10->m_4E4 = 0;
    }
    o->m_race->m_14 = 0;
    r = o->m_race;
    if (r->m_sections.m_count > 0) {
        Ent37 *h = func_8007142C(&r->m_sections, r->m_sections.m_gates[0].m_sec);
        Ent37 *e = h;

        do {
            o->m_race->m_14 += e->m_08;
            e = e->m_50;
        } while (e != h);
        r = run = o->m_race;
        Laps37(r);
        r = o->m_race;
    }
    {
        RaceEntry *b;

        k = 4;
        b = &r->m_entries[4];
        for (; k >= 0; k--, b--) {
            b->m_44 = k;
        }
    }
    return r0;
}

// The race display's layout (groups D3b, D10). The two non-split arms' z and x stores (vz = 0,
// vx = innerW / 2) after their if/else, once, so the 0x54 arm keeps its m_3B0 store last and jumps
// to the shared z, and the 0x64 arm and the plain one end in the same y store, which jump2
// cross-jumps; the plain arm stores its text height before its y and pad. D_800CC088 read as a
// table's first entry: its address is computed, split into %hi and %lo, and the %hi gets a
// register of its own as in the original. The fonts through their small alias: cc1 doesn't split
// a small symbol's address, so it stays one la, which sched2 places after the m_3DC reload (split,
// the %hi and the load tied and the load went later). The first font's entry through a pointer to
// it (int *f = ...), so the table's address is the one the loops reuse. Each title id's arm makes
// its own call (cross-jumped into one jal). One counter for both loops, set to 2 for the second
// just after the m_3CC.vx call (the original's in its delay slot).
void Mr3PlacesLayout(CModuleMr3 *o) {
    int i, s;
    Screen *t =
        ScreenListGet(&DisplayTableGetDisplay(&gDisplayTable, o->m_display)->m_screens, o->m_C4[0]);
    u8 *g = D_800CC088[0];

    o->m_3B0 = 0x800000;
    if (gGameMode == 4 || gGameMode == 2 || !gGameMode) {
        o->m_3B4 = 0x30;
    } else {
        o->m_3B4 = 0x20;
    }
    for (i = 2; i >= 0; i--) {
        (&D_800CB400)[i] = (o->m_3B8[i].m_08 << 12) / -o->m_3B8[i].m_0A;
    }
    if (o->m_race->m_00 == 2) {
        o->m_3C4.pad = t->m_innerH >> 1;
        o->m_3C4.vy = t->m_innerH >> 2;
        o->m_3BC.pad = 4;
        o->m_3BC.vy = t->m_innerH >> 1;
        o->m_3C4.vx = 0;
        o->m_3BC.vz = 0;
        o->m_3BC.vx = 0;
        o->m_3C4.vz = (o->m_3C4.pad << 13) / 3 >> 12;
    } else {
        if (o->m_race->m_00 & 0xA8) {
            if (D_800D49A4 == 1) {
                if (!gGameMode) {
                    o->m_3AC = 0x64;
                } else {
                    o->m_3AC = 0x54;
                }
                o->m_3C4.pad = t->m_innerH >> 1;
                o->m_3C4.vy = t->m_innerH >> 2;
                o->m_3BC.pad = 4;
                o->m_3BC.vy = t->m_innerH >> 1;
            } else {
                o->m_3AC = 0x54;
                o->m_3C4.pad = ((t->m_innerH * 3) << 12 >> 14) - 8;
                o->m_3C4.vy = 8;
                o->m_3BC.pad = 2;
                o->m_3BC.vy = t->m_innerH >> 1;
                o->m_3B4 = 0x800000;
                o->m_3B0 = (g[4] - g[0]) >> 1;
            }
        } else {
            o->m_3AC = 0x49;
            o->m_3C4.pad = t->m_innerH >> 1;
            o->m_3C4.vy = 0;
            o->m_3BC.pad = 4;
            o->m_3BC.vy = t->m_innerH >> 1;
        }
        o->m_3BC.vz = 0;
        o->m_3BC.vx = t->m_innerW >> 1;
    }
    o->m_3DC = 2;
    o->m_3DE = 2;
    s = Mr3Text(o, 0x37);
    {
        int *f = &(&D_800CBD58_s)[o->m_3DC];

        o->m_3CC.vx = -FontTextWidth((Font *)*f, (char *)s);
    }
    i = 2;
    o->m_3CC.vy = o->m_3D4.vy = o->m_3C4.vy + o->m_3C4.pad + 2;
    o->m_3D4.pad = o->m_3C4.vy;
    o->m_3CC.pad = -(*(u8 *)(&D_800CBD58_s)[o->m_3DE] * 2);
    for (; i >= 0; i--) {
        o->m_3B8[i].m_38 = (void *)(&D_800CBD58_s)[o->m_3DC];
        o->m_3B8[i].m_3C = (void *)(&D_800CBD58_s)[o->m_3DE];
        o->m_3B8[i].m_30 = (char *)s;
        o->m_3B8[i].m_2C = 0;
        if (i >= 3) {
            o->m_3B8[i].m_34 = (char *)Mr3Text(o, 0x36);
        } else if (i >= 2) {
            o->m_3B8[i].m_34 = (char *)Mr3Text(o, 0x35);
        } else if (i > 0) {
            o->m_3B8[i].m_34 = (char *)Mr3Text(o, 0x34);
        } else {
            o->m_3B8[i].m_34 = (char *)Mr3Text(o, 0x33);
        }
    }
}

void func_8005CD9C(CModuleMr3 *o) {
}

// The first of the race's two sizes, read through an inline so that the call's stack arguments
// are loaded after it
static inline int Width37(CModuleMr3 *o) {
    return ((int *)o->m_B4)[0];
}

// The race set up. The chunk's -fmove-all-movables keeps the loop's 4 in $s7 as the original; the
// tables stored in every arm, the last too, so that cross-jumping merges the stores alone.
int Mr3SetupRace(CModuleMr3 *o, Cfg37 *c) {
    int i, f;

    o->m_race->m_00 = c->m_04;
    o->m_race->m_08 = c->m_0C;
    o->m_race->m_laps = c->m_08;
    for (i = 0; i < 2; i++) {
        o->m_43C[i] = func_80078244((C37 *)operator new(0x194));
    }
    for (i = 0; i < 3; i++) {
        o->m_444[i] = func_80078244((C37 *)operator new(0x194));
    }
    f = 0;
    if (o->m_race->m_00 & 0xA8) {
        f = !D_800D49A4;
    }
    if (o->m_race->m_10->m_state == 5) {
        if (f) {
            D_800CB2F8 = D_800C66A0;
            D_800CB2F4 = D_800C66BC;
        } else {
            D_800CB2F8 = D_800C65C0;
            D_800CB2F4 = D_800C65DC;
        }
    } else if (o->m_race->m_10->m_state == 6) {
        if (f) {
            D_800CB2F8 = D_800C6668;
            D_800CB2F4 = D_800C6684;
        } else {
            D_800CB2F8 = D_800C6588;
            D_800CB2F4 = D_800C65A4;
        }
    } else if ((u32)(o->m_race->m_08 - 5) < 2) {
        if (f) {
            D_800CB2F8 = D_800C6630;
            D_800CB2F4 = D_800C656C;
        } else {
            D_800CB2F8 = D_800C6550;
            D_800CB2F4 = D_800C656C;
        }
    } else {
        if (f) {
            D_800CB2F8 = D_800C65F8;
            D_800CB2F4 = D_800C6534;
        } else {
            D_800CB2F8 = D_800C6518;
            D_800CB2F4 = D_800C6534;
        }
    }
    for (i = 0; i < 2; i++) {
        C37 *p = (C37 *)o->m_43C[i];

        func_800783A8(p, o->m_race->m_10->m_538, D_800CB2F4, D_800CB2F8, 4);
        o->m_450 = o->m_race->m_10->m_554;
        o->m_454 = o->m_race->m_10->m_558;
        o->m_400[i] = p->m_140;
        o->m_408[i] = p->m_144;
        o->m_3F8[i] = -p->m_150;
    }
    func_8005CD9C(o);
    o->m_world->m_visA = (WorldCell **)new u8[0x12C];
    o->m_world->m_visB = (WorldCell **)new u8[0xAF0];
    o->m_world->m_visC = (WorldCell **)new u8[0x14];
    if (!(o->m_race->m_00 & 0xA8)) {
        SkidMarksAlloc(gSkidMarks, (void *)o->m_47C, D_800C5F28->m_04 << 3);
    }
    if (o->m_race->m_00 & 0x54) {
        ReplayInputAlloc(o->m_308, 0x3000, Width37(o), ((int *)o->m_B4)[1] << 1,
                         (u8 *)o->m_47C + (D_800C5F28->m_04 << 3), D_800C5F28->m_08 << 3);
    }
    func_8006CA78((o->m_race->m_00 & 0xA8) != 0);
    return 1;
}

int Mr3Setup(CModuleMr3 *o) {
    CModuleKeepCreate(o);
    D_800C8C0C = D_800C9EFC;
    return 1;
}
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
        ReplayPathAlloc(&gReplayPathPlayed_38);
        func_8006FE5C(&gReplayPathPlayed_38);
        ReplayPathAlloc(&gReplayPathRecorded_38);
        ReplayPathClear(&gReplayPathRecorded_38);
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

        name = D_800C6AD4_38;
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

/* chunk_38's name, the last of this file's .data (0x800C6AD4): its 11 bytes copied as a block */
char D_800C6AD4[11] = "n_curmotoX";

/* The file's .sbss (0x800CB3C8-0x800CB410; docs/data_map.md, ".bss"), under names of their own
 * so the order is theirs: func_8005DB30's users count, the object it constructs (0x30 bytes, on
 * 8), the two scales Mr3PlacesLayout writes (Mr3ShowPlace, the file before's, reads them), then 8
 * bytes nothing reads. */
extern "C" {
int D_800CB3C8_def asm("D_800CB3C8");
int D_800CB3D0_def[0xC] asm("D_800CB3D0");
int D_800CB400_def[2] asm("D_800CB400");
int D_800CB408_def[2] asm("D_800CB408");
}
