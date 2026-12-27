#include "common.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/sfx.h"
#include "langimg/scenesound.h"
#include "langimg/bikesound.h"
#include "mulshift.h"
#include "psyq.h"
#include "gte.h"
#include "langimg/replay.h"
#include "cdaudio.h"
#include "match.h"

/* The sound entries' classes and their manager (docs/matching/issue-47-langimg-chunk46.md) */

extern "C" {

// sfx.h's and bikesound.h's (uninitialized: this file's .sbss, in their headers' order,
// docs/data_map.md ".bss")
int gSfxRaceKind;
int gSfxTrack;
int gSndWorldUsers;
int gBikeSoundsUsers;
BikeSounds gBikeSounds[5];
int gSfxBike;
// over SBSS_MAX bytes: in .bss (0x800D11D0-0x800D2ED0)
SfxWorld gSndWorld;
}
// Two of its words, by the names chunk_45c and this file write them through
__asm__(".globl D_800D13D8");
SECOND_NAME("D_800D13D8", "gSndWorld + 0x208");
SECOND_NAME("D_800D2EC4", "gSndWorld + 0x1CF4");
extern "C" {

struct SinCos47 {
    short m_00;
    short m_02;
};
// A bike's model, as its sounds read it
struct Mdl47 {
    u8 m_00[0x59];
    s8 m_59; // the player's
    u8 m_5A[2];
    u8 m_5C; // a bump's strength; bit 7: a hard one
    u8 m_5D;
    u8 m_5E;
    u8 m_5F[5];
    Vector3 m_64;
    u8 m_70[0x14];
    Vector3 m_84;
    u8 m_90[0x54];
    int m_E4;
    u8 m_E8[0x28];
    int m_110; // the speed
    u8 m_114[8];
    Vector3 m_11C;
    int m_128;
    s8 m_12C; // the gear
    s8 m_12D; // last time's
    short m_12E;
    u8 m_130[2];
    short m_132; // the engine's speed
    u8 m_134[0x14];
    s8 m_148;
    s8 m_149;
    s8 m_14A;
    u8 m_14B[0xD];
    s8 m_158;
};
struct Mode47 {
    u8 m_00[0x3EC];
    int m_3EC; // the game mode
};
// A bike, as its sounds read it
struct Bk47 {
    u8 m_00[0x2C];
    Mode47 *m_2C;
    Mdl47 *m_30;
    u8 m_34[0x10];
    s8 m_44;
    u8 m_45[0x143];
    s8 m_188;
    s8 m_189;
    u8 m_18A[0xD2];
    int m_25C;
    u8 m_260[4];
    Vector3 m_264;
    u8 m_270[4];
    int m_274;
    Vector3 m_278;
    u8 m_284[0x7C];
    u8 m_300;
    u8 m_301;
    u8 m_302;
    u8 m_303;
    u8 m_304[0x1C];
    u32 m_320;
    s8 m_324;
};
extern SinCos47 gSinCosTable[]; // sines and cosines by angle (4.12)
extern short D_800C8330[], D_800C8340[], D_800C8350[];
int func_80063A30(Mdl47 *r);
void BikeSoundUpdate(BikeSound *s, Bk47 *b);
int func_800B6318(void); // rand
}

