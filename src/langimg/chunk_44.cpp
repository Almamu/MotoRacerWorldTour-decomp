#include "common.h"
#include "gte.h"
#include "mulshift.h"
#include "langimg/motor.h"

/* (docs/matching/issue-45-langimg-chunk44.md) */

extern "C" {
// A GCC 2 vtable entry
struct VtEntry {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};
#define VCALLV(o, i) (((void (*)(void *))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta))
#define VCALL2(o, i, a, b) \
    (((int (*)(void *, int, int))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta, a, b))

// A sound object (vtable D_800C7724)
struct Snd44 {
    u8 m_type;
    u8 m_01, m_02;
    s8 m_03; // its id
    int m_04, m_08;
    VtEntry *m_vt; // 0x0C
    int m_10, m_14;
    int m_18, m_1C, m_20, m_24; // the move's start and end, scaled
    int m_28, m_2C;             // its first and last frames
    int m_30;                   // the scale's shift
    short m_34, m_36;
    int m_38, m_3C;
    short m_40, m_42;
    int m_44;
};

// One subclass (vtable D_800C76DC)
struct SndA44 {
    Snd44 m_base;
    short m_48, m_4A;
    int m_4C;
};

// Another (vtable D_800C769C)
struct SndB44 {
    Snd44 m_base;
    int m_48;
};

// Containers
struct Three44 {
    int m_00, m_04, m_08;
};
struct Nine44 {
    int m_00, m_04, m_08, m_0C, m_10, m_14, m_18, m_1C, m_20;
};
struct Four44 {
    short m_00, m_02;
    void *m_04;
    void *m_08;
    void *m_0C;
};
struct Arr44 {
    int m_00, m_04, m_08, m_0C, m_10;
    void *m_14;
    int m_18, m_1C;
};
struct Two44 {
    u8 m_00[4];
    int m_04;
    u8 m_08[8];
    int m_10;
};
struct Ref44 {
    Snd44 *m_00;
    int m_04;
    u8 m_08[4];
    u8 m_0C[0xC];
    int m_18;
};
// A list of sounds
struct Cnt44 {
    Snd44 **m_items;
    int m_n;
    int m_08; // the first free one
};

// Scales for a sound's position
struct Pos44 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[4];
    int m_20;
    u8 m_24[0xC];
    int m_30, m_34;
};

struct Flags44 {
    int m_00;
    int m_04;
};

extern VtEntry D_800C7724[], D_800C76DC[], D_800C769C[];
extern int D_800CB480;
extern int D_800D11C0[];
void __builtin_delete(void *p);
void __builtin_vec_delete(void *p);
void func_80097E4C(int a, int x, int y, int z);
void func_8006A6B0(struct Texts44 *o, int k);
void func_8006AB3C(Cnt44 *c, int i);

void func_8006973C(int a, short *v);
// Two scales, in 4096ths
struct Scale44 {
    u16 a, b;
};
// The parts' table: per part choice, two factors of each gear's ratio, and the scales of the
// motor's values
struct Parts44 {
    u8 m_00[0x20];
    u8 m_20[6][6][2]; // per gear, per gearbox choice
    u8 m_68[4][2];    // per final drive choice
    u8 m_70[42][2];   // per wheel choice
    Scale44 m_C4[5];  // per engine choice: m_2C's scale, m_26's
    Scale44 m_D8[5];  // m_40's, m_3C's
    Scale44 m_EC[5];  // m_38's
};
// A bike's chosen parts
struct Setup44 {
    int m_00; // how many gears
    u8 m_04[0x1C];
    Parts44 *m_20;
};
int func_80097A68(int x, int sh, int n);
void func_8002320C(Motor *m);
void func_8006976C(Setup44 *s, int i, Motor *m);
void func_80069A88(int *p);
Snd44 *func_80069F50(Snd44 *o);
void func_80069F84(Snd44 *o);
void func_8006A0D0(void);
void func_8006A224(Snd44 *o);
SndA44 *func_8006A258(SndA44 *o);
void func_8006A294(SndA44 *o);
void func_8006A3E4(Snd44 *o, int a);
void func_8006A420(SndA44 *o);
Four44 *func_8006A460(Four44 *t);
void func_8006A494(Four44 *t, int flags);
SndB44 *func_8006A7D8(SndB44 *o);
void func_8006A814(SndB44 *o);
Three44 *func_8006A8FC(Three44 *p);
void func_8006ACB0(Cnt44 *c);
Nine44 *func_8006AF80(Nine44 *p);
void func_8006AFA4(Ref44 *r, int a);
Arr44 *func_8006AFEC(Arr44 *p);
void func_8006B018(Arr44 *p, int flags);
void func_8006B05C(Arr44 *p);
void func_8006B128(Two44 *p, int a);
extern int D_800D11B0[], D_800D11B8[], D_800D11C8[];
extern Flags44 *D_800CAE80;
void func_800B031C(int a, int b);
void *__builtin_vec_new(unsigned int n);
void *memset(void *p, int c, unsigned int n);
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta, a))

