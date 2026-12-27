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

void SceneSoundsFree(SceneSounds *m, Cobjet *a) {
    u32 i;

    for (i = 0; i < 2; i++) {
        SceneSoundsFreeIn(m->m_sets, a, i);
    }
}

void SceneSoundsUpdate(SceneSounds *m, int i, int b) {
    gSceneSoundPlayer = i;
    SceneSoundSetUpdate(&m->m_sets[i], b);
    gSceneSoundPlayer = -1;
}

void SceneSoundsTrigger(SceneSounds *m, int k) {
    SceneSoundSet *c;
    u32 i;

    if (m->m_byId[k] != -1) {
        for (i = 0, c = m->m_sets; i < 2; i++, c++) {
            SceneSoundListTrigger(&c->m_lists[m->m_byId[k]]);
        }
    }
}

/* A voice set up from its bank's next definition, its values spread at
 * random. */
void SceneSoundVoiceSetup(SceneSoundVoice *v) {
    SceneSoundVoiceDef *d = v->m_def;
    int t;

    v->m_handle = -1;
    v->m_2A = 1;
    t = gTimerNow.m_t;
    v->m_state = 0;
    v->m_20 = 0x1000;
    v->m_start = t;
    if (d) {
        u16 *p;

        d = v->m_bank->m_defs[v->m_nextDef++];
        if (v->m_nextDef == v->m_bank->m_count) {
            v->m_nextDef = 0;
        }
        if (d->m_flags & 0x2000) {
            v->m_state = 2;
        }
        if (d->m_flags & 0x4000) {
            v->m_state = 1;
        }
        p = d->m_samples;
        if (d->m_sampleCount) {
            p += func_800B6318() % d->m_sampleCount;
        }
        v->m_sample = *p;
        {
            int x = d->m_30;

            if (d->m_32) {
                x += func_800B6318() % d->m_32;
            }
            v->m_20 = x;
        }
        {
            int x = d->m_10;

            if (d->m_14) {
                x += func_800B6318() % d->m_14;
            }
            v->m_18 = x;
        }
        {
            int x = d->m_18;

            if (d->m_1C) {
                x += func_800B6318() % d->m_1C;
            }
            v->m_1C = x;
        }
        {
            int x = d->m_pan;

            if (d->m_panSpread) {
                x += func_800B6318() % d->m_panSpread;
            }
            v->m_29 = x;
        }
    }
    v->m_24 = d->m_volume;
    v->m_22 = v->m_20;
    v->m_26 = 0x40;
    v->m_def = d;
    v->m_2C = 0;
    v->m_30 = 0;
    VecZero46(&v->m_34);
}

/* The voice's volume, pitch and envelope set from its definition. */
void SceneSoundVoiceApply(SceneSoundVoice *v) {
    SfxParams a;

    if (v->m_handle != -1) {
        SceneSoundVoiceDef *b = v->m_def;
        // The original stores the mask three times as it builds it (1, 9, 0x89): through a
        // volatile pointer, or GCC keeps the last store only. With the definition read where it's
        // used, its load came after the mask's
        volatile u16 *mask = &a.m_mask;

        *mask = 1;
        *mask = 1 | 8;
        *mask = 1 | 8 | 0x80;
        a.m_02 = v->m_24;
        a.m_0C = v->m_20;
        a.m_14 = b->m_3C << 12;
        a.m_18 = b->m_3E << 12;
        func_800144B8(&gSndWorld, v->m_handle, &a);
    }
}

// Whether x is 0, as a value: written in place, GCC branched to pick the mode's two constants
// where the original computes it with sltiu
static inline int Not46(int x) {
    return x == 0;
}

/* The voice started. */
void SceneSoundVoiceStart(SceneSoundVoice *v) {
    u16 f;

    v->m_handle = -1;
    v->m_2A = 1;
    f = v->m_def->m_flags;
    if (f & 6) {
        v->m_handle = func_80014A98(&gSndWorld, v->m_sample, (Not46(f & 4) << 11) | 0x56);
    } else {
        v->m_handle = func_80014A98(&gSndWorld, v->m_sample, 0);
    }
    SceneSoundVoiceApply(v);
    func_80014B18(&gSndWorld, v->m_handle);
    v->m_2A = 0;
}