static inline void VecZero46(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// A voice stopped, if there is one
static inline void StopVoice46(int *v) {
    if (*v != -1) {
        func_80014B74(&gSndWorld, *v);
        *v = -1;
    }
}

#define VCALL46(p, i) ((p)->m_0C[i].m_func((char *)(p) + (p)->m_0C[i].m_delta))

BikeSound *BikeSoundInit(BikeSound *s) {
    s->m_0C = (BikeSoundVtEntry *)gBikeSoundVtable;
    BikeSoundSetup(s);
    return s;
}

void BikeSoundSetup(BikeSound *s) {
    s->m_04 = -1;
    VCALL46(s, 2);
}

void BikeSoundReset(BikeSound *s) {
    s->m_00 = 0;
    s->m_09 = 0;
    s->m_08 = 0;
    VCALL46(s, 3);
}

void BikeSoundStop(BikeSound *s) {
    if (s->m_04 != -1) {
        func_80014B74(&gSndWorld, s->m_04);
        s->m_04 = -1;
    }
}

// The voices' bank through a second name for its address (gSndWorldB: with one name CSE kept the
// first call's high half in $s1 for the later ones, which pushed the saved registers one along).
// The tables declared small through asm labels (their addresses one unsplit la each, the
// original's lui/addiu into the table's own register), the entry read once after the three arms
// (with it read in each arm, the scheduler kept that load ahead of the speed's sign, which then
// took a register the original leaves free), the speed's absolute value a variable of its own,
// and the -1 in a local kept in $s0 for the second test.
extern SfxWorld gSndWorldB asm("gSndWorld");
extern short D_800C8350s asm("D_800C8350");
extern short D_800C8340s asm("D_800C8340");
extern short D_800C8330s asm("D_800C8330");
/* The engine's sound: by the gear, its volume from the speed. */
void BikeSoundUpdate(BikeSound *s, Bk47 *b) {
    Mdl47 *r = b->m_30;
    short *t;
    int k;
    int sp;
    int vol;
    int none;
    int a;
    s8 g;

    if (r->m_158) {
        s->m_00 = gTimerNow.m_t;
    }
    s->m_09 = s->m_08;
    {
        int n = func_80063A30(r);

        s->m_08 = n;
        sp = r->m_110;
        g = n;
        if (gSfxRaceKind != 5) {
            t = &D_800C8350s;
            if (gSfxRaceKind == 1) {
                t = &D_800C8340s;
            }
        } else {
            t = &D_800C8330s;
        }
        k = t[g];
    }
    a = (sp ^ (sp >> 31)) - (sp >> 31);
    if (a > 0) {
        if (a > 0x13FFF) {
            vol = 0x7F;
        } else {
            vol = a * 127 / 0x14000;
        }
    } else {
        vol = 0;
    }
    none = -1;
    if (vol && k != none && !b->m_189) {
        if ((s8)s->m_09 != g) {
            StopVoice46(&s->m_04);
        }
        if (s->m_04 == none) {
            int n = func_80014A98(&gSndWorldB, k, 0);

            s->m_04 = n;
            func_80014B18(&gSndWorldB, n);
        }
        func_80014368(&gSndWorldB, s->m_04, vol);
    } else {
        StopVoice46(&s->m_04);
    }
}

void BikeSoundBSetup(BikeSoundB *s) {
    BikeSoundSetup(s);
    s->m_10[0] = -1;
    s->m_10[1] = -1;
    s->m_10[2] = -1;
    s->m_10[3] = -1;
    VCALL46(s, 2);
}

void BikeSoundBReset(BikeSoundB *s) {
    BikeSoundReset(s);
    s->m_20 = 1;
    s->m_24 = 0;
    s->m_28 = 0;
    s->m_2C = 0;
    VCALL46(s, 3);
}

void BikeSoundBStop(BikeSoundB *s) {
    BikeSoundStop(s);
    StopVoice46(&s->m_10[0]);
    StopVoice46(&s->m_10[1]);
    StopVoice46(&s->m_10[2]);
    StopVoice46(&s->m_10[3]);
}

extern "C" {
// The gears' sounds, declared small (a table of shorts): its address is one unsplit la, which
// can't go in a delay slot, as the original's lui/addiu after the m_189 test
extern short D_800C8368;
void BikeSoundBUpdate(BikeSoundB *s, Bk47 *b);
}

// A random number below n. The do { } while (0) keeps n's constant set before the call (in a
// saved register, as the original's): plain, local alloc's update_equiv_regs moves a constant
// set once and used once to its use, after the call.
static inline int Rand46(int n) {
    int r;

    do {
        r = func_800B6318() % n;
    } while (0);
    return r;
}

// The curves as if/else (each arm's shift straight into the variable, as the original's; as a ?:
// the shift is distributed into a temporary, then copied), the game's mode read into a local
// before the second curve, the shifted slip a variable of its own, and the gear's table indexed
// with the index first.
/* The second kind's sound: the engine's (from the base's), its pitch and volume from the
 * engine's speed against the gear's, a rumble toggled at random, and the skid's by the
 * wheel's slip. */
void BikeSoundBUpdate(BikeSoundB *s, Bk47 *b) {
    Mdl47 *r;
    int rpm;
    int sp;
    s8 c149, c148, c14A;
    int e4;
    Vector3 p, q;
    int gear;
    int slip, mode, t0, base, vol, lo, hi, pitch, k;
    int lin;
    int sk;
    int kind;
    int e; // the curved engine speed again, for the comparisons (the original's copy in $a2)

    BikeSoundUpdate(s, b);
    r = b->m_30;
    rpm = r->m_132;
    sp = r->m_110;
    c149 = r->m_149;
    c148 = r->m_148;
    c14A = r->m_14A;
    e4 = r->m_E4;
    p = r->m_64;
    q = r->m_11C;
    gear = (s8)s->m_08;
    if (sp < 0) {
        sp = 0;
    }
    slip = e4 - sp;
    mode = 0;
    if (slip < 0) {
        slip = 0;
    }
    lin = 0xB33;
    if (rpm < lin) {
        rpm = rpm * lin >> 12;
    } else {
        rpm = rpm * rpm >> 12;
    }
    t0 = 0;
    if (sp < 0x28 && c14A) {
        t0 = c148 != 0;
    }
    if (rpm < 0) {
        rpm = 0;
    }
    if (b->m_189) {
        rpm = 0;
        slip = 0;
    }
    kind = gSfxRaceKind;
    base = r->m_12E + 0x98;
    if (base < lin) {
        base = base * lin >> 12;
    } else {
        base = base * base >> 12;
    }
    e = rpm;
    if (base < e) {
        if (e < base + 0x51) {
            vol = ((e - base) << 6) / 81 + 0x3F;
        } else {
            vol = 0x7F;
        }
    } else {
        vol = 0x3F;
    }
    lo = 0x666;
    if (kind == 6) {
        hi = 0x2999;
    } else {
        lo = 0x599;
        if (!gSfxBike) {
            lo = 0x666;
            hi = 0x1E66;
        } else {
            hi = 0x2000;
        }
    }
    if (e > 0) {
        if (rpm < 0x1000) {
            pitch = lo + (hi - lo) * e / 4096;
        } else {
            pitch = hi;
        }
    } else {
        pitch = lo;
    }
    if (!vol) {
        StopVoice46(&s->m_10[1]);
        StopVoice46(&s->m_10[2]);
    } else {
        int now;

        if ((c149 && !c14A) || t0) {
            mode = 2;
        } else {
            mode = 3;
        }
        k = func_80014C24(&gSndWorld, 0x4A);
        if (s->m_10[1] == -1) {
            int f = (r->m_59 != 0) << 8;
            int h = func_80014A98(&gSndWorld, 0x4A, f);

            s->m_10[1] = h;
            func_8001444C(&gSndWorld, h, k);
            func_80014B18(&gSndWorld, s->m_10[1]);
            if (f) {
                h = func_8001467C(&gSndWorld, 0x68, 0x200, s->m_10[1]);
                s->m_10[2] = h;
                func_80014B18(&gSndWorld, h);
            }
        }
        now = gTimerNow.m_t;
        if ((u32)s->m_28 < (u32)now) {
            int d;

            if (s->m_2C ^= 1) {
                d = Rand46(500);
                mode = 2;
                d += 500;
            } else {
                d = Rand46(6000);
                mode = 2;
                d += 4000;
            }
            s->m_28 = now + d;
        }
        func_800143E0(&gSndWorld, s->m_10[2], s->m_2C << 12);
        func_800142E0(&gSndWorld, s->m_10[1], vol, pitch + s->m_24);
    }
    sk = slip >> 4;
    s->m_20 = mode;
    if (sk > 0) {
        if (sk < 0xCCC) {
            vol = sk * 127 / 0xCCC;
        } else {
            vol = 0x7F;
        }
    } else {
        vol = 0;
    }
    if (sk > 0) {
        if (sk < 0x800) {
            pitch = (0x1333 - 0x1599) * sk / 0x800 + 0x1599;
        } else {
            pitch = 0x1333;
        }
    } else {
        pitch = 0x1599;
    }
    if (vol && !b->m_189) {
        int id = *(short *)((gear << 1) + (int)&D_800C8368);

        if ((s8)s->m_09 != gear) {
            StopVoice46(&s->m_10[3]);
            if (id == 0x55) {
                int h = func_80014A98(&gSndWorld, 0x63, 0);

                func_80014368(&gSndWorld, h, 0x7F);
                func_80014B18(&gSndWorld, h);
            }
        }
        if (s->m_10[3] == -1) {
            int h = func_80014A98(&gSndWorld, id, 0);

            s->m_10[3] = h;
            func_80014B18(&gSndWorld, h);
        }
        func_800142E0(&gSndWorld, s->m_10[3], vol, pitch);
    } else {
        StopVoice46(&s->m_10[3]);
    }
}

void BikeSoundASetup(BikeSoundA *s) {
    BikeSoundSetup(s);
    s->m_10[0] = -1;
    s->m_10[1] = -1;
    s->m_10[2] = -1;
    s->m_10[3] = -1;
    s->m_10[4] = -1;
    s->m_28 = 0;
    s->m_29 = 3;
    s->m_2C = 0;
    s->m_2A = 0;
    s->m_30 = 0;
    s->m_38[0] = 0;
    s->m_38[1] = 0;
    s->m_38[2] = 0;
    s->m_38[3] = 0;
    s->m_38[4] = 0;
    s->m_38[5] = 0;
}

void BikeSoundAReset(BikeSound *s) {
    BikeSoundReset(s);
    VCALL46(s, 3);
}

void BikeSoundAStop(BikeSoundA *s) {
    BikeSoundStop(s);
    StopVoice46(&s->m_10[0]);
    StopVoice46(&s->m_10[1]);
    StopVoice46(&s->m_10[2]);
    StopVoice46(&s->m_10[3]);
    StopVoice46(&s->m_10[4]);
}

// A list of samples
struct Smp46 {
    int *m_00;
    int m_04; // how many
};
// The first kind's samples by mode and bike: idle, low, shift, high, air, then two more
struct Set46 {
    Smp46 m_00; // below 0x4CC
    Smp46 m_08; // above
    Smp46 m_10; // on a shift
    Smp46 m_18; // landing
    Smp46 m_20; // the idle sound's
    Smp46 m_28; // the skid's
};
extern "C" {
extern int D_800D5F34;
// The sets by mode and bike (Set46 [4][2]), declared 8 bytes long: GCC takes it for -G8 small
// data and so loads its address after the bike's index, as the original does
extern u8 D_800C81B0[8];
void BikeSoundAUpdate(BikeSoundA *s, Bk47 *b);
}

// A list's next sample (-1 when empty), the index stepped round
static inline int Next46(Smp46 *l, s8 *ix) {
    int r = -1;

    if (l->m_04) {
        int i = *ix;

        r = l->m_00[i];
        i++;
        if (l->m_04 == i) {
            i = 0;
        }
        *ix = i;
    }
    return r;
}

/* The first kind's sound: the engine's (from the base's), a landing's, the engine's samples by
 * gear and speed, the skid's and the idle's. */
void BikeSoundAUpdate(BikeSoundA *s, Bk47 *b) {
    Mdl47 *r;
    int air, c149, rpm, sp, shift, bk, eng;
    int idle, run, skid;
    Vector3 p, q;
    Set46 *set;
    int k;

    BikeSoundUpdate(s, b);
    r = b->m_30;
    {
        s8 g1 = r->m_12D;
        s8 g0 = r->m_12C;

        air = r->m_158;

        c149 = r->m_149;
        rpm = r->m_132;
        sp = r->m_110;
        p = r->m_64;
        q = r->m_11C;
        if (sp < 0) {
            sp = 0;
        }
        shift = 0;
        if (g1 != g0) {
            shift = g0 != 0;
        }
    }
    if (!s->m_29 && air) {
        int y = q.vy >> 8;
        int vol;
        int h;

        y = (y ^ (y >> 31)) - (y >> 31);
        if (y > 0) {
            if (y < 0x80) {
                vol = y * 127 / 128;
            } else {
                vol = 0x7F;
            }
        } else {
            vol = 0;
        }
        h = func_80014A98(&gSndWorld, 0x60, 0);
        func_80014368(&gSndWorld, h, vol);
        func_80014B18(&gSndWorld, h);
    }
    if (gSfxRaceKind != 1) {
        if (gSfxRaceKind != 2) {
            k = 3;
            if (gSfxRaceKind == 4) {
                k = 2;
            }
        } else {
            k = 1;
        }
    } else {
        k = 0;
    }
    eng = 0;
    bk = D_800D5F34;
    idle = 0;
    run = 0;
    skid = 0;
    set = &((Set46(*)[2])D_800C81B0)[k][bk];
    if ((rpm < r->m_12E + 0x98 && !c149) || b->m_189) {
        idle = 1;
    } else if ((u32)(gTimerNow.m_t - s->m_34) >= 0x33 && !air) {
        skid = 1;
    } else if (c149) {
        eng = 1;
    } else {
        run = 1;
    }
    if (!eng) {
        StopVoice46(&s->m_10[1]);
    } else {
        int pt;

        if (shift || !s->m_29) {
            StopVoice46(&s->m_10[1]);
        }
        if (s->m_10[1] == -1) {
            int smp;
            int h;
            Smp46 *l;
            s8 *ix;

            // in a do { } while (0): smp then outranks the sound table's address for $s1
            do {
                smp = -1;
            } while (0);
            if (!s->m_29) {
                l = &set->m_18;
                ix = &s->m_38[3];
            } else if (shift) {
                l = &set->m_10;
                ix = &s->m_38[1];
            } else if (rpm < 0x4CC) {
                l = &set->m_00;
                ix = &s->m_38[0];
            } else {
                l = &set->m_08;
                ix = &s->m_38[2];
            }
            if (l->m_04) {
                int i = *ix;

                smp = l->m_00[i];
                i++;
                if (i == l->m_04) {
                    i = 0;
                }
                *ix = i;
            }
            h = func_80014A98(&gSndWorld, 0x4A, 0);
            s->m_10[1] = h;
            if (smp != -1) {
                func_8001444C(&gSndWorld, h, smp);
            }
            func_80014B18(&gSndWorld, s->m_10[1]);
        }
        pt = 0x1000;
        if (gSfxRaceKind != 3) {
            if (rpm > 0) {
                if (rpm >= 0x1000) {
                    if (!bk) {
                        pt = 0x1333;
                    }
                } else if (!bk) {
                    pt = rpm * 0x733 / 4096 + 0xC00;
                } else {
                    pt = rpm / 4 + 0xC00;
                }
            } else {
                pt = 0xC00;
            }
        }
        func_800143E0(&gSndWorld, s->m_10[1], pt);
    }
    if (!skid) {
        StopVoice46(&s->m_10[3]);
    } else if (s->m_10[3] == -1) {
        int smp = Next46(&set->m_28, &s->m_38[5]);
        int h = func_80014A98(&gSndWorld, 0x53, 0);

        s->m_10[3] = h;
        if (smp != -1) {
            func_8001444C(&gSndWorld, h, smp);
        }
        func_80014B18(&gSndWorld, s->m_10[3]);
    }
    if (!run) {
        StopVoice46(&s->m_10[2]);
    } else {
        if (s->m_10[2] == -1) {
            int smp = Next46(&set->m_20, &s->m_38[4]);
            int h;

            s->m_30 = func_80014C70(&gSndWorld, 0x4E) - 1000;
            h = func_80014A98(&gSndWorld, 0x4E, 0);
            s->m_10[2] = h;
            if (smp != -1) {
                func_8001444C(&gSndWorld, h, smp);
            }
            func_80014B18(&gSndWorld, s->m_10[2]);
            s->m_24 = gTimerNow.m_t;
        }
        if (s->m_10[2] != -1 && (u32)s->m_30 < (u32)(gTimerNow.m_t - s->m_24)) {
            idle = 1;
        }
    }
    if (!idle) {
        StopVoice46(&s->m_10[0]);
    } else if (s->m_10[0] == -1) {
        int h = func_80014A98(&gSndWorld, 0x48, 0);

        s->m_10[0] = h;
        func_80014B18(&gSndWorld, h);
    }
    s->m_29 = air;
    s->m_2C = q.vy;
}

void BikeSoundsSetup(BikeSounds *e) {
    BikeSoundASetup(&e->m_00);
    BikeSoundBSetup(&e->m_40);
    e->m_70 = 1;
    e->m_78 = -1;
}

void BikeSoundsStop(BikeSounds *e) {
    BikeSoundAStop(&e->m_00);
    BikeSoundBStop(&e->m_40);
    if (e->m_78 != -1) {
        func_80014B74(&gSndWorld, e->m_78);
        e->m_78 = -1;
    }
}

void BikeSoundsReset(BikeSounds *e) {
    BikeSoundAReset(&e->m_00);
    BikeSoundBReset(&e->m_40);
}

/* The bikes' samples, this file's .data (0x800C7F94, after the header's colours): the sets
 * (D_800C81B0, by mode and bike) and the gears' sounds under second names, as the functions read
 * them through the small declarations above. D_800C7F94 isn't read. */
int D_800C7F94[18] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0, 0x599, 0x14CC, 0x400, 0x1333, 0x79,
                      0x800,    0x0,      0x333,    0x2666,   0x333, 0x1CCC, 0x79,  0x800,  0x0};
