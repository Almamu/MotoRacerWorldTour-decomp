#include "common.h"
#include "langimg/vecmath.h"
#include "langimg/timer.h"
#include "langimg/sfx.h"
#include "langimg/scenesound.h"
#include "langimg/bikesound.h"

/* The sound entries' classes and their manager (docs/matching/issue-47-langimg-chunk46.md) */

extern "C" {

// What a bike's sounds read
struct Ride46 {
    u8 m_00[0x59];
    s8 m_59;
    u8 m_5A[0xA];
    Vector3 m_64; // its position
    u8 m_70[0x74];
    int m_E4;
    u8 m_E8[0x28];
    int m_110; // the speed
    u8 m_114[8];
    Vector3 m_11C;
    u8 m_128[4];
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
struct Bike46 {
    u8 m_00[0x30];
    Ride46 *m_30;
    u8 m_34[0x155];
    s8 m_189;
};
extern short D_800C8330[], D_800C8340[], D_800C8350[];
int func_80063A30(Ride46 *r);
void BikeSoundUpdate(BikeSound *s, Bike46 *b);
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
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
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
                            gSinCosTable[(ph + func_800A6FA0(el, 0x1000, per)) & 0xFFF][0]) >>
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
                    v->m_22 = v->m_20 + d->m_32 * gSinCosTable[((el << 12) / d->m_18) & 0xFFF][0];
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
void BikeSoundUpdate(BikeSound *s, Bike46 *b) {
    Ride46 *r = b->m_30;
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
void BikeSoundBUpdate(BikeSoundB *s, Bike46 *b);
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
void BikeSoundBUpdate(BikeSoundB *s, Bike46 *b) {
    Ride46 *r;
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
void BikeSoundAUpdate(BikeSoundA *s, Bike46 *b);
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
void BikeSoundAUpdate(BikeSoundA *s, Bike46 *b) {
    Ride46 *r;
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