void SceneSoundVoiceStop(SceneSoundVoice *v) {
    if (!v->m_2A) {
        if (v->m_handle != -1) {
            func_80014B74(&gSndWorld, v->m_handle);
            v->m_handle = -1;
        }
        v->m_2A = 1;
    }
}

extern "C" {
struct Racer46 {
    u8 m_00[0x318];
    u8 *m_318; // its model (its position at 0x64)
    u8 m_31C[0x24C];
};
struct Game46 {
    u8 m_00[0x378];
    Racer46 *m_378;
};
extern Game46 *gRace;
int func_800A6FA0(int a, int b, int c);
}

// Sounds heard from p, facing nowhere
static inline void Listen46(SfxWorld *w, Vector3 *p) {
    w->m_1CD4 = p;
    w->m_1CD8 = 0;
}

static inline void VecCopyL46(Vector3 *d, Vector3 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A voice's update: stopped when too far, its tremolo and envelope stepped by its state. */
void SceneSoundVoiceUpdate(SceneSoundVoice *v, int on, Vector3 *pos, u8 *who) {
    SceneSoundVoiceDef *d = v->m_def;

    if (d) {
        int dist = 0;
        int near = 0;
        int now;
        u32 el;
        int vol;
        Vector3 u;
        int start;

        v->m_26 = d->m_38;
        start = v->m_start;
        Listen46(&gSndWorld, pos);
        now = gTimerNow.m_t;
        el = now - start;
        if (d->m_flags & 6) {
            Vector3 t;

            VecSubTo(&t, pos, (Vector3 *)(who + 0xF8));
            VecCopyL46(&u, &t);
            dist = VecLength(&u);
            if ((d->m_3E << 12) < dist) {
                on = 0;
            }
        }
        if (on && !v->m_wasOn) {
            SceneSoundVoiceSetup(v);
        }
        if (d->m_flags & 0x800) {
            VecSubTo(&u, (Vector3 *)(gRace->m_378[gSceneSoundPlayer].m_318 + 0x64), pos);
            near = VecLength(&u);
        }
        if (!on) {
            SceneSoundVoiceStop(v);
        } else {
            if ((d->m_flags & 1) && v->m_state == 5 && v->m_2A) {
                SceneSoundVoiceStart(v);
            }
            vol = d->m_volume;
            if (d->m_flags & 0x100) {
                int per = d->m_tremPeriod;
                int ph = 0;

                if (per) {
                    if (per < 0) {
                        per = -per;
                        ph = 0x800;
                    }
                    vol += (d->m_tremDepth *
                            gSinCosTable[(ph + func_800A6FA0(el, 0x1000, per)) & 0xFFF].m_00) >>
                           12;
                }
            }
            // The empty case far out (dropped, its code the default's) keeps GCC from a jump
            // table: the original tests the states with a tree
            switch (v->m_state) {
            case 0xFF:
                break;
            case 0:
                if (v->m_18 < el) {
                    v->m_state = 2;
                }
                break;
            case 2:
                if (d->m_flags & 0x800) {
                    int lim = d->m_3A << 12;

                    if (lim < v->m_30 && lim >= near) {
                        v->m_state = 3;
                    }
                } else {
                    v->m_state = 3;
                }
                break;
            case 3:
                v->m_start = now;
                if (d->m_flags & 0x10) {
                    vol = 0;
                    v->m_state = 4;
                } else {
                    v->m_state = 5;
                }
                if (d->m_flags & 8) {
                    v->m_26 = func_800B6318() % 128 - 0x40;
                }
                if (on) {
                    SceneSoundVoiceStart(v);
                }
                break;
            case 4: {
                int t = el * vol / d->m_attack;

                if (vol < t) {
                    t = vol;
                }
                vol = t;
                if (d->m_flags & 0x40) {
                    v->m_22 = v->m_20 + el * d->m_32 / d->m_attack;
                }
                if ((u32)d->m_attack < el) {
                    v->m_start = now;
                    v->m_state = 5;
                }
                break;
            }
            case 5:
                if (!(d->m_flags & 0x80)) {
                    if (d->m_flags & 0x400) {
                        if (!func_8001456C(&gSndWorld, v->m_handle)) {
                            v->m_state = 7;
                            v->m_start = now;
                        }
                    } else if (v->m_1C < el) {
                        v->m_state = (d->m_flags & 0x20) ? 6 : 7;
                        v->m_start = now;
                    }
                }
                if (d->m_flags & 0x1000) {
                    int dd, pm, vv;

                    VecSubTo(&u, &v->m_34, pos);
                    dd = VecLength(&u);
                    if (dd > 0) {
                        if (dd < 0x2800) {
                            pm = dd * 0xE66 / 0x2800 + 0x666;
                        } else {
                            pm = 0x14CC;
                        }
                    } else {
                        pm = 0x666;
                    }
                    vv = 0;
                    if (dd >= 0x19A) {
                        if (dd < 0x999) {
                            vv = (dd - 0x199) * 127 / 2048;
                        } else {
                            vv = 0x7F;
                        }
                    }
                    vol = vv;
                    v->m_22 = (v->m_20 * pm) >> 12;
                }
                if (d->m_flags & 0x200) {
                    v->m_22 = v->m_20 + d->m_32 * gSinCosTable[((el << 12) / d->m_18) & 0xFFF].m_00;
                }
                break;
            case 6: {
                int a = 0;

                if ((u32)d->m_release < el) {
                    v->m_start = now;
                    v->m_state = 7;
                } else {
                    if (d->m_flags & 0x40) {
                        v->m_22 = v->m_20 + (d->m_release - el) * d->m_32 / d->m_release;
                    }
                    a = (d->m_release - (int)el) * vol / d->m_release;
                }
                vol = a;
                break;
            }
            case 7:
                v->m_start = now;
                v->m_state = (d->m_flags & 0x2000) ? 8 : 9;
                SceneSoundVoiceStop(v);
                break;
            case 8:
                if (el < v->m_18) {
                    v->m_state = 9;
                }
                break;
            case 9:
                if (--v->m_29 > 0) {
                    v->m_state = 3;
                } else {
                    SceneSoundVoiceSetup(v);
                }
                break;
            }
            v->m_24 = vol;
            SceneSoundVoiceApply(v);
        }
        v->m_2C = dist;
        v->m_30 = near;
        v->m_wasOn = on;
        if (pos) {
            VecCopyL46(&v->m_34, pos);
        }
    }
}

void SceneSoundResolve(void) {
    SceneSoundsResolve(gSceneSounds, &gSndWorld);
}

void SceneSoundSetupAll(void) {
    SceneSoundsSetup(gSceneSounds->m_sets);
}

void SceneSoundStopAll(void) {
    SceneSoundsStop(gSceneSounds->m_sets);
}

void SceneSoundUpdate(int a, int b) {
    SceneSoundsUpdate(gSceneSounds, a, b);
}

void SceneSoundStart(Cobjet *a) {
    SceneSoundsStart(gSceneSounds, a);
}

void SceneSoundStop(Cobjet *a) {
    SceneSoundsFree(gSceneSounds, a);
}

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

/* The scene's sounds' player and the bikes' samples, this file's .data (0x800C7F90): the
 * sets (D_800C81B0, by mode and bike) and the gears' sounds under second names, as the
 * functions read them through the small declarations above. D_800C7F94 isn't read. */
int gSceneSoundPlayer = -1;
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
int D_800C8450 = 0;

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

ReplayPath *ReplayPathInit(ReplayPath *o) {
    BitStreamClear(&o->m_stream);
    ReplayPathReset(o, 1);
    o->m_written = 0;
    return o;
}

void ReplayPathDelete(ReplayPath *o, int flags) {
    ReplayPathFree(o);
    BitStreamFree(&o->m_stream);
    if (flags & 1) {
        __builtin_delete(o);
    }
}

void ReplayPathAlloc(ReplayPath *o) {
    BitStream *c = &o->m_stream;

    if (!BitStreamHasBuffer(c)) {
        BitStreamAlloc(c, 0x2800, 0, 0, 0, 0);
    }
}

void ReplayPathFree(ReplayPath *o) {
    BitStream *c = &o->m_stream;

    if (BitStreamHasBuffer(c)) {
        BitStreamFree(c);
    }
}

int ReplayPathHasRoom(ReplayPath *o) {
    return BitStreamLeft(&o->m_stream) < 0x1C;
}

int ReplayPathHasFrames(int *q) {
    return q[1] < q[0] - 1;
}

ReplayPath *ReplayPathCopy(ReplayPath *o, ReplayPath *src) {
    int i;

    if (BitStreamHasBuffer(&o->m_stream) && BitStreamHasBuffer(&src->m_stream)) {
        BitStreamCopy(&o->m_stream, &src->m_stream);
        o->m_written = src->m_written;
        o->m_F0 = src->m_F0;
        for (i = 0; i < 8; i++) {
            o->m_F4[i] = src->m_F4[i];
        }
        ReplayPathRewind(o);
    }
    return o;
}

void func_8006FE5C(int *p) {
    *p = 0;
}

void ReplayPathReset(ReplayPath *o, int a) {
    Vector3 z;
    int i;

    o->m_ticks = 0;
    o->m_read = 0;
    o->m_E4 = 0;
    o->m_E8 = 0;
    o->m_E0 = 0;
    o->m_EC = 0;
    VecZero(&z);
    VecCopy(&o->m_posHist.m_30, &z);
    VecCopyL(&o->m_posHist.m_18, &o->m_posHist.m_30);
    VecZero(&z);
    VecCopy(&o->m_angHist.m_30, &z);
    VecCopyL(&o->m_angHist.m_18, &o->m_angHist.m_30);
    if (a) {
        o->m_F0 = -1;
        for (i = 0; i < 8; i++) {
            o->m_114 = -1;
        }
    }
}

void ReplayPathClear(ReplayPath *o) {
    ReplayPathReset(o, 1);
    o->m_written = 0;
    BitStreamOpen(&o->m_stream, 2);
}

void ReplayPathRewind(ReplayPath *o) {
    ReplayPathReset(o, 0);
    BitStreamOpen(&o->m_stream, 1);
}

/* A frame written: each part a bit (present or not), then its values. */
void ReplayPathWriteFrame(ReplayPath *o, ReplayPathFrame *f) {
    BitStream *s = &o->m_stream;
    int has;

    has = f->m_00 != 0;
    BitStreamWrite(s, 1, has);
    if (has) {
        BitStreamWriteVar(s, f->m_00, 4, 7, 0x20, -1);
    }
    has = (f->m_04.vx | f->m_04.vy | f->m_04.vz | f->m_10.vx | f->m_10.vy | f->m_10.vz) != 0;
    BitStreamWrite(s, 1, has);
    if (has) {
        BitStreamWriteVar(s, f->m_04.vx, 4, 7, 10, 0x20, -1);
        BitStreamWriteVar(s, f->m_04.vy, 4, 7, 10, 0x20, -1);
        BitStreamWriteVar(s, f->m_04.vz, 4, 7, 10, 0x20, -1);
        BitStreamWriteVar(s, f->m_10.vx, 3, 5, 7, 9, 0x20, -1);
        BitStreamWriteVar(s, f->m_10.vy, 3, 5, 7, 9, 0x20, -1);
        BitStreamWriteVar(s, f->m_10.vz, 3, 5, 7, 9, 0x20, -1);
    }
    o->m_written++;
}

/* A frame read back, its absent parts zero. */
void ReplayPathReadFrame(ReplayPath *o, ReplayPathFrame *f) {
    if (BitStreamRead(&o->m_stream, 1)) {
        f->m_00 = BitStreamReadVar(&o->m_stream, 4, 7, 0x20, -1);
    } else {
        f->m_00 = 0;
    }
    if (BitStreamRead(&o->m_stream, 1)) {
        f->m_04.vx = BitStreamReadVar(&o->m_stream, 4, 7, 10, 0x20, -1);
        f->m_04.vy = BitStreamReadVar(&o->m_stream, 4, 7, 10, 0x20, -1);
        f->m_04.vz = BitStreamReadVar(&o->m_stream, 4, 7, 10, 0x20, -1);
        f->m_10.vx = BitStreamReadVar(&o->m_stream, 3, 5, 7, 9, 0x20, -1);
        f->m_10.vy = BitStreamReadVar(&o->m_stream, 3, 5, 7, 9, 0x20, -1);
        f->m_10.vz = BitStreamReadVar(&o->m_stream, 3, 5, 7, 9, 0x20, -1);
    } else {
        {
            Vector3 v;

            VecZero(&v);
            VecCopyL(&f->m_04, &v);
        }
        {
            SVECTOR sv;

            SVecZero(&sv);
            f->m_10 = sv;
        }
    }
    o->m_read++;
}

/* The replay's recorder, each tick: every third, the position (scaled) and
 * angle go through their histories and a frame of their changes is written. */
// The position's push is an inline (FromValue47, ReplayHistFromValue's body): its scratch
// vector's address is then built anew at each call, as the original's, and the history's
// address kept in $s2. The frame's address in a pointer local set at the top of the block
// (pf) is kept in $s3 for the write, as the original's. The angle's copy reads the history's
// three words through an inline (lw from &o->m_70, the first folded) as the original.
// The old sum is pinned to the original's $t4 (group D23c): it is live across the angle's
// block move, so the move's scratch registers are $t5-$t7 and a fourth, unused, $s5, which
// the prologue saves, as the original's frame. As a pseudo it took $v1 (or $a2), the
// histories' words shifted a register and the stores came out in another order.
// ReplayHistFromValue, inlined
static inline void FromValue47(ReplayHist *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_30, v);
    VecSubToV(&t, &h->m_30, &h->m_24);
    VecCopyL(&h->m_18, &t);
    VecSubToV(&t, &h->m_18, &h->m_0C);
    VecCopyL(&h->m_00, &t);
}
void ReplayPathRecord(ReplayPath *o, int dt, Vector3 pos, SVECTOR ang) {
    ReplayPathFrame f;
    Vector3 p;
    SVECTOR a;
    int e;

    if (!BitStreamHasBuffer(&o->m_stream) || ReplayPathHasRoom(o)) {
        return;
    }
    o->m_E8 += dt;
    if (o->m_ticks == 0) {
        ReplayPathFrame *pf = &f;
        register int old asm("$12"); // the original's $t4 (see above)

        p = pos;
        a = ang;
        VecMulFix(&p, 0x32);
        a.vx >>= 4;
        a.vy >>= 4;
        a.vz >>= 4;
        FromValue47(&o->m_posHist, &p);
        {
            Vector3 t;

            t.vx = a.vx;
            t.vy = a.vy;
            t.vz = a.vz;
            ReplayHistFromValue(&o->m_angHist, &t);
        }
        VecCopyL(&f.m_04, &o->m_posHist.m_00);
        {
            SVECTOR sv;

            SVecFromL47(&sv, &o->m_angHist.m_00);
            f.m_10 = sv;
        }
        e = o->m_E8 - o->m_E4;
        old = o->m_E0;
        o->m_DC = old;
        o->m_E0 = e;
        o->m_E4 = o->m_E8;
        f.m_00 = e - old;
        ReplayPathWriteFrame(o, pf);
        o->m_ticks = 3;
    }
    o->m_ticks--;
}