int D_800C7FDC[1] = {0};
int D_800C7FE0[2] = {365, 750};
int D_800C7FE8[2] = {748, 1528};
int D_800C7FF0[2] = {365, 750};
int D_800C7FF8[5] = {0, 192, 328, 972, 1649};
int D_800C800C[4] = {0, 139, 241, 483};
int D_800C801C[1] = {0};
int D_800C8020[1] = {0};
int D_800C8024[2] = {315, 1009};
int D_800C802C[2] = {315, 1009};
int D_800C8034[3] = {0, 157, 386};
int D_800C8040[3] = {0, 88, 194};
int D_800C804C[1] = {0};
int D_800C8050[4] = {1861, 2293, 2772, 3420};
int D_800C8060[5] = {477, 780, 1289, 4569, 5331};
int D_800C8074[3] = {3643, 6084, 4078};
int D_800C8080[5] = {0, 192, 328, 972, 1649};
int D_800C8094[5] = {0, 139, 241, 483, 757};
int D_800C80A8[2] = {0, 3516};
int D_800C80B0[6] = {3516, 6017, 6829, 6829, 7528, 9011};
int D_800C80C8[5] = {310, 1066, 1603, 2483, 4455};
int D_800C80DC[4] = {8410, 10068, 6863, 6017};
int D_800C80EC[3] = {0, 157, 386};
int D_800C80F8[3] = {0, 88, 194};
int D_800C8104[1] = {0};
int D_800C8108[2] = {760, 1228};
int D_800C8110[2] = {760, 1228};
int D_800C8118[2] = {760, 1228};
int D_800C8120[3] = {0, 201, 323};
int D_800C812C[2] = {0, 83};
int D_800C8134[6] = {0, 101, 145, 250, 282, 388};
int D_800C814C[6] = {0, 101, 145, 250, 282, 388};
int D_800C8164[6] = {0, 101, 145, 250, 282, 388};
int D_800C817C[6] = {0, 101, 145, 250, 282, 388};
int D_800C8194[1] = {0};
int D_800C8198[6] = {0, 101, 145, 250, 282, 388};
Set46 D_800C81B0_tab[8] __asm__("D_800C81B0") = {
    {{D_800C7FDC, 1},
     {D_800C7FE0, 2},
     {D_800C7FE8, 2},
     {D_800C7FF0, 2},
     {D_800C7FF8, 5},
     {D_800C800C, 4}},
    {{D_800C801C, 1},
     {D_800C8020, 1},
     {D_800C8024, 2},
     {D_800C802C, 2},
     {D_800C8034, 3},
     {D_800C8040, 3}},
    {{D_800C804C, 1},
     {D_800C8050, 4},
     {D_800C8060, 5},
     {D_800C8074, 3},
     {D_800C8080, 5},
     {D_800C8094, 5}},
    {{D_800C80A8, 2},
     {D_800C80B0, 6},
     {D_800C80C8, 5},
     {D_800C80DC, 4},
     {D_800C80EC, 3},
     {D_800C80F8, 3}},
    {{D_800C8104, 1},
     {D_800C8108, 2},
     {D_800C8110, 2},
     {D_800C8118, 2},
     {D_800C8120, 3},
     {D_800C812C, 2}},
    {{D_800C8104, 1},
     {D_800C8108, 2},
     {D_800C8110, 2},
     {D_800C8118, 2},
     {D_800C8120, 3},
     {D_800C812C, 2}},
    {{D_800C8134, 6},
     {D_800C814C, 6},
     {D_800C8164, 6},
     {D_800C817C, 6},
     {D_800C8194, 1},
     {D_800C8198, 6}},
    {{D_800C8134, 6},
     {D_800C814C, 6},
     {D_800C8164, 6},
     {D_800C817C, 6},
     {D_800C8194, 1},
     {D_800C8198, 6}},
};
short D_800C8330[8] = {-1, 101, 101, 101, 100, -1, -1, -1};
short D_800C8340[8] = {-1, -1, -1, 102, -1, -1, -1, -1};
short D_800C8350[12] = {-1, -1, -1, -1, -1, -1, -1, -1, 74, 0, 78, 0};
short D_800C8368_tab[16] __asm__("D_800C8368") = {85, 86, 86, 86, 85, 85, 85, 85,
                                                  0,  0,  0,  0,  0,  0,  0,  0};