int func_8006AC5C(Cnt44 *c, int id);
void func_80069ACC(void);
void func_8006A4D8(Four44 *t);
int *func_80069A28(int *p);
int func_8006AD00(Cnt44 *c);
void func_80069FB8(Snd44 *o, Pos44 *x);
void func_8006A028(Snd44 *o, int x, int y, int t, short d);
void func_8006A0D8(Snd44 *o, int now);
int func_8006A1B4(Snd44 *o, int a);
void func_8006A914(Cnt44 *c, int n);
void func_8006B330(void *x, Ref44 *r, int a);
void func_8006ABD4(Cnt44 *c, int id);
void func_8006B098(Arr44 *p, int n);
extern int D_800D60EC; // the frame
extern u8 D_800C885C, D_800C885D;
extern int D_800C8860;
extern int D_800CC030[];
int func_80077BE4(int a, int b, int c, int d);

void func_8006A534(Four44 *t, int n, short m);
int func_8006A994(Cnt44 *c, int a, Snd44 *s, short b);
int func_8006A848(SndB44 *o, int a);
// Texts for a list of sounds: the list and its count, a buffer, its size and its free space
struct Texts44 {
    short m_00;
    short m_02;
    SndA44 *m_04;
    char *m_08;
    char *m_0C;
};
int func_8006B9F8(SndA44 *o, int n);
int func_8006A5D0(Texts44 *o, char *t, int len);
extern int D_800D60EC;
void func_8006AB3C(Cnt44 *c, int i);
void func_8006AD60(Cnt44 *c, int force);
extern SndA44 *D_800CB484; // D_800CB480's list (Texts44.m_04)
SndA44 *func_8006AA30(Cnt44 *c, int a, char *t, int x, int y, int col, short h);
extern int D_800C89D0;
extern int D_800C89D8;
extern u8 D_800C89D4, D_800C89D5;
void func_80080F8C(void);
void func_80080040(int font, char *s, int x, int y, short *h);
int func_8006A2D4(SndA44 *o, int a, short *h);
// The game's system object: the camera's player at 0x64, a vtable at 0x68
struct Sys44 {
    u8 m_00[0x64];
    int m_64;
    VtEntry *m_68;
};
extern Sys44 *D_800C886C;
extern void *D_800C8D90;
void func_80079AE4(void *m, int scale);
void func_8006AE54(Cnt44 *c, int id);
extern int D_800D11A8[];
extern int D_800B8788[][8];
void func_80069B24(void);
// A bike as the pad's vibration reads it (bike.h's Bike)
struct Bike44 {
    u8 m_00[0x5B];
    s8 m_5B; // landed
    u8 m_5C[0xB0];
    int m_10C; // the speed
};
struct Shk44 {
    u8 m_00[0xC2];
    s8 m_C2; // a strong shake
    s8 m_C3; // a long one
};
// A player's racer as the pad's vibration reads it
struct Ply44 {
    u8 m_00[0x30];
    Bike44 *m_30;
    u8 m_34[0x155];
    s8 m_189; // racing
    u8 m_18A[0x6];
    Shk44 m_190;
};
int func_80030CF0(Bike44 *b);
void func_80069C28(int *st, int i, Ply44 *p);
// An entry of a group's list (a Ref44 and its next)
struct RefN44 {
    Ref44 m_r;
    u8 m_1C[4];
    struct RefN44 *m_20;
};
struct Area44 {
    u8 m_00[0xC];
    short m_0C;
    u8 m_0E[2];
    short m_10;
};
// A group of entries for a player
struct Grp44 {
    u8 m_00[4];
    int m_04; // the player
    u8 m_08[8];
    int m_10;
    u8 m_14[4];
    RefN44 *m_18;
    Area44 *m_1C;
};
struct RECT44 {
    short x, y, w, h;
};
extern u8 *D_800C8C70;  // the next free GPU packet
extern u32 *D_800CBDC0; // the ordering table
void func_8009574C(int h, RECT44 *r);
void func_8006B134(Grp44 *g);
// ui.h's ADD_PRIM_E: links packet p in at ordering table entry ot (lwl/swl on the links' 3
// bytes), as a statement expression (func_8006B134's link registers need it)
#define ADD_PRIM44_E(ot, p) \
    ({ \
        u32 _l, _p; \
        __asm__ volatile("lwl %0, 2(%2)\n\tsll %1, %3, 8\n\tswl %0, 2(%3)\n\tswl %1, 2(%2)" \
                         : "=&r"(_l), "=&r"(_p) \
                         : "r"(ot), "r"(p)); \
    })
}