// The last frame read made the one before
static inline void Prev47(ReplayPath *o, Vector3 *pv, Vector3 *cv) {
    o->m_last.m_00 = o->m_frame.m_00;
    VecCopyL(pv, cv);
    o->m_last.m_10 = o->m_frame.m_10;
}

// ReplayHistFromDiff (a history pushed, the sums from the newest change)
static inline void Push47(ReplayHist *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_00, v);
    VecAddToV(&t, &h->m_00, &h->m_0C);
    VecCopyL(&h->m_18, &t);
    VecAddToV(&t, &h->m_18, &h->m_24);
    VecCopyL(&h->m_30, &t);
}

// The angle pushed through its history as a long vector
static inline void PushA47(ReplayHist *h, SVECTOR *a) {
    Vector3 t;

    t.vx = a->vx;
    t.vy = a->vy;
    t.vz = a->vz;
    ReplayHistFromDiff(h, &t);
}

// The angle history's newest as the angle
static inline void GetA47(SVECTOR *a, ReplayHist *h) {
    int x = h->m_30.vx;
    int y = h->m_30.vy;
    int z = h->m_30.vz;
    SVECTOR sv;

    sv.vx = x;
    sv.vy = y;
    sv.vz = z;
    *a = sv;
}

// The angle back to its scale
static inline void Shl47(SVECTOR *a) {
    int x = a->vx;
    int y = a->vy;
    int z = a->vz;

    a->vx = x << 4;
    a->vy = y << 4;
    a->vz = z << 4;
}