/* Was chunk_47 (docs/matching/issue-48-langimg-chunk47.md) */

void VecSubToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecSubTo");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)
void VecAddToV(Vector3 *d, Vector3 *a, Vector3 *b) __asm__("VecAddTo");

/* Lists, a table of entries, and their counts (docs/matching/issue-48-langimg-chunk47.md) */

extern "C" {
// A 20-byte element of a list's array
struct Elem47 {
    u8 m_00[0x14];
};
struct List47 {
    int m_00;
    int m_04;
    int m_08; // the count
    Elem47 *m_0C;
};
// A singly linked node and its key
// What func_80070E20 searches: a list's head at 0x60
struct Owner47 {
    u8 m_00[0x60];
    struct Node47 *m_60;
    int m_64;
};
struct Node47 {
    Node47 *m_00;
    int m_04;
};
// A position, an angle (12 bits) and a length
struct Ang47 {
    int m_00;
    int m_04;
    u16 m_08;
    short m_0A;
};
struct Pos47 {
    int m_00;
    int m_04;
    int m_08;
};
extern int D_800C838C;
extern short D_800D2EC4[];
extern s8 D_800C7F2D;
extern s8 D_800C8388;
#define ENTS47 ((BikeSounds *)&gBikeSoundsSmall)
void SfxStopRace(void);
void SceneSoundSetupAll(void);
void SceneSoundStopAll(void);
void __builtin_delete(void *p);

void SfxStopRace(void);
int func_80070CCC(Ang47 *a, Pos47 *p);
void func_80070D54(Ang47 *a, int *out);
void func_80070C10(Ang47 *a, Pos47 *f, Pos47 *b);
void SfxBikeUpdate(int i, u8 *x, int d);
// The bit stream at an object's 0x08: a bit written or read, then a value
// in one of the widths listed (the list ends 0x20, -1)
void BikeSoundsUpdate(BikeSounds *e, Bk47 *b);
extern s8 D_800C7F2C;
extern s8 D_800C7F2E;

void SfxRestartRace(void);
void SfxBikeSetup(int i);
void SfxBikeReset(int i, void *x);
void func_8006FE5C(int *p);
Elem47 *func_80070D98(List47 *l, int i);
Elem47 *func_80070DB0(List47 *l);
Elem47 *func_80070DD0(List47 *l);
int func_80070DF4(Owner47 *o, int key, Node47 *n);
int func_80070E20(Owner47 *o, int key);
int func_80070E40(List47 *l, int pt, Pos47 *p, int *dist, int step, int f, Elem47 *end, int hi,
                  int lo);
int func_80071BCC(Pos47 p, Elem47 *a, Elem47 *b);
}