extern "C" {
// A short vector (SVECTOR)
struct SVec44 {
    short x, y, z, pad;
};
// What a bike's owner turns (its m_330)
struct Turn44 {
    u8 m_00[0x94];
    SVec44 m_94;
};
// A bike's owner: its kind in bits 1-5 of the first word
struct BOwn44 {
    int m_00;
    u8 m_04[0x32C];
    Turn44 *m_330;
};
struct BLnk44;
// The bike as the lean pass reads it
struct Bk44 {
    u8 m_00[0x54];
    BOwn44 *m_54;
    u8 m_58[0x7C];
    int m_D4; // the lean, with its rate at 0xD8
    int m_D8;
    u8 m_DC[0x71];
    s8 m_14D; // set: skipped
    u8 m_14E[0xA];
    s8 m_158; // on the ground
    u8 m_159[0x5B];
    BLnk44 *m_1B4;
    u8 m_1B8[0xC0];
    int m_278; // its speed
    u8 m_27C[0x24];
    int m_2A0;
    u8 m_2A4[0x44];
    int m_2E8;
    u8 m_2EC[8];
    int m_2F4;
    u8 m_2F8[0x60];
    int m_358;
    u8 m_35C[0x94];
    int m_3F0; // its state
    int m_3F4, m_3F8;
    u8 m_3FC[0x24];
    int m_420;
    u8 m_424[0x10];
    int m_434;
    u8 m_438[0x1C];
    int m_454;
};
// The next bike in the ring
struct BLnk44 {
    u8 m_00[0x30];
    Bk44 *m_30;
};
int func_80063428(Bk44 *b);
void func_80063434(Bk44 *b, int v);
int func_8006343C(Bk44 *b);
void func_80063448(Bk44 *b, int v);
void func_800692EC(Bk44 *b);
}

#ifdef NON_MATCHING
// Registers (82 off; the chunk's -fmove-all-movables gives the original's constants hoisted out of
// the loop): the original clamps the turn into $v1 and copies it to $s0, keeps the speed in $a1 and
// the state in $a2 (ours one register lower, from the spilled constant's reload on), sums the
// first getter's value into $s0 and halves it in the next call's delay slot. The clamp through
// a temporary gives its copy but one instruction more elsewhere (144 off).
/* The lean pass over the ring of bikes from b: each one's lean rate from its speed, and its three
 * lean targets eased in a quarter of the way (set at once when m_358 is). */