// IR plus IR0 times the vector in MAC (gpl 1)
#define GTE_GPL47() __asm__ volatile("nop\n\tnop\n\t.word 0x4BA8003E")

// The frames' position and angle go to the inlines as their own addresses (&o->m_C4.m_04, not a
// pointer set before the loop): the loop hoists the addresses into saved registers, and CSE reads
// each first word through the object (0xC8($s3)), as the original. The pointers for the
// interpolation are set after the loop, the position's words read into locals first. The angle
// words go through ints, which keeps the original's lw and lh.
/* The replay player, each tick: frames read up to the time reached, the
 * position and angle interpolated between the last two. */
int ReplayPathPlay(ReplayPath *o, int dt, Vector3 *pos, SVECTOR *ang) {
    int r = 0;
    Vector3 *pv, *cv;
    SVECTOR *ca;

    if (BitStreamHasBuffer(&o->m_stream) && !ReplayPathHasRoom(o)) {
        o->m_EC += dt;
        while (o->m_E8 < o->m_EC && !ReplayPathHasRoom(o)) {
            int d, e;

            Prev47(o, &o->m_last.m_04, &o->m_frame.m_04);
            ReplayPathReadFrame(o, &o->m_frame);
            Push47(&o->m_posHist, &o->m_frame.m_04);
            PushA47(&o->m_angHist, &o->m_frame.m_10);
            VecCopyL(&o->m_frame.m_04, &o->m_posHist.m_30);
            GetA47(&o->m_frame.m_10, &o->m_angHist);
            VecMulFix(&o->m_frame.m_04, 0x51EB8);
            Shl47(&o->m_frame.m_10);
            if (o->m_read == 1) {
                Prev47(o, &o->m_last.m_04, &o->m_frame.m_04);
            }
            d = o->m_E0;
            e = o->m_frame.m_00 + d;
            o->m_DC = d;
            o->m_E0 = e;
            o->m_E4 = o->m_E8;
            o->m_E8 += e;
        }
        pv = &o->m_last.m_04;
        cv = &o->m_frame.m_04;
        ca = &o->m_frame.m_10;
        {
            int k = ((o->m_EC - o->m_E4) << 12) / (o->m_E8 - o->m_E4);
            int x, y, z;
            int px, py, pz;
            SVECTOR *pa;

            {
                int ax = pv->vx;
                int ay = pv->vy;
                int az = pv->vz;
                int bx = cv->vx;
                int by = cv->vy;
                int bz = cv->vz;

                pos->vx = ax + MULSHIFT(bx - ax, k, 12);
                pos->vy = ay + MULSHIFT(by - ay, k, 12);
                pos->vz = az + MULSHIFT(bz - az, k, 12);
            }
            x = ca->vx;
            y = ca->vy;
            z = ca->vz;
            pa = &o->m_last.m_10;
            px = pa->vx;
            py = pa->vy;
            pz = pa->vz;
            GTE_MTC2(px, 25);
            GTE_MTC2(py, 26);
            GTE_MTC2(pz, 27);
            GTE_MTC2(k, 8);
            x -= px;
            y -= py;
            z -= pz;
            while (x > 0x800) {
                x -= 0x1000;
            }
            while (y > 0x800) {
                y -= 0x1000;
            }
            while (z > 0x800) {
                z -= 0x1000;
            }
            while (x < -0x800) {
                x += 0x1000;
            }
            while (y < -0x800) {
                y += 0x1000;
            }
            while (z < -0x800) {
                z += 0x1000;
            }
            GTE_MTC2(x, 9);
            GTE_MTC2(y, 10);
            GTE_MTC2(z, 11);
            GTE_GPL47();
            GTE_MFC2(x, 9);
            GTE_MFC2(y, 10);
            GTE_MFC2(z, 11);
            r = 1;
            ang->vx = x;
            ang->vy = y;
            ang->vz = z;
        }
    }
    return r;
}