// The sine and cosine tables' lookups (a 12-bit angle)
/* The file's data, after the old chunk_46's: chunk_47's variables, then the bike sounds'
   vtables, last, as GCC writes a file's vtables at its end; their functions are chunk_46's
   above, which is how the two chunks show as one file (docs/data_map.md). */
s8 D_800C8388 = 0;
// Declared an int (indexed from its address)
int D_800C838C_def[2] asm("D_800C838C") = {14, 114};
// The volume groups' names (SfxSetVolume), declared an int
char *gSfxVolumeGroups_def[6] asm("gSfxVolumeGroups") = {
    "MOTO", "AMBIANCE", "EFFECT", "VOICE", "SPECIAL", 0,
};

// clang-format off
#define VT47(fn) {0, 0, (void (*)(void *))fn}
BikeSoundVtEntry gBikeSoundAVtable[5] = {
    {0, 0, 0},
    VT47(BikeSoundASetup),
    VT47(BikeSoundAReset),
    VT47(BikeSoundAStop),
    VT47(BikeSoundAUpdate),
};
BikeSoundVtEntry gBikeSoundBVtable[5] = {
    {0, 0, 0},
    VT47(BikeSoundBSetup),
    VT47(BikeSoundBReset),
    VT47(BikeSoundBStop),
    VT47(BikeSoundBUpdate),
};
BikeSoundVtEntry gBikeSoundVtable[5] = {
    {0, 0, 0},
    VT47(BikeSoundSetup),
    VT47(BikeSoundReset),
    VT47(BikeSoundStop),
    VT47(BikeSoundUpdate),
};
#undef VT47
// clang-format on