void func_800692EC(Bk44 *b) {
    BOwn44 *first = b->m_54;

    do {
        if (!b->m_14D) {
            int r = (b->m_278 << 12) / 1638;
            int s5, s4, s3;

            b->m_D8 = r;
            b->m_D4 += r * b->m_454 / 4096;
            if (b->m_158) {
                int d = b->m_2E8 - b->m_2F4;
                int st;

                s5 = -(d * 600) >> 12;
                if (s5 < -50) {
                    s5 = -50;
                } else if (s5 > 40) {
                    s5 = 40;
                }
                s4 = (d << 12) >> 12;
                if (s4 < -227) {
                    s4 = -227;
                } else if (s4 > 341) {
                    s4 = 341;
                }
                s3 = (d * 2000) >> 12;
                if (s3 < -1000) {
                    s3 = -1000;
                } else if (s3 > 800) {
                    s3 = 800;
                }
                st = b->m_3F0;
                if (st != 3 && st != 7 && st != 8) {
                    int a;
                    int v;
                    int w;
                    SVec44 t;
                    SVec44 *pt;

                    if (st == 2) {
                        a = b->m_2A0 * 80;
                    } else {
                        a = b->m_2A0 * 40;
                    }
                    if (b->m_434 - b->m_278 < 0) {
                        a = -a;
                    }
                    v = a;
                    v /= 4;
                    {
                        int n = -v;
                        v = n < -0x1000 ? -0x1000 : n > 0x1000 ? 0x1000 : n;
                    }
                    if (st == 2) {
                        int f = 0x1000 - b->m_278 / 30;

                        if (f < 0) {
                            f = 0;
                        }
                        v = v * f / 4096;
                    }
                    v = (func_80063428(b) + v * 0xB33 / 4096);
                    v /= 2;
                    w = func_8006343C(b);
                    func_80063448(b, (v + w) / 2);
                    func_80063434(b, v);
                    w = w < -0xB33 ? -0xB33 : w > 0xB33 ? 0xB33 : w;
                    pt = &t;
                    t.x = 0;
                    pt->y = 0;
                    pt->z = (w << 12) / 25736;
                    do {
                        b->m_54->m_330->m_94 = t;
                    } while (0);
                }
            } else {
                s5 = 40;
                s4 = -227;
                s3 = -1000;
            }
            if (b->m_358) {
                b->m_3F4 = s5;
                b->m_3F8 = s4;
                b->m_420 = s3;
            } else {
                b->m_3F4 = (b->m_3F4 * 3 + s5) / 4;
                b->m_3F8 = (b->m_3F8 * 3 + s4) / 4;
                b->m_420 = (b->m_420 * 3 + s3) / 4;
            }
        }
        b = b->m_1B4->m_30;
    } while (((b->m_54->m_00 << 26) >> 27) == 2 && first != b->m_54);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_44", func_800692EC);
#endif

void func_8006973C(int a, short *v) {
    func_80097E4C(a, v[0], v[1], v[2]);
}

/* The motor set up from choice i of the parts: each gear's ratio (the gearbox's, final
 * drive's and wheel's factors multiplied, in 4096ths), the gear count, and its values scaled
 * by the engine's. */
void func_8006976C(Setup44 *s, int i, Motor *m) {
    int j = 0;
    u8 *c = (u8 *)s + (i * 11 + 8);

    if (s->m_00 > 0) {
        int *r = m->m_ratio;

        do {
            Parts44 *t = s->m_20;

            *r++ = func_80097A68(t->m_20[j][c[j]][0] * t->m_68[c[6]][0] * t->m_70[c[7]][0], 12,
                                 t->m_20[j][c[j]][1] * t->m_68[c[6]][1] * t->m_70[c[7]][1]);
            j++;
        } while (j < s->m_00);
    }
    {
        int v = m->m_54 * 736;
        int k;

        m->m_gears = s->m_00;
        m->m_40 = v;
        {
            int sc = s->m_20->m_D8[c[8]].a;

            m->m_40 = MULSHIFT(m->m_40, sc, 12);
        }
        {
            int sc = s->m_20->m_D8[c[8]].b;

            m->m_3C = MULSHIFT(m->m_34, sc, 12);
        }
        m->m_38 = v;
        {
            int sc = s->m_20->m_EC[c[8]].a;

            m->m_38 = MULSHIFT(m->m_38, sc, 12);
        }
        m->m_2C = v;
        {
            int sc = s->m_20->m_C4[c[8]].a;

            m->m_2C = MULSHIFT(m->m_2C, sc, 12);
        }
        {
            int sc = s->m_20->m_C4[c[8]].b;

            k = MULSHIFT(m->m_34, sc, 12);
        }
        m->m_26 = k;
        m->m_26 = (m->m_26 << 12) / m->m_34;
    }
    func_8002320C(m);
}

int *func_80069A28(int *p) {
    int i;

    D_800D11C8[0] = 0;
    for (i = 0; i < 2; i++) {
        D_800D11B8[i] = 1;
    }
    D_800D11B0[0] = 0;
    func_80069A88(p);
    return p;
}

void func_80069A88(int *p) {
    int i;

    for (i = 0; i < 2; i++) {
        D_800D11C0[i] = 0;
        p[i] = 0x4B;
        p[i + 2] = 6;
    }
}

void func_80069ACC(void) {
    int i;

    D_800D11B0[0] = 0;
    for (i = 0; i < 2; i++) {
        D_800D11B8[i] = 0;
        func_800B031C(i, 0);
    }
}

/* Each frame (a callback): each channel that's on gets its pattern's step from D_800B8788, or 0
 * while they're off; the step counts to 8. */
void func_80069B24(void) {
    int i;
    int on = D_800D11B0[0];

    for (i = 0; i < 2; i++) {
        if (on) {
            if (D_800D11B8[i]) {
                func_800B031C(i, D_800B8788[D_800D11C0[i]][D_800D11C8[0]] | (D_800D11A8[i] << 8));
            }
        } else if (D_800D11B8[i]) {
            func_800B031C(i, 0);
        }
    }
    D_800D11C8[0] = (D_800D11C8[0] + 1) & 7;
}

/* Player i's pad vibration picked each frame, while it's on: its pattern (D_800D11C0) and
 * strength (D_800D11A8) from the bike's speed, a jump, a landing and a crash; st holds two
 * counters per player (st[i] up to 75, st[2 + i]). */
#ifdef NON_MATCHING
// The original's tests and stores in order (125 off, 66 aligned): the original keeps the player's index times 4 in two saved registers ($s0 and a copy in $s3) and uses one or the other per access, and the second counters through their own base (st + 2); ours has one index and folds the base's 8 into each access.
void func_80069C28(int *st, int i, Ply44 *p) {
    int lvl = 0xFF;
    int any;
    Bike44 *b;

    if (!D_800D11B8[i]) {
        return;
    }
    any = 0;
    if (!p->m_189) {
        st[i] = 75;
        D_800D11C0[i] = 0;
        D_800D11A8[i] = 0;
    }
    if (p->m_189 && st[i] == 75) {
        any = 1;
        lvl = 0x6F;
        D_800D11C0[i] = 5;
        st[i] = 0;
    }
    b = p->m_30;
    if (func_80030CF0(b)) {
        if (b->m_10C > 0x5000) {
            D_800D11C0[i] = b->m_10C / 81920 + 1;
            D_800D11C0[i] = D_800D11C0[i] < 0 ? 0 : D_800D11C0[i] > 6 ? 6 : D_800D11C0[i];
            any = 1;
        } else {
            D_800D11C0[i] = 0;
            any = 0;
        }
    }
    if (b->m_5B && st[i] == 75) {
        any = 1;
        D_800D11C0[i] = 3;
        st[2 + i] = 2;
        D_800D11A8[i] = lvl;
    }
    if (st[2 + i] < 5 && st[i] == 75) {
        D_800D11A8[i] = lvl - st[2 + i] * 2;
        do {
            D_800D11C0[i] = 5;
        } while (0);
        // In a do too (the sweep's; 69 to 66 aligned)
        do {
            st[2 + i]++;
        } while (0);
        any = 1;
    }
    if (st[i] < 75) {
        Shk44 *q = &p->m_190;

        if (q->m_C3) {
            D_800D11C0[i] = 6;
            st[2 + i] = 3;
        } else if (st[2 + i] <= 0) {
            D_800D11C0[i] = 0;
        }
        D_800D11A8[i] = q->m_C2 ? 0x40 : 0x10;
        do {
            st[i]++;
        } while (0);
        any = 1;
        if (--D_800D11C0[i] <= 0) {
            D_800D11C0[i] = 0;
        }
        if (st[i] == 75) {
            st[2 + i] = 0;
        }
    }
    if (!any) {
        D_800D11C0[i] = 0;
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_44", func_80069C28);
#endif

Snd44 *func_80069F50(Snd44 *o) {
    o->m_vt = D_800C7724;
    func_80069F84(o);
    return o;
}

void func_80069F84(Snd44 *o) {
    o->m_type = 1;
    o->m_38 = 0xFFFF;
    o->m_3C = 0;
    o->m_40 = 8;
    o->m_42 = 0;
    o->m_44 = -1;
    o->m_28 = 0;
    o->m_2C = 0;
}

/* The sound's position on the screen, scaled when it's far. */
void func_80069FB8(Snd44 *o, Pos44 *x) {
    int a = o->m_10;
    int b = o->m_14;
    int sa = x->m_30;
    int sb = x->m_34;
    int ob = x->m_20;
    int oa = x->m_18;

    if ((u32)(a + 0x1FF) >= 0x3FF) {
        a = ((a >> 12) * sa) >> 12;
    }
    {
        int c; // the second in a variable of its own (scaled in place, b's copy is missing)

        if ((u32)(b + 0x1FF) >= 0x3FF) {
            c = ((b >> 12) * sb) >> 12;
        } else {
            c = b;
        }

        a += oa;
        c += ob;
        o->m_34 = a;
        o->m_36 = c;
    }
}

#ifdef NON_MATCHING
// Registers only (2 off): x's distance goes to $v1 where the original has $v0. The count's
// subtraction in do { } while (0) (from 5 off) gives the count more weight in global alloc
// (tools/regprio.py: 5 refs, ahead of the shift's 8 over 13), so it takes $v1 before the shift
// takes $a3; but local alloc still won't give x's distance and the 30 one register, though their
// lives don't overlap in the lreg dump. y's distance taken before its test (the permuter's).
// Not it: the count in sx itself, 30 in a local, an unsigned count, block-scoped counts, a
// register variable in $v1 (37 off), x's distance before its test (15-25), GTE_LZC as separate
// mtc2 and mfc2 statements, the count's asm with a memory clobber (all 2 with the do).
/* A move from the position to (x, y) set up over d frames from frame t: both ends shifted left
 * as far as the larger distance's leading zeros allow (GTE_LZC). */
void func_8006A028(Snd44 *o, int x, int y, int t, short d) {
    int sx = 0;
    int sy = 0;
    int ox = o->m_10;
    int oy = o->m_14;
    int lz;
    int dy;
    int s;

    o->m_28 = D_800D60EC + t;
    o->m_2C = o->m_28 + d;
    if (x != ox) {
        GTE_LZC(lz, x - ox);
        do {
            sx = 30 - lz;
        } while (0);
    }
    dy = y - oy;
    if (y != oy) {
        GTE_LZC(lz, dy);
        sy = 30 - lz;
    }
    s = sy;
    if (s < sx) {
        s = sx;
    }
    o->m_18 = ox << s;
    o->m_1C = oy << s;
    o->m_20 = x << s;
    o->m_24 = y << s;
    o->m_30 = s;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_44", func_8006A028);
#endif

void func_8006A0D0(void) {
}

/* The move set up by func_8006A028 at frame now: the position between its ends, or the end
 * once it's past (the move then over). */
void func_8006A0D8(Snd44 *o, int now) {
    int last = o->m_2C;
    int first = o->m_28;
    int s = o->m_30;
    int x0 = o->m_18;
    int x1 = o->m_20;
    int y0 = o->m_1C;
    int y1 = o->m_24;
    int f;

    if (first < last && now >= first) {
        if (last < now) {
            o->m_10 = x1 >> s;
            o->m_14 = y1 >> s;
            o->m_28 = 0;
            o->m_2C = 0;
            return;
        }
        f = ((now - first) << 16) / (last - first);
        o->m_10 = (x0 >> s) + MULSHIFT(x1 - x0, f, s + 16);
        o->m_14 = (y0 >> s) + MULSHIFT(y1 - y0, f, s + 16);
    }
}

// A virtual function: its argument passed on to the vtable's entry 7 untouched
int func_8006A1B4(Snd44 *o, int a) {
    if (o->m_44 & D_800CAE80->m_04) {
        o->m_38 &= 0xFFFFFF;
        ((void (*)(void *, int))o->m_vt[7].m_func)((char *)o + o->m_vt[7].m_delta, a);
        return 1;
    }
    return 0;
}

void func_8006A224(Snd44 *o) {
    VCALLV(o, 1);
}

SndA44 *func_8006A258(SndA44 *o) {
    func_80069F50(&o->m_base);
    o->m_base.m_vt = D_800C76DC;
    func_8006A294(o);
    return o;
}

void func_8006A294(SndA44 *o) {
    func_80069F84(&o->m_base);
    o->m_base.m_type = 1;
    o->m_4A = 0x12;
    o->m_4C = 0;
    o->m_48 = -1;
}

/* A text sound drawn: its colour and its mode set when they changed, then its text with the
 * font picked by the value at 0x4A; 0 without a font. */
int func_8006A2D4(SndA44 *o, int a, short *h) {
    int r = 0;
    int font = D_800CC030[o->m_4A];

    if (font) {
        r = 1;
        if (func_8006A1B4(&o->m_base, a)) {
            D_800C89D0 = o->m_base.m_3C;
            if (o->m_base.m_38 != D_800C89D8) {
                D_800C89D8 = o->m_base.m_38;
                func_80080F8C();
            }
            if (D_800C89D4 != (u16)o->m_base.m_40 || D_800C89D5 != (u16)o->m_base.m_42) {
                D_800C89D4 = o->m_base.m_40;
                D_800C89D5 = o->m_base.m_42;
                func_80080F8C();
            }
            func_80080040(font, (char *)o->m_4C, o->m_base.m_34, o->m_base.m_36, h);
        }
    }
    return r;
}

void func_8006A3E4(Snd44 *o, int a) {
    VCALL2(o, 8, a, 0);
}

void func_8006A420(SndA44 *o) {
    func_8006A6B0((Texts44 *)&D_800CB480, o->m_48);
    o->m_4C = 0;
    o->m_48 = -1;
}

Four44 *func_8006A460(Four44 *t) {
    t->m_04 = 0;
    t->m_08 = 0;
    t->m_0C = 0;
    func_8006A4D8(t);
    return t;
}

void func_8006A494(Four44 *t, int flags) {
    func_8006A4D8(t);
    if (flags & 1) {
        __builtin_delete(t);
    }
}

void func_8006A4D8(Four44 *t) {
    t->m_00 = 0;
    t->m_02 = 0;
    if (t->m_04) {
        __builtin_vec_delete(t->m_04);
        t->m_04 = 0;
    }
    if (t->m_08) {
        __builtin_vec_delete(t->m_08);
        t->m_08 = 0;
    }
    t->m_0C = 0;
}

void func_8006A534(Four44 *t, int n, short m) {
    SndA44 *a;
    SndA44 *q;
    int i;
    short k = n;

    t->m_00 = n;
    t->m_02 = m;
    a = (SndA44 *)__builtin_vec_new(k * sizeof(SndA44));
    q = a;
    i = k - 1;
    if (i >= 0) {
        do {
            func_8006A258(q);
            q++;
        } while (--i != -1);
    }
    t->m_04 = a;
    t->m_0C = t->m_08 = __builtin_vec_new(t->m_02);
}

/* A text kept for the first sound whose virtual function 6 returns 0: copied into the buffer's
 * free space when it fits; the sound's index, or -1. */
int func_8006A5D0(Texts44 *o, char *t, int len) {
    int r = -1;

    if (t && o->m_08) {
        r = func_8006B9F8(o->m_04, o->m_00);
        if (len == -1) {
            len = strlen(t);
        }
        if (r != -1 && len < (int)(o->m_08 + o->m_02 - o->m_0C)) {
            ((SndA44 *)((r * 5 << 4) + (u8 *)o->m_04))->m_4C = (int)o->m_0C;
            strcpy(o->m_0C, t);
            o->m_0C += len + 1;
        }
    }
    return r;
}

/* A sound's text taken out of the buffer: the texts after it moved down over it and their
 * sounds' pointers moved with them. */
void func_8006A6B0(Texts44 *o, int k) {
    if (k >= 0 && k < o->m_00) {
        SndA44 *s = &o->m_04[k];
        int n = 0;

        if (s->m_4C) {
            int i;
            SndA44 *e;
            char *d, *f;

            n = strlen((char *)s->m_4C) + 1;
            for (i = 0, e = o->m_04; i < o->m_00; i++, e++) {
                if (i != k && (u32)s->m_4C < (u32)e->m_4C) {
                    e->m_4C -= n;
                }
            }
            for (d = (char *)s->m_4C, f = d + n; d < o->m_0C; d++, f++) {
                *d = *f;
            }
        }
        s->m_4C = 0;
        s->m_48 = -1;
        o->m_0C -= n;
    }
}

SndB44 *func_8006A7D8(SndB44 *o) {
    func_80069F50(&o->m_base);
    o->m_base.m_vt = D_800C769C;
    func_8006A814(o);
    return o;
}

void func_8006A814(SndB44 *o) {
    func_80069F84(&o->m_base);
    o->m_base.m_type = 2;
    o->m_48 = -1;
}

int func_8006A848(SndB44 *o, int a) {
    int r = 0;

    if (func_8006A1B4(&o->m_base, a)) {
        D_800C885C = o->m_base.m_40;
        D_800C885D = o->m_base.m_42;
        D_800C8860 = o->m_base.m_38;
        r = func_80077BE4(D_800CC030[o->m_48], o->m_base.m_3C, o->m_base.m_34, o->m_base.m_36);
        if (!r) {
            VCALLV(&o->m_base, 5);
        }
    }
    return r;
}

Three44 *func_8006A8FC(Three44 *p) {
    p->m_00 = 0;
    p->m_04 = 0;
    p->m_08 = -1;
    return p;
}

void func_8006A914(Cnt44 *c, int n) {
    if (n > 0) {
        if (n > 16) {
            n = 16;
        }
        c->m_items = (Snd44 **)__builtin_vec_new(n * 4);
        c->m_n = n;
        memset(c->m_items, 0, n * 4);
        func_8006ACB0(c);
        c->m_08 = func_8006AD00(c);
    }
}

/* s put in the first free place, with its kind and id; its index, or -1. */
int func_8006A994(Cnt44 *c, int a, Snd44 *s, short b) {
    int r = -1;

    if (c->m_08 != -1 && s) {
        r = c->m_08;
        c->m_items[r] = s;
        s->m_08 = D_800D60EC;
        s->m_02 = a;
        s->m_03 = b;
        VCALLV(s, 4);
        c->m_08 = func_8006AD00(c);
    }
    return r;
}

/* A text shown as a sound: its text kept in D_800CB480's buffer, the sound added to the list,
 * given its position and colour; 0 when either is full. */
SndA44 *func_8006AA30(Cnt44 *c, int a, char *t, int x, int y, int col, short h) {
    SndA44 *s = 0;
    int r = -1;

    if (t) {
        int k = func_8006A5D0((Texts44 *)&D_800CB480, t, -1);

        if (k != -1) {
            s = (SndA44 *)((k * 5 << 4) + (u8 *)D_800CB484);
            r = func_8006A994(c, a, &s->m_base, h);
            if (r != -1) {
                s->m_base.m_10 = x;
                s->m_base.m_14 = y;
                s->m_base.m_38 = col;
                s->m_base.m_04 = -1;
                s->m_48 = k;
            } else {
                func_8006A6B0((Texts44 *)&D_800CB480, k);
            }
        }
    }
    if (r == -1) {
        s = 0;
    }
    return s;
}

/* The sound at i stopped and its place freed. */
void func_8006AB3C(Cnt44 *c, int i) {
    if (i >= 0 && i < c->m_n) {
        Snd44 *s = c->m_items[i];

        if (s) {
            VCALLV(s, 5);
        }
        c->m_items[i] = 0;
        c->m_08 = i;
    }
}

/* The sounds with this id. */
void func_8006ABD4(Cnt44 *c, int id) {
    int i = c->m_n - 1;
    Snd44 **p = &c->m_items[i];

    if (i > 0) {
        do {
            if (*p && (*p)->m_03 == id) {
                func_8006AB3C(c, i);
            }
            p--;
        } while (--i >= 0);
    }
}

/* A sound with this id in the list. */
int func_8006AC5C(Cnt44 *c, int id) {
    int i = c->m_n - 1;
    Snd44 **p = &c->m_items[i];

    if (i > 0) {
        do {
            if (*p && (*p)->m_03 == id) {
                return 1;
            }
            p--;
        } while (--i >= 0);
    }
    return 0;
}

/* Every item, from the last; none when there's only one (i > 0 is tested
 * before a loop that runs down to 0). */
void func_8006ACB0(Cnt44 *c) {
    int i = c->m_n - 1;

    if (i > 0) {
        do {
            func_8006AB3C(c, i);
        } while (--i >= 0);
    }
}

/* The first free place in the list, or -1. */
int func_8006AD00(Cnt44 *c) {
    int r = -1;

    if (c->m_items) {
        int n = c->m_n;
        int i = 0;
        Snd44 **p = c->m_items;

        if (n > 0) {
            if (!*p++) {
                r = 0;
                goto done;
            }
            do {
                if (--n == 0) {
                    goto done;
                }
                i++;
            } while (*p++);
            r = i;
        }
    }
done:
    return r;
}

/* Each sound from the last: removed when forced, or when its time is up (-1 always, 0
 * never), else its virtual function 2 called with the time. */
void func_8006AD60(Cnt44 *c, int force) {
    if (c->m_items) {
        int now = D_800D60EC;
        int i = c->m_n - 1;
        Snd44 **p = &c->m_items[i];

        do {
            Snd44 *o = *p;

            if (o) {
                int t = o->m_04;

                if (force || (t != 0 && (t == -1 || o->m_08 + t < now))) {
                    func_8006AB3C(c, i);
                } else {
                    ((void (*)(void *, int))o->m_vt[2].m_func)((char *)o + o->m_vt[2].m_delta, now);
                }
            }
            p--;
        } while (--i >= 0);
    }
}

/* The list's sounds of a player shown: the GTE's matrix set once, each drawn (its virtual
 * function 3) with that player's view, or D_800C8D90 for the camera's own. */
void func_8006AE54(Cnt44 *c, int id) {
    int cam = D_800C886C->m_64;
    int set = 0;

    if (c->m_items) {
        Snd44 **p = c->m_items;
        int n = c->m_n - 1;

        do {
            Snd44 *o = *p;

            if (o && o->m_vt[6].m_func((char *)o + o->m_vt[6].m_delta) && (s8)o->m_02 == id) {
                void *v;

                if (!set) {
                    func_80079AE4(0, 0x80000);
                    set = 1;
                }
                if (cam != id) {
                    VtEntry *e = &D_800C886C->m_68[14];

                    v = ((void *(*)(void *, int))e->m_func)((char *)D_800C886C + e->m_delta, id);
                } else {
                    v = D_800C8D90;
                }
                ((int (*)(void *, void *))o->m_vt[3].m_func)((char *)o + o->m_vt[3].m_delta, v);
            }
            p++;
        } while (--n);
    }
}

Nine44 *func_8006AF80(Nine44 *p) {
    p->m_00 = 0;
    p->m_04 = 0;
    p->m_14 = -1;
    p->m_1C = 0;
    p->m_20 = 0;
    p->m_18 = 0;
    return p;
}

void func_8006AFA4(Ref44 *r, int a) {
    VCALL2(r->m_00, 8, a, (int)r->m_0C);
}

Arr44 *func_8006AFEC(Arr44 *p) {
    p->m_04 = -1;
    p->m_08 = 0;
    p->m_14 = 0;
    p->m_00 = 0;
    p->m_18 = 0;
    p->m_1C = 0;
    p->m_10 = 0;
    p->m_0C = 0;
    return p;
}

void func_8006B018(Arr44 *p, int flags) {
    func_8006B05C(p);
    if (flags & 1) {
        __builtin_delete(p);
    }
}

void func_8006B05C(Arr44 *p) {
    if (p->m_14) {
        __builtin_vec_delete(p->m_14);
        p->m_14 = 0;
    }
}

void func_8006B098(Arr44 *p, int n) {
    Nine44 *a;
    Nine44 *q;
    int i;

    if (n > 16) {
        n = 16;
    }
    p->m_00 = n;
    a = (Nine44 *)__builtin_vec_new(n * sizeof(Nine44));
    q = a;
    i = n - 1;
    if (i >= 0) {
        do {
            func_8006AF80(q);
            q++;
        } while (--i != -1);
    }
    p->m_14 = a;
}

void func_8006B128(Two44 *p, int a) {
    p->m_04 = a;
    p->m_10 = 0;
}

/* A group's frame: its player's view looked up once, each of its entries drawn with it (an
 * entry of kind 2 only when its sound's mask is on), then a dark box over the view's area
 * (gouraud, semi-transparent) and its mode. */
void func_8006B134(Grp44 *g) {
    RefN44 *e = g->m_18;

    if (e) {
        VtEntry *v = &D_800C886C->m_68[14];
        int h = ((int (*)(void *, int))v->m_func)((char *)D_800C886C + v->m_delta, g->m_04);
        RECT44 r;
        u32 *p;
        u32 grey;
        u32 *q;

        if (!g->m_10) {
            g->m_10 = h;
        }
        do {
            int k = e->m_r.m_04;

            if (k) {
                if (k != 2 || (e->m_r.m_00->m_44 & D_800CAE80->m_04)) {
                    func_8006AFA4(&e->m_r, h);
                }
            }
            e = e->m_20;
        } while (e);
        func_8009574C(h, &r);
        r.h += r.y;
        r.w = g->m_1C->m_0C + g->m_1C->m_10;
        p = (u32 *)D_800C8C70;
        grey = 0x808080; // in a variable: loaded before the code word
        p[0] = 0x08000000;
        p[1] = 0x3A808080;
        p[3] = 0;
        p[5] = grey;
        p[7] = 0;
        p[2] = (u16)r.x | (r.y << 16);
        p[4] = (u16)r.w | (r.y << 16);
        p[6] = (u16)r.x | (r.h << 16);
        p[8] = (u16)r.w | (r.h << 16);
        ADD_PRIM44_E(D_800CBDC0 + 1, D_800C8C70);
        // The mode packet through a pointer of its own, copied from the reloaded global
        q = (u32 *)D_800C8C70;
        q[9] = 0x01000000;
        q += 9;
        q[1] = 0xE1000240;
        D_800C8C70 = (u8 *)q;
        ADD_PRIM44_E(D_800CBDC0 + 1, q);
        // In a do { } while (0): the pointer then takes $v0 (19 off without)
        do {
            q += 2;
        } while (0);
        D_800C8C70 = (u8 *)q;
    }
}

void func_8006B330(void *x, Ref44 *r, int a) {
    VCALL1(r->m_00, 2, a);
    if (r->m_00->m_2C == r->m_00->m_28) {
        r->m_00->m_08 = a;
        r->m_00->m_04 = r->m_18;
        r->m_04 = 2;
    }
}