void ReplayHistFromDiff(ReplayHist *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_00, v);
    VecAddToV(&t, &h->m_00, &h->m_0C);
    VecCopyL(&h->m_18, &t);
    VecAddToV(&t, &h->m_18, &h->m_24);
    VecCopyL(&h->m_30, &t);
}

void ReplayHistFromValue(ReplayHist *h, Vector3 *v) {
    Vector3 t;

    VecCopyL(&h->m_24, &h->m_30);
    VecCopyL(&h->m_0C, &h->m_18);
    VecCopyL(&h->m_30, v);
    VecSubToV(&t, &h->m_30, &h->m_24);
    VecCopyL(&h->m_18, &t);
    VecSubToV(&t, &h->m_18, &h->m_0C);
    VecCopyL(&h->m_00, &t);
}

/* The points ahead of and behind a, at its length along its angle. */
void func_80070C10(Ang47 *a, Pos47 *f, Pos47 *b) {
    Vector3 v;
    int s = Sin47(a->m_08 + 0x400);
    int c = Cos47(a->m_08 + 0x400);

    v.vx = (s * a->m_0A) >> 6;
    v.vy = 0;
    v.vz = (c * a->m_0A) >> 6;
    if (f) {
        f->m_00 = a->m_00 + v.vx;
        f->m_04 = 0;
        f->m_08 = a->m_04 + v.vz;
    }
    if (b) {
        b->m_00 = a->m_00 - v.vx;
        b->m_04 = 0;
        b->m_08 = a->m_04 - v.vz;
    }
}