static inline short Sin47(int a) {
    return gSinCosTable[a & 0xFFF].m_02;
}

static inline short Cos47(int a) {
    return gSinCosTable[a & 0xFFF].m_00;
}

static inline void VecZero(Vector3 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

static inline void SVecZero(SVECTOR *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// A vector's words as a short vector, all read before the stores
static inline void SVecFromL47(SVECTOR *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopyL(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

static inline void VecCopy(Vector3 *d, Vector3 *s) {
    d->vx = s->vx;
    d->vy = s->vy;
    d->vz = s->vz;
}

// A bump's strength (0x80: a hard one) as a volume
static inline int Bump47(u8 h) {
    int v = h << 1;

    if (v >= 0) {
        if (v < 0x100) {
            return v;
        }
        return 0xFF;
    }
    return 0;
}

// A one-shot sound started at full volume
static inline void Play47(SfxWorld *w, int id) {
    int n = func_80014A98(w, id, 0);

    func_80014368(w, n, 0x7F);
    func_80014B18(w, n);
}

/* A bike's sounds each frame: the listener, the engine, the bumps, the
 * skids and the wind. */
void BikeSoundsUpdate(BikeSounds *e, Bk47 *b) {
    SfxWorld *w = &gSndWorld;
    Mdl47 *m;
    int k;

    w->m_1CF8 = 0x24E6;
    if (b->m_320 & 0xFF00FF) {
        SfxListener *cam = w->m_1CD0;

        w->m_1CF6 = 0x1000;
        w->m_1CD4 = &cam->m_08;
        w->m_1CD8 = &cam->m_14;
    } else {
        Mdl47 *p = b->m_30;

        w->m_1CF6 = 0xCCC;
        w->m_1CD4 = &p->m_64;
        w->m_1CD8 = &p->m_84;
    }
    k = b->m_44;
    gSndWorld.m_1CFC = k;
    func_8001483C(&gSndWorld, k, 0x20);
    if ((u32)(b->m_2C->m_3EC - 5) < 2) {
        int hard = (func_80063A30(b->m_30) & 7) >= 6;

        if (hard) {
            gSndWorld.m_03 = 1;
        }
        BikeSoundBUpdate(&e->m_40, b);
    } else {
        if (D_800C7F2E) {
            gSndWorld.m_03 = 1;
        }
        BikeSoundAUpdate(&e->m_00, b);
    }
    m = b->m_30;
    if (m->m_59) {
        s8 f = m->m_158;

        if (!(e->m_70 & 1) && (f & 1)) {
            int sp = -m->m_128;
            int v;

            if (sp > 0x1000) {
                if (sp < 0x2000) {
                    v = (sp - 0x1000) * 255 / 4096;
                } else {
                    v = 255;
                }
            } else {
                v = 0;
            }
            if (v) {
                SfxPlayRandom(v, 0x58, 0x59, 0x5A, -1, -1);
            }
        }
        e->m_70 = f;
    }
    if (b->m_324) {
        if (D_800C7F2C) {
            Play47(&gSndWorld, 0x67);
        }
        b->m_324 = 0;
    }
    if (b->m_188) {
        Play47(&gSndWorld, 0x57);
    }
    if (m->m_5C) {
        int h = m->m_5C;
        int g = Bump47(h);

        if ((s8)m->m_5C < 0) {
            SfxPlayRandom(g, 0x5E, -1, -1, -1, -1);
        }
        SfxPlayRandom(g, 0x5C, 0x5D, -1, -1, -1);
        m->m_5C = 0;
    }
    if (m->m_5D) {
        SfxPlayRandom(m->m_5D, 0x5C, 0x5D, -1, -1, -1);
        m->m_5D = 0;
    }
    if (m->m_5E) {
        m->m_5E = 0;
    }
    gSndWorld.m_1CF8 = 0x48E;
    func_80014530(&gSndWorld, &b->m_278, &b->m_264);
    if (b->m_189) {
        if (b->m_301) {
            int d = b->m_25C >> 6;
            int v;

            d = (d ^ (b->m_25C >> 31)) - (b->m_25C >> 31);
            if (d > 0x60) {
                if (d < 0x380) {
                    v = (d - 0x60) * 255 / 800;
                } else {
                    v = 255;
                }
            } else {
                v = 0;
            }
            if (b->m_300 < 4) {
                SfxPlayRandom(v, 0x6D, -1, -1, -1, -1);
            }
        }
        if (b->m_303 >= 3) {
            int cur = e->m_78;
            int s, vol;

            if (cur == -1) {
                int n = func_80014A98(&gSndWorld, 0x6E, 0);

                func_80014368(&gSndWorld, n, 0x7F);
                func_80014B18(&gSndWorld, n);
                e->m_78 = n;
                if (n == cur) {
                    goto done;
                }
            }
            s = b->m_274;
            if (s > 0x666) {
                if (s < 0x1999) {
                    vol = (s - 0x666) * 127 / 0x1333;
                } else {
                    vol = 0x7F;
                }
            } else {
                vol = 0;
            }
            func_80014368(&gSndWorld, e->m_78, vol);
        } else if (e->m_78 != -1) {
            func_80014B74(&gSndWorld, e->m_78);
            e->m_78 = -1;
        }
    } else if (e->m_78 != -1) {
        func_80014B74(&gSndWorld, e->m_78);
        e->m_78 = -1;
    }
done:
    gSndWorld.m_1CF8 = 0;
    gSndWorld.m_1CF6 = 0x1000;
    gSndWorld.m_03 = 0;
}

void SfxRestartRace(void) {
    SfxStopRace();
    func_800145A8(&gSndWorld);
    SceneSoundSetupAll();
}

void SfxStopRace(void) {
    u32 i;

    for (i = 0; i < 5; i++) {
        BikeSoundsReset(ENTS47 + i);
    }
    SceneSoundStopAll();
}

void SfxBikeSetup(int i) {
    BikeSoundsSetup(&ENTS47[i]);
}

void SfxBikeReset(int i, void *x) {
    // x goes on in $a1 untouched
    ((void (*)(BikeSounds *, void *))BikeSoundsReset)(&ENTS47[i], x);
}

void SfxBikeUpdate(int i, u8 *x, int d) {
    int v = 0x40;

    if (D_800C7F2D) {
        v = *(int *)((i << 2) + (u8 *)&D_800C838C);
    }
    D_800D2EC4[0] = v;
    if (((s8 *)x)[0x185]) {
        SfxBikeReset(i, x);
    }
    if (d <= 0x95FFF && !D_800C8388) {
        BikeSoundsUpdate(&ENTS47[i], (Bk47 *)x);
    } else {
        BikeSoundsStop(&ENTS47[i]);
    }
}

void SfxSetListener(int i, int a, int b, int d, int e) {
    SfxWorld *w = &gSndWorld;
    SfxListener *c = &w->m_1C0C[i];

    func_80013450(c, a, b, d, e);
    w->m_1CD0 = c;
}

void SfxSetOutput(int mode) {
    switch (mode) {
    case 0:
        func_80015730();
        func_800121C0(0);
        break;
    case 1:
        func_80015764();
        func_800121C0(1);
        break;
    case 2:
        func_80015764();
        func_800121C0(1);
        break;
    }
}

/* Sets one of the volumes (0 to 63): 5 the master, 6 the CD's, the others
 * a channel's. */
void SfxSetVolume(int ch, int vol) {
    int v;

    if (vol >= 0) {
        if (vol < 0x40) {
            v = vol;
        } else {
            v = 0x3F;
        }
    } else {
        v = 0;
    }
    if (ch == 5) {
        SpuSetCommonMasterVolume((short)(v << 6), (short)(v << 6));
    } else if (ch == 6) {
        func_800153FC(v * 2);
    } else {
        func_80012120(*(void **)((ch << 2) + (u8 *)&gSfxVolumeGroups), v * 2);
    }
    *(short *)((ch << 1) + (u8 *)&gSfxVolumes) = v;
}

short SfxGetVolume(int i) {
    i <<= 1;
    return *(short *)((u8 *)&gSfxVolumes + i);
}

short SfxAddVolume(int a, int b) {
    SfxSetVolume(a, SfxGetVolume(a) + b);
    return SfxGetVolume(a);
}

void SfxStaticFini(void) {
    if (--gSndWorldUsers == 0) {
        func_8001480C(&gSndWorld);
    }
}

/* The static objects' construction, by their first users: gSndWorld (its
 * arrays' elements have empty constructors), then the five entries. */
/* The static objects' construction, by their first users: gSndWorld (its
 * arrays' elements have empty constructors), then the five entries. */
void SfxStaticInit(void) {
    int i;
    BikeSounds *e;

    if (++gSndWorldUsers == 1) {
        SfxWorld *w = &gSndWorld;
        int j;
        int k;

        u8 *q = (u8 *)w;

        j = 63;
        do {
            q += 4;
        } while (--j != -1);
        k = 1;
        do {
            q += 4;
        } while (--k != -1);
        func_80013CFC(w);
    }
    if (++gBikeSoundsUsers == 1) {
        e = ENTS47;
        i = 4;
        do {
            BikeSoundInit(&e->m_00);
            e->m_00.m_0C = (BikeSoundVtEntry *)&gBikeSoundAVtableSmall;
            BikeSoundInit(&e->m_40);
            e->m_40.m_0C = (BikeSoundVtEntry *)&gBikeSoundBVtableSmall;
            BikeSoundsSetup(e);
            e++;
        } while (--i != -1);
    }
}
