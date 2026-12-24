#include "common.h"

/* The sound entries' classes and their manager (docs/matching/issue-47-langimg-chunk46.md) */

extern "C" {
struct VtEntry46 {
    short m_delta;
    short m_index;
    void (*m_func)(void *self);
};
// A sound: its vtable at 0x0C
struct Snd46 {
    int m_00;
    int m_04; // a voice, or -1
    u8 m_08;
    u8 m_09;
    u8 m_0A[2];
    VtEntry46 *m_0C;
};
// The entries' two kinds of sound
struct SndA46 : Snd46 {
    int m_10[5];
    int m_24; // when the idle sound started
    u8 m_28;
    s8 m_29; // in the air last time
    short m_2A;
    int m_2C;
    int m_30; // the idle sound's length
    int m_34;
    s8 m_38[6]; // the sample lists' next
    u8 m_3E[2];
};
struct SndB46 : Snd46 {
    int m_10[4];
    int m_20;
    int m_24;
    int m_28;
    int m_2C;
};
// An entry (124 bytes, chunk_47's Ent47): two sounds
struct Ent46 {
    SndA46 m_00;
    SndB46 m_40;
    u8 m_70;
    u8 m_71[7];
    int m_78;
};
struct Elt46 {
    u8 m_00[0xC];
};
// The manager's channels, 0x4C0 bytes each
struct Chan46 {
    u8 m_000[0x400];
    Elt46 m_400[16];
};
struct Mgr46 {
    Chan46 m_00[2];
    u8 m_980[8];
    short *m_988;
};
// A sound's definition: its samples and the spreads of its values
struct Def46 {
    u8 m_00[8];
    u16 *m_08; // the samples
    s8 m_0C;   // how many
    s8 m_0D;   // the pan
    s8 m_0E;   // its spread
    u8 m_0F;
    int m_10;
    int m_14;
    int m_18;
    int m_1C;
    int m_20;   // the attack's time
    int m_24;   // the release's time
    int m_28;   // the tremolo's period
    short m_2C; // and depth
    u16 m_2E;   // flags
    short m_30;
    short m_32;
    u8 m_34[2];
    short m_36; // the volume
    u16 m_38;
    short m_3A;
    short m_3C;
    short m_3E;
};
// A bank of definitions, played in turn
struct Bank46 {
    int m_00;
    Def46 **m_04;
};
struct Vec46 {
    int vx, vy, vz;
};
struct Time46 {
    int m_t : 30;
    u32 m_f : 2;
};
// A voice's attributes, as func_800144B8 takes them
struct Attr46 {
    u16 m_00; // the mask
    u16 m_02;
    u8 m_04[8];
    int m_0C;
    u8 m_10[4];
    int m_14;
    int m_18;
    u8 m_1C[0x1C];
};
// A playing voice
struct Voice46 {
    Bank46 *m_00;
    Def46 *m_04;
    u8 m_08[4];
    short m_0C; // the bank's next
    short m_0E; // the sample
    int m_10;   // the voice, or -1
    int m_14;   // when it started
    int m_18;
    int m_1C;
    short m_20;
    short m_22;
    u16 m_24;
    short m_26;
    u8 m_28;
    s8 m_29;
    s8 m_2A;
    s8 m_2B; // it played last time
    int m_2C;
    int m_30;
    Vec46 m_34;
};

extern Mgr46 *D_800C7F28;
extern int D_800C7F90;
extern u8 D_800D11D0[];
extern u8 D_800C8428[]; // Snd46's vtable
void func_8006D1EC(Mgr46 *m);
void func_8006D230(Mgr46 *m);
void func_8006D18C(Mgr46 *m, u8 *w);
void func_8006D314(Mgr46 *m, int a);
void func_8006D388(Mgr46 *m, int a);
void func_8006D12C(Chan46 *c, int b);
void func_8006E9DC(SndA46 *s);
void func_8006E328(SndB46 *s);
void func_8006E378(SndB46 *s);
void func_80014B74(u8 *w, int v);
void func_8006D2E0(Mgr46 *m, int a, int i);
void func_8006CEAC(Elt46 *e);
void func_800144B8(u8 *w, int v, Attr46 *a);
int func_80014A98(u8 *w, int a, int mode);
void func_80014B18(u8 *w, int v);
void func_8006EA88(SndA46 *s);
void func_8006E3C8(SndB46 *s);
void func_8006D388(Mgr46 *m, int a);
void func_8006D420(Mgr46 *m, int k);
void func_8006D6C8(Voice46 *v);
void func_8006D748(Voice46 *v);
void func_8006D4B0(Voice46 *v);
// What a bike's sounds read
struct Ride46 {
    u8 m_00[0x59];
    s8 m_59;
    u8 m_5A[0xA];
    Vec46 m_64; // its position
    u8 m_70[0x74];
    int m_E4;
    u8 m_E8[0x28];
    int m_110; // the speed
    u8 m_114[8];
    Vec46 m_11C;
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
extern int D_800CB5D0; // the game's mode
extern short D_800C8330[], D_800C8340[], D_800C8350[];
int func_80063A30(Ride46 *r);
void func_80014368(u8 *w, int v, int vol);
void func_8006E144(Snd46 *s, Bike46 *b);
int func_800B6318(void); // rand
extern Time46 D_800D6124;
void func_8006D7E4(Voice46 *v);
void func_8006F21C(Ent46 *e);

void func_8006D3E0(Mgr46 *m, int i, int b);
void func_8006DF68(void);
void func_8006DF90(void);
void func_8006DFB4(void);
void func_8006DFD8(int a, int b);
void func_8006E004(int a);
void func_8006E02C(int a);
Snd46 *func_8006E054(Snd46 *s);
void func_8006E088(Snd46 *s);
void func_8006E0C0(Snd46 *s);
void func_8006E0FC(Snd46 *s);
void func_8006EA48(Snd46 *s);
void func_8006F1E0(Ent46 *e);
void func_8006F270(Ent46 *e);
}

static inline void VecZero46(Vec46 *v) {
    v->vx = 0;
    v->vy = 0;
    v->vz = 0;
}

// A voice stopped, if there is one
static inline void StopVoice46(int *v) {
    if (*v != -1) {
        func_80014B74(D_800D11D0, *v);
        *v = -1;
    }
}

#define VCALL46(p, i) ((p)->m_0C[i].m_func((char *)(p) + (p)->m_0C[i].m_delta))

void func_8006D388(Mgr46 *m, int a) {
    u32 i;

    for (i = 0; i < 2; i++) {
        func_8006D2E0(m, a, i);
    }
}

void func_8006D3E0(Mgr46 *m, int i, int b) {
    D_800C7F90 = i;
    func_8006D12C(&m->m_00[i], b);
    D_800C7F90 = -1;
}

void func_8006D420(Mgr46 *m, int k) {
    Chan46 *c;
    u32 i;

    if (m->m_988[k] != -1) {
        for (i = 0, c = m->m_00; i < 2; i++, c++) {
            func_8006CEAC(&c->m_400[m->m_988[k]]);
        }
    }
}

/* A voice set up from its bank's next definition, its values spread at
 * random. */
#ifdef NON_MATCHING
// 14 off (56 before): each random value in a variable of its own (one `x` for the four outranks
// the definition for $s0) and the last two fields read before the other stores give the
// original's registers. Left: the original loads the definition first, before the stores
// (GCC just before its test), and reads d->m_36 into $v1 and v->m_20 into $a0 (ours the reverse).
void func_8006D4B0(Voice46 *v) {
    Def46 *d = v->m_04;

    v->m_10 = -1;
    v->m_2A = 1;
    v->m_28 = 0;
    v->m_20 = 0x1000;
    v->m_14 = D_800D6124.m_t;
    if (d) {
        u16 *p;

        d = v->m_00->m_04[v->m_0C++];
        if (v->m_0C == v->m_00->m_00) {
            v->m_0C = 0;
        }
        if (d->m_2E & 0x2000) {
            v->m_28 = 2;
        }
        if (d->m_2E & 0x4000) {
            v->m_28 = 1;
        }
        p = d->m_08;
        if (d->m_0C) {
            p += func_800B6318() % d->m_0C;
        }
        v->m_0E = *p;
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
            int x = d->m_0D;

            if (d->m_0E) {
                x += func_800B6318() % d->m_0E;
            }
            v->m_29 = x;
        }
    }
    v->m_24 = d->m_36;
    v->m_22 = v->m_20;
    v->m_04 = d;
    v->m_26 = 0x40;
    v->m_2C = 0;
    v->m_30 = 0;
    VecZero46(&v->m_34);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_46", func_8006D4B0);
#endif

/* The voice's volume, pitch and envelope set from its definition. */
void func_8006D6C8(Voice46 *v) {
    Attr46 a;

    if (v->m_10 != -1) {
        Def46 *b = v->m_04;
        // The original stores the mask three times as it builds it (1, 9, 0x89): through a
        // volatile pointer, or GCC keeps the last store only. With the definition read where it's
        // used, its load came after the mask's
        volatile u16 *mask = &a.m_00;

        *mask = 1;
        *mask = 1 | 8;
        *mask = 1 | 8 | 0x80;
        a.m_02 = v->m_24;
        a.m_0C = v->m_20;
        a.m_14 = b->m_3C << 12;
        a.m_18 = b->m_3E << 12;
        func_800144B8(D_800D11D0, v->m_10, &a);
    }
}

// Whether x is 0, as a value: written in place, GCC branched to pick the mode's two constants
// where the original computes it with sltiu
static inline int Not46(int x) {
    return x == 0;
}

/* The voice started. */
void func_8006D748(Voice46 *v) {
    u16 f;

    v->m_10 = -1;
    v->m_2A = 1;
    f = v->m_04->m_2E;
    if (f & 6) {
        v->m_10 = func_80014A98(D_800D11D0, v->m_0E, (Not46(f & 4) << 11) | 0x56);
    } else {
        v->m_10 = func_80014A98(D_800D11D0, v->m_0E, 0);
    }
    func_8006D6C8(v);
    func_80014B18(D_800D11D0, v->m_10);
    v->m_2A = 0;
}

void func_8006D7E4(Voice46 *v) {
    if (!v->m_2A) {
        if (v->m_10 != -1) {
            func_80014B74(D_800D11D0, v->m_10);
            v->m_10 = -1;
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
extern Game46 *D_800C5E14;
extern short D_800BF3A0[][2]; // sines and cosines by angle (4.12)
void func_800998D0(Vec46 *d, Vec46 *a, Vec46 *b);
int func_8009923C(Vec46 *v);
int func_800A6FA0(int a, int b, int c);
int func_8001456C(u8 *w, int v);
void func_8006D844(Voice46 *v, int on, Vec46 *pos, u8 *who);
}

// The sound world's listener
struct World46 {
    u8 m_00[0x1CD4];
    Vec46 *m_1CD4;
    int m_1CD8;
};
static inline void Listen46(World46 *w, Vec46 *p) {
    w->m_1CD4 = p;
    w->m_1CD8 = 0;
}

static inline void VecCopyL46(Vec46 *d, Vec46 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

/* A voice's update: stopped when too far, its tremolo and envelope stepped by its state. */
void func_8006D844(Voice46 *v, int on, Vec46 *pos, u8 *who) {
    Def46 *d = v->m_04;

    if (d) {
        int dist = 0;
        int near = 0;
        int now;
        u32 el;
        int vol;
        Vec46 u;
        int start;

        v->m_26 = d->m_38;
        start = v->m_14;
        Listen46((World46 *)D_800D11D0, pos);
        now = D_800D6124.m_t;
        el = now - start;
        if (d->m_2E & 6) {
            Vec46 t;

            func_800998D0(&t, pos, (Vec46 *)(who + 0xF8));
            VecCopyL46(&u, &t);
            dist = func_8009923C(&u);
            if ((d->m_3E << 12) < dist) {
                on = 0;
            }
        }
        if (on && !v->m_2B) {
            func_8006D4B0(v);
        }
        if (d->m_2E & 0x800) {
            func_800998D0(&u, (Vec46 *)(D_800C5E14->m_378[D_800C7F90].m_318 + 0x64), pos);
            near = func_8009923C(&u);
        }
        if (!on) {
            func_8006D7E4(v);
        } else {
            if ((d->m_2E & 1) && v->m_28 == 5 && v->m_2A) {
                func_8006D748(v);
            }
            vol = d->m_36;
            if (d->m_2E & 0x100) {
                int per = d->m_28;
                int ph = 0;

                if (per) {
                    if (per < 0) {
                        per = -per;
                        ph = 0x800;
                    }
                    vol +=
                        (d->m_2C * D_800BF3A0[(ph + func_800A6FA0(el, 0x1000, per)) & 0xFFF][0]) >>
                        12;
                }
            }
            // The empty case far out (dropped, its code the default's) keeps GCC from a jump
            // table: the original tests the states with a tree
            switch (v->m_28) {
            case 0xFF:
                break;
            case 0:
                if (v->m_18 < el) {
                    v->m_28 = 2;
                }
                break;
            case 2:
                if (d->m_2E & 0x800) {
                    int lim = d->m_3A << 12;

                    if (lim < v->m_30 && lim >= near) {
                        v->m_28 = 3;
                    }
                } else {
                    v->m_28 = 3;
                }
                break;
            case 3:
                v->m_14 = now;
                if (d->m_2E & 0x10) {
                    vol = 0;
                    v->m_28 = 4;
                } else {
                    v->m_28 = 5;
                }
                if (d->m_2E & 8) {
                    v->m_26 = func_800B6318() % 128 - 0x40;
                }
                if (on) {
                    func_8006D748(v);
                }
                break;
            case 4: {
                int t = el * vol / d->m_20;

                if (vol < t) {
                    t = vol;
                }
                vol = t;
                if (d->m_2E & 0x40) {
                    v->m_22 = v->m_20 + el * d->m_32 / d->m_20;
                }
                if ((u32)d->m_20 < el) {
                    v->m_14 = now;
                    v->m_28 = 5;
                }
                break;
            }
            case 5:
                if (!(d->m_2E & 0x80)) {
                    if (d->m_2E & 0x400) {
                        if (!func_8001456C(D_800D11D0, v->m_10)) {
                            v->m_28 = 7;
                            v->m_14 = now;
                        }
                    } else if (v->m_1C < el) {
                        v->m_28 = (d->m_2E & 0x20) ? 6 : 7;
                        v->m_14 = now;
                    }
                }
                if (d->m_2E & 0x1000) {
                    int dd, pm, vv;

                    func_800998D0(&u, &v->m_34, pos);
                    dd = func_8009923C(&u);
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
                if (d->m_2E & 0x200) {
                    v->m_22 = v->m_20 + d->m_32 * D_800BF3A0[((el << 12) / d->m_18) & 0xFFF][0];
                }
                break;
            case 6: {
                int a = 0;

                if ((u32)d->m_24 < el) {
                    v->m_14 = now;
                    v->m_28 = 7;
                } else {
                    if (d->m_2E & 0x40) {
                        v->m_22 = v->m_20 + (d->m_24 - el) * d->m_32 / d->m_24;
                    }
                    a = (d->m_24 - (int)el) * vol / d->m_24;
                }
                vol = a;
                break;
            }
            case 7:
                v->m_14 = now;
                v->m_28 = (d->m_2E & 0x2000) ? 8 : 9;
                func_8006D7E4(v);
                break;
            case 8:
                if (el < v->m_18) {
                    v->m_28 = 9;
                }
                break;
            case 9:
                if (--v->m_29 > 0) {
                    v->m_28 = 3;
                } else {
                    func_8006D4B0(v);
                }
                break;
            }
            v->m_24 = vol;
            func_8006D6C8(v);
        }
        v->m_2C = dist;
        v->m_30 = near;
        v->m_2B = on;
        if (pos) {
            VecCopyL46(&v->m_34, pos);
        }
    }
}

void func_8006DF68(void) {
    func_8006D18C(D_800C7F28, D_800D11D0);
}

void func_8006DF90(void) {
    func_8006D1EC(D_800C7F28);
}

void func_8006DFB4(void) {
    func_8006D230(D_800C7F28);
}

void func_8006DFD8(int a, int b) {
    func_8006D3E0(D_800C7F28, a, b);
}

void func_8006E004(int a) {
    func_8006D314(D_800C7F28, a);
}

void func_8006E02C(int a) {
    func_8006D388(D_800C7F28, a);
}

Snd46 *func_8006E054(Snd46 *s) {
    s->m_0C = (VtEntry46 *)D_800C8428;
    func_8006E088(s);
    return s;
}

void func_8006E088(Snd46 *s) {
    s->m_04 = -1;
    VCALL46(s, 2);
}

void func_8006E0C0(Snd46 *s) {
    s->m_00 = 0;
    s->m_09 = 0;
    s->m_08 = 0;
    VCALL46(s, 3);
}

void func_8006E0FC(Snd46 *s) {
    if (s->m_04 != -1) {
        func_80014B74(D_800D11D0, s->m_04);
        s->m_04 = -1;
    }
}

#ifdef NON_MATCHING
// 29 off (100 before): the voices' bank passed through a second name for its address after the
// stop (D_800D11D0b: CSE kept the first call's high half in $s1 for the later ones, which pushed
// the saved registers one along), and the gear set in each arm of the table's choice (one
// assignment before the test is scheduled first, which gives its constants and the table other
// registers and drops the original's per-arm shifts). Left: the call's result copied out of $v0
// for the arms (the original shifts it there once, the gear's sign extension in the first test's
// delay slot), and the registers that follows.
extern u8 D_800D11D0b[] asm("D_800D11D0");
/* The engine's sound: by the gear, its volume from the speed. */
void func_8006E144(Snd46 *s, Bike46 *b) {
    Ride46 *r = b->m_30;
    short *t;
    int k;
    int sp;
    int vol;
    s8 g;

    if (r->m_158) {
        s->m_00 = D_800D6124.m_t;
    }
    s->m_09 = s->m_08;
    {
        int n = func_80063A30(r);

        s->m_08 = n;
        sp = r->m_110;
        if (D_800CB5D0 != 5) {
            g = n;
            t = D_800C8350;
            if (D_800CB5D0 == 1) {
                t = D_800C8340;
            }
        } else {
            g = n;
            t = D_800C8330;
        }
    }
    k = t[g];
    sp = (sp ^ (sp >> 31)) - (sp >> 31);
    if (sp > 0) {
        if (sp > 0x13FFF) {
            vol = 0x7F;
        } else {
            vol = sp * 127 / 0x14000;
        }
    } else {
        vol = 0;
    }
    if (vol && k != -1 && !b->m_189) {
        if ((s8)s->m_09 != g) {
            StopVoice46(&s->m_04);
        }
        if (s->m_04 == -1) {
            int n = func_80014A98(D_800D11D0b, k, 0);

            s->m_04 = n;
            func_80014B18(D_800D11D0b, n);
        }
        func_80014368(D_800D11D0b, s->m_04, vol);
    } else {
        StopVoice46(&s->m_04);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_46", func_8006E144);
#endif

void func_8006E328(SndB46 *s) {
    func_8006E088(s);
    s->m_10[0] = -1;
    s->m_10[1] = -1;
    s->m_10[2] = -1;
    s->m_10[3] = -1;
    VCALL46(s, 2);
}

void func_8006E378(SndB46 *s) {
    func_8006E0C0(s);
    s->m_20 = 1;
    s->m_24 = 0;
    s->m_28 = 0;
    s->m_2C = 0;
    VCALL46(s, 3);
}

void func_8006E3C8(SndB46 *s) {
    func_8006E0FC(s);
    StopVoice46(&s->m_10[0]);
    StopVoice46(&s->m_10[1]);
    StopVoice46(&s->m_10[2]);
    StopVoice46(&s->m_10[3]);
}

extern "C" {
extern int D_800CB84C;
extern short D_800C8368[]; // the gears' sounds
u16 func_80014C24(u8 *w, int i);
void func_8001444C(u8 *w, int v, int x);
int func_8001467C(u8 *w, int a, int b, int other);
void func_800143E0(u8 *w, int v, int x);
void func_800142E0(u8 *w, int v, int vol, int x);
void func_8006E474(SndB46 *s, Bike46 *b);
}

// An engine speed's curve: linear, then squared from 0xB33
static inline int Curve46(int x, int k) {
    return (x < k ? x * k : x * x) >> 12;
}

// A random number below n
static inline int Rand46(int n) {
    return func_800B6318() % n;
}

#ifdef NON_MATCHING
// Every call and test in order, registers differ (237 off): the original reads the game's mode
// before the second curve and copies the curved engine speed into another register for the
// comparisons, and its values take other saved registers from there.
/* The second kind's sound: the engine's (from the base's), its pitch and volume from the
 * engine's speed against the gear's, a rumble toggled at random, and the skid's by the
 * wheel's slip. */
void func_8006E474(SndB46 *s, Bike46 *b) {
    Ride46 *r;
    int rpm;
    int sp;
    s8 c149, c148, c14A;
    int e4;
    Vec46 p, q;
    int gear;
    int slip, mode, t0, base, vol, lo, hi, pitch, k;
    int lin;

    func_8006E144(s, b);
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
    t0 = 0;
    rpm = Curve46(rpm, lin);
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
    base = Curve46(r->m_12E + 0x98, lin);
    if (base < rpm) {
        if (rpm < base + 0x51) {
            vol = ((rpm - base) << 6) / 81 + 0x3F;
        } else {
            vol = 0x7F;
        }
    } else {
        vol = 0x3F;
    }
    lo = 0x666;
    if (D_800CB5D0 == 6) {
        hi = 0x2999;
    } else {
        lo = 0x599;
        if (!D_800CB84C) {
            lo = 0x666;
            hi = 0x1E66;
        } else {
            hi = 0x2000;
        }
    }
    if (rpm > 0) {
        if (rpm < 0x1000) {
            pitch = lo + (hi - lo) * rpm / 4096;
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
        k = func_80014C24(D_800D11D0, 0x4A);
        if (s->m_10[1] == -1) {
            int f = (r->m_59 != 0) << 8;
            int h = func_80014A98(D_800D11D0, 0x4A, f);

            s->m_10[1] = h;
            func_8001444C(D_800D11D0, h, k);
            func_80014B18(D_800D11D0, s->m_10[1]);
            if (f) {
                h = func_8001467C(D_800D11D0, 0x68, 0x200, s->m_10[1]);
                s->m_10[2] = h;
                func_80014B18(D_800D11D0, h);
            }
        }
        now = D_800D6124.m_t;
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
        func_800143E0(D_800D11D0, s->m_10[2], s->m_2C << 12);
        func_800142E0(D_800D11D0, s->m_10[1], vol, pitch + s->m_24);
    }
    slip >>= 4;
    s->m_20 = mode;
    if (slip > 0) {
        if (slip < 0xCCC) {
            vol = slip * 127 / 0xCCC;
        } else {
            vol = 0x7F;
        }
    } else {
        vol = 0;
    }
    if (slip > 0) {
        if (slip < 0x800) {
            pitch = -(slip * 0x266) / 2048 + 0x1599;
        } else {
            pitch = 0x1333;
        }
    } else {
        pitch = 0x1599;
    }
    if (vol && !b->m_189) {
        int id = D_800C8368[gear];

        if ((s8)s->m_09 != gear) {
            StopVoice46(&s->m_10[3]);
            if (id == 0x55) {
                int h = func_80014A98(D_800D11D0, 0x63, 0);

                func_80014368(D_800D11D0, h, 0x7F);
                func_80014B18(D_800D11D0, h);
            }
        }
        if (s->m_10[3] == -1) {
            int h = func_80014A98(D_800D11D0, id, 0);

            s->m_10[3] = h;
            func_80014B18(D_800D11D0, h);
        }
        func_800142E0(D_800D11D0, s->m_10[3], vol, pitch);
    } else {
        StopVoice46(&s->m_10[3]);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_46", func_8006E474);
#endif

void func_8006E9DC(SndA46 *s) {
    func_8006E088(s);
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

void func_8006EA48(Snd46 *s) {
    func_8006E0C0(s);
    VCALL46(s, 3);
}

void func_8006EA88(SndA46 *s) {
    func_8006E0FC(s);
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
int func_80014C70(u8 *w, int i);
void func_8006EB54(SndA46 *s, Bike46 *b);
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
void func_8006EB54(SndA46 *s, Bike46 *b) {
    Ride46 *r;
    int air, c149, rpm, sp, shift, bk, eng;
    int idle, run, skid;
    Vec46 p, q;
    Set46 *set;
    int k;

    func_8006E144(s, b);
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
        h = func_80014A98(D_800D11D0, 0x60, 0);
        func_80014368(D_800D11D0, h, vol);
        func_80014B18(D_800D11D0, h);
    }
    if (D_800CB5D0 != 1) {
        if (D_800CB5D0 != 2) {
            k = 3;
            if (D_800CB5D0 == 4) {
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
    } else if ((u32)(D_800D6124.m_t - s->m_34) >= 0x33 && !air) {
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
            h = func_80014A98(D_800D11D0, 0x4A, 0);
            s->m_10[1] = h;
            if (smp != -1) {
                func_8001444C(D_800D11D0, h, smp);
            }
            func_80014B18(D_800D11D0, s->m_10[1]);
        }
        pt = 0x1000;
        if (D_800CB5D0 != 3) {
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
        func_800143E0(D_800D11D0, s->m_10[1], pt);
    }
    if (!skid) {
        StopVoice46(&s->m_10[3]);
    } else if (s->m_10[3] == -1) {
        int smp = Next46(&set->m_28, &s->m_38[5]);
        int h = func_80014A98(D_800D11D0, 0x53, 0);

        s->m_10[3] = h;
        if (smp != -1) {
            func_8001444C(D_800D11D0, h, smp);
        }
        func_80014B18(D_800D11D0, s->m_10[3]);
    }
    if (!run) {
        StopVoice46(&s->m_10[2]);
    } else {
        if (s->m_10[2] == -1) {
            int smp = Next46(&set->m_20, &s->m_38[4]);
            int h;

            s->m_30 = func_80014C70(D_800D11D0, 0x4E) - 1000;
            h = func_80014A98(D_800D11D0, 0x4E, 0);
            s->m_10[2] = h;
            if (smp != -1) {
                func_8001444C(D_800D11D0, h, smp);
            }
            func_80014B18(D_800D11D0, s->m_10[2]);
            s->m_24 = D_800D6124.m_t;
        }
        if (s->m_10[2] != -1 && (u32)s->m_30 < (u32)(D_800D6124.m_t - s->m_24)) {
            idle = 1;
        }
    }
    if (!idle) {
        StopVoice46(&s->m_10[0]);
    } else if (s->m_10[0] == -1) {
        int h = func_80014A98(D_800D11D0, 0x48, 0);

        s->m_10[0] = h;
        func_80014B18(D_800D11D0, h);
    }
    s->m_29 = air;
    s->m_2C = q.vy;
}

void func_8006F1E0(Ent46 *e) {
    func_8006E9DC(&e->m_00);
    func_8006E328(&e->m_40);
    e->m_70 = 1;
    e->m_78 = -1;
}

void func_8006F21C(Ent46 *e) {
    func_8006EA88(&e->m_00);
    func_8006E3C8(&e->m_40);
    if (e->m_78 != -1) {
        func_80014B74(D_800D11D0, e->m_78);
        e->m_78 = -1;
    }
}

void func_8006F270(Ent46 *e) {
    func_8006EA48(&e->m_00);
    func_8006E378(&e->m_40);
}