/* How far p is ahead of a, along a's angle (4.12). */
int func_80070CCC(Ang47 *a, Pos47 *p) {
    int dx = p->m_00 - a->m_00;
    int dz = p->m_08 - a->m_04;
    int s = gSinCosTable[a->m_08 & 0xFFF].m_02;
    int c = gSinCosTable[a->m_08 & 0xFFF].m_00;

    return MULSHIFT(dx, s, 12) + MULSHIFT(dz, c, 12);
}

/* The angle's sine and cosine, and 0 between. */
void func_80070D54(Ang47 *a, int *out) {
    out[0] = gSinCosTable[a->m_08 & 0xFFF].m_02;
    out[1] = 0;
    out[2] = gSinCosTable[a->m_08 & 0xFFF].m_00;
}

Elem47 *func_80070D98(List47 *l, int i) {
    return &l->m_0C[i];
}

Elem47 *func_80070DB0(List47 *l) {
    return func_80070D98(l, 0);
}

Elem47 *func_80070DD0(List47 *l) {
    return func_80070D98(l, l->m_08 - 1);
}

/* Whether key is in the list from n. */
/* Whether key is in the list from n. */
int func_80070DF4(Owner47 *o, int key, Node47 *n) {
    int found = 0;

next:
    if (n) {
        found = n->m_04 == key;
        n = n->m_00;
        if (!found) {
            goto next;
        }
    }
    return found;
}

int func_80070E20(Owner47 *o, int key) {
    return func_80070DF4(o, key, (Node47 *)&o->m_60);
}

/* A walk from point pt of list l to the point p is level with: *dist its distance from the
 * point reached, step the direction (back when negative), f whether func_80071BCC must agree,
 * end the point before pt (then the walks' previous point), lo a point not to pass (then -1).
 * Written in the original's block order with gotos; each walk is a for (;;) whose -1 is
 * hoisted into a saved register by -fmove-all-movables. */
int func_80070E40(List47 *l, int pt, Pos47 *p, int *dist, int step, int f, Elem47 *end, int hi,
                  int lo) {
    int r = -1;
    int done = 0;
    int i, j, d;
    Elem47 *cur;

    if (pt == -1) {
        goto out;
    }
    cur = func_80070D98(l, pt);
    if (!cur) {
        goto out;
    }
    *dist = func_80070CCC((Ang47 *)cur, p);
    if (f) {
        int ok = (*dist < 0 && step > 0 && func_80071BCC(*p, end, cur)) ||
                 (*dist >= 0 && step < 0 && func_80071BCC(*p, cur, end));

        if (ok) {
            goto found;
        }
    }
    if (*dist >= 0) {
        goto ahead;
    }
    if (step > 0) {
        goto fwd;
    }
    if (pt == 0) {
        goto first;
    }
    /* Back, from behind: the first point p is ahead of */
    j = pt - 1;
    if (done) {
        goto fail;
    }
    if (r != -1) {
        goto out;
    }
    for (;;) {
        if (j < 0) {
            goto out;
        }
        if (j == lo) {
            done = 1;
        } else {
            int e;

            end = cur;
            cur = func_80070D98(l, j);
            *dist = e = func_80070CCC((Ang47 *)cur, p);
            if (e >= 0 && (!f || func_80071BCC(*p, cur, end))) {
                r = j;
            }
        }
        j--;
        if (done) {
            goto fail;
        }
        if (r != -1) {
            goto out;
        }
    }

fwd:
    d = *dist;
    if (pt == l->m_08 - 1) {
    none:
        r = -1;
        goto out;
    }
    i = pt + 1;
    if (done) {
        goto b_end;
    }
    if (d >= 0) {
        goto b_found;
    }
b_top:
    if (i >= l->m_08) {
        goto b_end;
    }
    if (i == lo) {
        done = 1;
        goto b_next;
    }
    cur = func_80070D98(l, i);
    d = func_80070CCC((Ang47 *)cur, p);
b_next:
    i++;
    if (done) {
        goto b_end;
    }
    if (d < 0) {
        goto b_top;
    }
b_end:
    if (d < 0) {
        goto none;
    }
b_found:
    if (i == l->m_08 - 1) {
        r = pt;
        *dist = d;
        goto out;
    }
    if (done) {
        goto fail;
    }
    if (r != -1) {
        goto out;
    }
    for (;;) {
        if (i >= l->m_08) {
            goto out;
        }
        end = cur;
        if (i == lo) {
            done = 1;
            goto c_next;
        }
        cur = func_80070D98(l, i);
        d = func_80070CCC((Ang47 *)cur, p);
        if (d >= 0) {
            if (i == l->m_08 - 1) {
                *dist = d;
                r = l->m_08 - 1;
                goto c_next;
            }
        } else if (!f || func_80071BCC(*p, end, cur)) {
            r = i - 1;
            goto c_next;
        }
        *dist = d;
    c_next:
        i++;
        if (done) {
            goto fail;
        }
        if (r != -1) {
            goto out;
        }
    }

ahead:
    if (step < 0) {
        goto back;
    }
    if (pt == l->m_08 - 1) {
    found:
        r = pt;
        goto out;
    }
    i = pt + 1;
    if (done) {
        goto fail;
    }
    if (r != -1) {
        goto out;
    }
    for (;;) {
        if (i >= l->m_08) {
            goto out;
        }
        end = cur;
        if (i == lo) {
            done = 1;
            goto d_next;
        }
        cur = func_80070D98(l, i);
        d = func_80070CCC((Ang47 *)cur, p);
        if (d >= 0) {
            if (i == l->m_08 - 1) {
                *dist = d;
                r = l->m_08 - 1;
                goto d_next;
            }
        } else if (!f || func_80071BCC(*p, end, cur)) {
            r = i - 1;
            goto d_next;
        }
        *dist = d;
    d_next:
        i++;
        if (done) {
            goto fail;
        }
        if (r != -1) {
            goto out;
        }
    }

back:
    if (pt == 0) {
    first:
        r = 0;
        goto out;
    }
    if (r != -1) {
        goto out;
    }
    i = pt - 1;
    for (;;) {
        if (i < 0) {
            goto out;
        }
        end = cur;
        if (i == lo) {
            done = 1;
            goto e_next;
        }
        cur = func_80070D98(l, i);
        d = func_80070CCC((Ang47 *)cur, p);
        if (d < 0 && (!f || func_80071BCC(*p, cur, end))) {
            r = i + 1;
            *dist = d;
            goto e_next;
        }
        *dist = d;
    e_next:
        i--;
        if (r != -1) {
            break;
        }
    }
out:
    if (done) {
    fail:
        r = -1;
    }
    return r;
}
