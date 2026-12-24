#include "common.h"
#include "psyq.h"
#include "langimg/spadstack.h"

/* The game's code built with GCC 2.91.66: more of the race
 * (docs/matching/issue-36-langimg-chunk35.md). */

extern "C" {
struct Vec35 {
    int x, y, z;
};
struct Body35 {
    u8 m_00[8];
    Vec35 m_08;
    u8 m_14[0x20];
    MATRIX *m_34; // its matrix
    u8 m_38[0x20];
    s8 m_58;
    s8 m_59;
    u8 m_5A[0xA];
    Vec35 m_64; // its position
    u8 m_70[8];
    Vec35 m_78; // last frame's
    u8 m_84[0x18];
    Vec35 m_9C;
    Vec35 m_A8;
    u8 m_B4[0x30];
    int m_E4;
    u8 m_E8[0x24];
    int m_10C; // the lap's length
    int m_110; // the engine's revs
    int m_114; // last frame's
    u8 m_118[4];
    Vec35 m_11C; // its velocity
    u8 m_128[0x10];
    Vec35 m_138;
    u8 m_144[6];
    s8 m_14A;
    s8 m_14B;
    u8 m_14C[0xC];
    s8 m_158;
    u8 m_159[0x5B];
    struct Bike35 *m_1B4;
    u8 m_1B8[0x373];
    u8 m_52B;
};
// A bike, 0x568 bytes (chunk_36's Bike36)
struct Bike35 {
    union {
        u32 m_00;
        u8 m_00b[4]; // 1: its state
        struct {
            unsigned m_b0 : 1;
            int m_kind : 5;
            unsigned m_in : 1; // in the race
        } m_f;
    };
    u32 m_04; // its time
    u8 m_08[4];
    short m_0C;
    short m_0E;
    u8 m_10[0xC];
    int m_1C;         // how far past the line
    short m_20, m_22; // its section and point
    short m_24, m_26; // last frame's
    u8 m_28[8];
    Body35 *m_30;
    int m_34;
    u8 m_38[4];
    short m_3C, m_3E;
    s8 m_40; // its lap, or -1
    s8 m_41; // its place
    s8 m_42; // the next gate
    s8 m_43;
    u8 m_44[0x141];
    s8 m_185;
    u8 m_186[2];
    s8 m_188;
    s8 m_189;
    s8 m_18A;
    u8 m_18B[0x19B];
    s8 m_326;
    s8 m_327;
    u8 m_328[0xAA];
    short m_3D2;
    u8 m_3D4[9];
    s8 m_3DD;
    u8 m_3DE[0x15A];
    int m_538; // its smoke
    int m_53C;
    u8 m_540[0x28];
};
// A bike's times (32 bytes)
struct Times35 {
    u32 m_t[8];
};
struct Hold35 {
    u8 m_00[0x4D8];
    int m_4D8;
    int m_4DC;
    u8 m_4E0[4];
    int m_4E4;
    u8 m_4E8[0x44];
    int m_52C;
};
// A gate: a point of a section (4 bytes)
struct Gate35 {
    short m_00; // the point
    short m_02; // the section
};
// The track (chunk_48's)
struct Track35 {
    u8 m_00[0xC4];
    s8 m_C4[8][4]; // per gate
    Gate35 m_E4[9];
    s8 m_108; // the last gate
    u8 m_109;
    s8 m_10A;
};
// The run (chunk_36's Run36)
struct Run35 {
    u32 m_00;
    union {
        int m_04; // the laps
        s8 m_04b;
    };
    u8 m_08[8];
    Hold35 *m_10;
    u8 m_14[0x18];
    int m_2C[5]; // the bikes by place
    int m_40[5]; // the places
    Times35 m_54[5];
    u8 m_F4[0xB4];
    struct Pair35 {
        int m_00; // the time at a gate
        int m_04; // the lap
    } m_1A8[5][8];
    Bike35 m_2E8[5];
    int m_1DF0;
    int m_1DF4;
    u8 m_1DF8[0xC];
    int m_1E04;
    int m_1E08;
    u8 m_1E0C[8];
    int m_1E14[2];
    int m_1E1C[2];
    s8 m_1E24;
    s8 m_1E25;
    u8 m_1E26[5];
    s8 m_1E2B;
    u8 m_1E2C[0xE];
    short m_1E3A;
    void *m_1E3C;
    struct Track35 m_1E40;
};
// A sequence (chunk_04's Seq): its state's two bits at 0x18
struct Seq35 {
    u8 m_00[0x14];
    int m_14;
    int m_state : 2;
};
// The race's current step
struct Cur35 {
    unsigned m_lo : 21;
    unsigned m_15 : 2;
    unsigned m_17 : 2;
    unsigned m_19 : 2;
    int m_idx : 5; // -1: none
    Seq35 *m_04[11];
};
struct Obj35 {
    u8 m_00[0x20];
    MATRIX m_20;
    u8 m_40[0xAC];
    Vec35 m_EC;
    Vec35 m_F8;
    u8 m_104[0x18];
    Vec35 m_11C;
};
// A line of text (chunk_57's)
struct Text35 {
    u8 m_00[0x1C];
    unsigned m_kind : 6;
    unsigned m_time : 16;
    unsigned m_1D : 5;
};
// The race (chunk_36's Own36)
struct Named35;
struct Own35 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[0x50];
    void *m_6C;
    u8 m_70[0x2C];
    u8 m_9C[0x1C];
    Named35 *m_B8;
    u8 m_BC[0x248];
    int m_304;
    void *m_308;
    u8 m_30C[0x54];
    struct Gap35 {
        s8 m_00; // the racer behind
        s8 m_01; // the racer ahead
        s8 m_02; // their places
        s8 m_03;
        u32 m_04; // their times at the gate
        u32 m_08;
    } m_360[2]; // each player's last gap
    Run35 *m_378;
    u8 m_37C[0x68];
    u8 *m_3E4;
    u8 m_3E8[4];
    struct Cam35 *m_3EC;
    u8 m_3F0[4];
    struct Group35 *m_3F4;
    u8 m_3F8[0x40];
    u8 m_438;
    u8 m_439[3];
    Obj35 *m_43C[2];
    u8 m_444[0x1C];
    int *m_460;
    u8 m_464[4];
    int m_468;
    u8 m_46C[4];
    s8 m_470[2];
    u8 m_472[0x1E];
    int m_490;
    void *m_494;
    Cur35 *m_498;
    u8 m_49C[0x7D0];
    void *m_C6C;
};
// A camera: the bike it follows at 0x74
struct Cam35 {
    u8 m_00[0x34];
    int m_34;
    u8 m_38[0x3C];
    Bike35 *m_74;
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

extern int D_800CAE90, D_800CB0A0; // tables, each addressed as one la
void func_8005108C(Bike35 *b, int a);
// The race's settings (chunk_51's)
struct Set35 {
    u8 m_00[0x58];
    int m_58; // the players' mode
};
extern int D_800CBC94[];
extern int D_800CBC94_s asm("D_800CBC94");
Set35 *func_80078FC4(int *list, int s);
Vec35 *func_80098768(MATRIX *m, Vec35 *v, Vec35 *out);
Vec35 *func_800997D0(Vec35 *v, Vec35 *a);
Vec35 *func_800998D0(Vec35 *d, Vec35 *a, Vec35 *b);
int func_8009923C(Vec35 *v);
void func_8006F968(int i, Vec35 *pos, Vec35 *a, Vec35 *b, Vec35 *c);
void func_8006DFD8(int i, Obj35 *o);
void func_8006F88C(int i, Bike35 *b, int d);
void func_80057D14(Own35 *o, int all);
void func_80019DC0(void *set, int mode);
int func_80019578(Seq35 *s, int a, int back, int c);
void func_8006FF44(void *a);
void func_8006FF0C(void *a);
void func_8006F7A0(void *a);
extern int D_800CB3C4;
extern int D_800D5F38;
extern void *D_800C89FC;
extern char D_800C68AC[];
void func_80083380(void *h, int who, u32 dt, int place);
void func_80057814(Own35 *o, int k, Bike35 *b, int g, int f);
extern char D_800C68FC[];
void func_8004FFE4(Run35 *r, int a);
void func_8006BFEC(void *c, int a, int b);
void func_80042FF0(Named35 *o, char *name, int x, int y, int e, int force, int g);
void func_800591D4(Own35 *o);
int func_80058FCC(Own35 *o);
void func_80058070(Own35 *o);
void func_800574EC(Own35 *o, int k, Bike35 *b);
extern int D_800D5FD4;
void func_8005BDE4(Own35 *o);
void func_8005BEC4(Own35 *o);
void func_800634BC(Body35 *m, void *a);
void func_80051AB0(void *s, int a, int b, int c, int d, int e);
void func_80051AE0(void *s, Own35 *o, int a);
void func_800A5DBC(char *buf, int t, int f);
void func_80054744(Own35 *o, void *s, int t, int i, int a, int c, int d);
void func_800627B8(Bike35 *b);
int func_8001B76C(Cam35 *c);
int func_80062CF4(Bike35 *a, Bike35 *b, Cam35 *c, int n);
void func_800627C0(Bike35 *b, int i);
void func_800736BC(Group35 *g, Bike35 *b);
int func_800627D8(Bike35 *b);
int func_800627E4(Bike35 *b);
void func_80062828(Bike35 *b, Vec35 *p, Vec35 *v, Body35 *m);
void func_80068900(Body35 *m, Cam35 *c);
void func_80063A68(Body35 *m, Own35 *o);
void func_8007356C(Group35 *g, Body35 *m, Cam35 *c);
void func_800681A4(Body35 *m, Bike35 *b, Own35 *o, Hold35 *h, Cam35 *c);
void func_800653F4(Body35 *m, int a, Cam35 *c);
void func_80065954(Body35 *m, Own35 *o);
void func_80068B60(Body35 *m, void *a, Own35 *o);
void func_800663AC(Body35 *m, Own35 *o);
void func_800692EC(Body35 *m);
void func_800678C8(Body35 *m, Cam35 *c);
void func_800297B4(Model35 *a, Model35 *b, int f);

int func_80057B18(Own35 *o);
void func_80057CF4(void *a);
int func_80057FC4(Vec35 *a, Vec35 *b);
void func_80058364(void *x, Bike35 *a, Bike35 *b, int d);
}

// The run's bike k, or 0
static inline Bike35 *Bike35At(Run35 *r, int k) {
    Bike35 *b = 0;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    return b;
}

static inline void VecCopyL35(Vec35 *d, Vec35 *s) {
    int x = s->x;
    int y = s->y;
    int z = s->z;

    d->x = x;
    d->y = y;
    d->z = z;
}

// A bike back at the start, with racer n's times cleared
static inline void Restart35(Own35 *o, Bike35 *b, Track35 *t, int n) {
    int j;

    func_8005108C(b, 2);
    b->m_42 = 1;
    if (t->m_108 <= 0) {
        b->m_42 = 0;
    }
    b->m_40 = 0;
    b->m_04 = 0;
    for (j = 0; j < 8; j++) {
        u32 *tt = o->m_378->m_54[n].m_t;

        tt[j] = -1;
    }
    for (j = 0; j < 8; j++) {
        struct Run35::Pair35 *row = o->m_378->m_1A8[n];

        row[j].m_00 = -1;
        row[j].m_04 = 0;
    }
}

#define IABS35(x) (((x) ^ ((x) >> 31)) - ((x) >> 31))

#ifdef NON_MATCHING
// 4 off (2 aligned): in the restart's second loop the original adds the race's pointer to the
// row's offset (j * 8) and then the row's base (0x1E8 / 0x1A8); GCC adds the base first. The
// -1 test kept in an if of its own (GCC folds tm > 0 && tm != -1 to the first test).
void func_800574EC(Own35 *o, int k, Bike35 *b) {
    Track35 *t = &o->m_378->m_1E40;

    if (o->m_378->m_00 == 2) {
        Bike35 *c;

        func_8005BDE4(o);
        func_8005BEC4(o);
        func_8006FF44(&D_800CAE90);
        func_8006FF0C(&D_800CB0A0);
        c = Bike35At(o->m_378, o->m_378->m_1E2B);
        b->m_3C = 0;
        b->m_3E = 0;
        c->m_3C = 0;
        c->m_3E = 0;
        Restart35(o, c, t, 1);
        c->m_22 = o->m_378->m_1E40.m_E4[0].m_00;
        c->m_20 = o->m_378->m_1E40.m_E4[0].m_02;
        c->m_327 = -1;
        VecCopyL35(&c->m_30->m_64, &b->m_30->m_64);
        VecCopyL35(&c->m_30->m_78, &c->m_30->m_64);
        func_800634BC(c->m_30, o->m_C6C);
        func_80051AB0(o->m_494, 0, 0, 5000, 0, 0);
        func_80051AB0(o->m_494, 1, 1, -1, 0, 0);
        func_80051AE0(o->m_494, o, 0);
    }
    if (D_800D5FD4 & 0x10) {
        int lap = b->m_40;

        if (lap == 1) {
            int tm = o->m_378->m_54[k].m_t[0];

            if (tm > 0) {
                if (tm != -1) {
                    char buf[16];

                    func_800A5DBC(buf, tm, 0);
                    func_80054744(o, buf, 12000, b->m_43, lap, 0xFFFF, -1);
                }
            }
        }
    }
    Restart35(o, b, t, 0);
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_35", func_800574EC);
#endif

#ifdef NON_MATCHING
// Registers: the original keeps the racer at the other end of the gap in $a3 (where it also compares with -1) and the lap in $t2; GCC swaps them, and loads the hook before the place it passes (63 off).
void func_80057814(Own35 *o, int k, Bike35 *b, int g, int f) {
    struct Own35::Gap35 *gp;
    struct Run35::Pair35 *e = &o->m_378->m_1A8[k][g];
    u32 now = b->m_04;
    int lap, who, other;
    u32 dt;

    e->m_00 = now;
    lap = b->m_40;
    e->m_04 = lap;
    if (f) {
        other = -1;
        who = b->m_43;
        gp = 0;
        if (who != -1) {
            if (o->m_378->m_40[k] > 0) {
                int j = o->m_378->m_2C[o->m_378->m_40[k] - 1];
                struct Run35::Pair35 *q = &o->m_378->m_1A8[j][g];
                u32 t = q->m_00;

                if (t != (u32)-1 && q->m_04 == lap) {
                    other = j;
                    gp = &o->m_360[who];
                    gp->m_00 = other;
                    {
                        int p2 = o->m_378->m_40[gp->m_00];

                        gp->m_02 = p2;
                    }
                    gp->m_04 = q->m_00;
                    gp->m_01 = k;
                    {
                        int p3 = o->m_378->m_40[gp->m_01];

                        gp->m_03 = p3;
                    }
                    dt = t - now;
                    gp->m_08 = e->m_00;
                }
            }
        } else if (o->m_378->m_40[k] > 0) {
            int j = o->m_378->m_2C[o->m_378->m_40[k] - 1];
            int w = Bike35At(o->m_378, j)->m_43;

            if (w != -1) {
                struct Run35::Pair35 *q = &o->m_378->m_1A8[j][g];
                u32 t = q->m_00;

                if (t != (u32)-1 && q->m_04 == lap) {
                    who = w;
                    gp = &o->m_360[who];
                    gp->m_00 = j;
                    {
                        int p2 = o->m_378->m_40[gp->m_00];

                        gp->m_02 = p2;
                    }
                    other = k;
                    gp->m_04 = q->m_00;
                    do {
                        gp->m_01 = other;
                    } while (0);
                    {
                        int p3 = o->m_378->m_40[gp->m_01];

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
            {
                Run35 *r = o->m_378;

                if (!o->m_304) {
                    int p = r->m_40[other];

                    if (D_800C89FC) {
                        func_80083380(D_800C89FC, who, dt, p + '1');
                    }
                } else {
                    int x = 0;

                    if ((u32)(r->m_10->m_52C - 1) < 3 && D_800D5F38 != 14) {
                        x = D_800D5F38 != 15;
                    }
                    func_80042FF0(o->m_B8, D_800C68AC, 5000, 1, (int)gp, 0, x);
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_35", func_80057814);
#endif

// A gate's time cleared, through its address
static inline void PairClear35(Run35::Pair35 *p) {
    p->m_00 = -1;
    p->m_04 = 0;
}

int func_80057B18(Own35 *o) {
    int i, j;
    Bike35 *b = o->m_378->m_2E8;

    for (i = 0; i < 5; b++, i++) {
        if ((b->m_00 >> 6) & 1) {
            func_8005108C(b, 2);
            b->m_04 = 0;
            b->m_40 = -1;
            if (o->m_378->m_10->m_4E4 || (o->m_378->m_00 & 0x3C)) {
                b->m_40 = 0;
            }
            for (j = 0; j < 8; j++) {
                o->m_378->m_54[i].m_t[j] = -1;
            }
            for (j = 0; j < 8; j++) {
                PairClear35(&o->m_378->m_1A8[i][j]);
            }
        }
    }
    func_80019DC0(o->m_6C, 5);
    func_80019DC0(o->m_6C, 6);
    func_80019DC0(o->m_6C, 7);
    if (o->m_498->m_04[9]) {
        func_80019578(o->m_498->m_04[9], 1, 0, -1);
    }
    o->m_378->m_1E3A = 1;
    o->m_498->m_17 = 1;
    if (o->m_378->m_00 & 0x102) {
        func_8006FF44(&D_800CAE90);
        func_8006FF0C(&D_800CB0A0);
    }
    return 1;
}

void func_80057CF4(void *a) {
    func_8006F7A0(a);
}

static inline void SetVec35(Vec35 *v, int x, int y, int z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// A unit vector turned by the matrix and moved by its translation
static inline void Axis35(MATRIX *m, Vec35 *tr, Vec35 *u, Vec35 *w, Vec35 *out) {
    func_80098768(m, u, w);
    func_800997D0(w, tr);
    VecCopyL35(out, w);
}

// The matrix's translation through a pointer local declared in a block around the two axes:
// the original spills it to a slot of its own after the matrix's and the first vector's (as
// (Vec35 *)m.t GCC kept it as the matrix plus 0x14; declared at the loop's top, its slot came
// first).
void func_80057D14(Own35 *o, int all) {
    int n = 1;
    int i;

    if ((u32)(func_80078FC4(&D_800CBC94_s, o->m_18)->m_58 - 2) < 2) {
        n = 2;
    }
    for (i = 0; i < n; i++) {
        Obj35 *ob = o->m_43C[i];
        Vec35 pos, a, b, c;
        MATRIX m;
        Vec35 w, u, t;

        if (!ob) {
            continue;
        }
        m = ob->m_20;
        VecCopyL35(&pos, &ob->m_F8);
        VecCopyL35(&a, &ob->m_EC);
        SetVec35(&u, 0, 0, 0x1000);
        {
            Vec35 *tr = (Vec35 *)m.t;

            Axis35(&m, tr, &u, &w, &b);
            SetVec35(&t, 0, 0x1000, 0);
            Axis35(&m, tr, &t, &w, &c);
        }
        func_8006F968(i, &pos, &a, &b, &c);
        func_8006DFD8(i, ob);
        if (all) {
            int j;
            Bike35 *p = o->m_378->m_2E8;

            for (j = 0; j < 5; j++, p++) {
                if ((p->m_00 >> 6) & 1) {
                    int d;

                    func_800998D0(&w, &p->m_30->m_64, &pos);
                    d = func_8009923C(&w);
                    if (n == 1 || (n == 2 && i == j)) {
                        func_8006F88C(j, p, d);
                    }
                }
            }
        }
    }
}

// The squared distance between two vectors, each axis in 64ths and clamped to
// 0x6882 so the sum can't overflow. dy's square in a variable of its own (t):
// squared in place it took another register.
int func_80057FC4(Vec35 *a, Vec35 *b) {
    int dx = a->x;
    int dy = a->y;
    int dz = a->z;
    int r, t;

    dx -= b->x;
    dy -= b->y;
    dz -= b->z;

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
void func_80058070(Own35 *o) {
    int i, k;
    Bike35 *b, *a;

    b = o->m_378->m_2E8;
    for (i = 0; i < 5; i++, b++) {
        if ((b->m_00 >> 6) & 1) {
            func_800627B8(b);
            if (b->m_30->m_59) {
                b->m_30->m_52B = 0;
            }
        }
    }
    a = o->m_378->m_2E8;
    for (k = 0; k < 4; k++, a++) {
        if (((a->m_00 >> 6) & 1) && (int)(a->m_00 << 26) >> 27 != 3) {
            for (i = k + 1, b = &o->m_378->m_2E8[i]; i < 5; i++, b++) {
                if (((b->m_00 >> 6) & 1) && (int)(b->m_00 << 26) >> 27 != 3) {
                    Body35 *p = a->m_30;
                    Body35 *q = b->m_30;

                    if (!func_8001B76C(o->m_3EC) || func_80062CF4(a, b, o->m_3EC, 5)) {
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
    b = o->m_378->m_2E8;
    for (i = 0; i < 5; i++, b++) {
        if ((b->m_00 >> 6) & 1) {
            func_800736BC(o->m_3F4, b);
        }
    }
    b = o->m_378->m_2E8;
    for (i = 0; i < 5; i++, b++) {
        if (((b->m_00 >> 6) & 1) && func_800627D8(b)) {
            int k = func_800627E4(b);

            if (k != -1) {
                Body35 *m = o->m_378->m_2E8[k].m_30;

                if (!b->m_189 && !o->m_378->m_2E8[k].m_189) {
                    func_80062828(b, &m->m_64, &m->m_11C, m);
                }
            }
        }
    }
}

void func_80058364(void *x, Bike35 *a, Bike35 *b, int d) {
    if (d <= 0x31000) {
        Model35 *p = (Model35 *)a->m_30;

        if (!p->m_59) {
            Bike35 *t = a;

            a = b;
            b = t;
            p = (Model35 *)a->m_30;
        }
        func_800297B4(p, (Model35 *)b->m_30, 1);
    }
}

extern "C" {
struct Snd35;
extern Snd35 D_800CC698; // the sound effects
extern int D_800C68BC;   // the skid's sound
extern int D_800C68DC[]; // the engine's sound by the bike's kind
struct Pool35 {
    int m_00; // on
};
extern Pool35 *D_800C5E10; // the particles
void func_8001F13C(Snd35 *s, int id, Vec35 *pos, Vec35 *vel, Vec35 *dir, int pitch);
int func_80063A30(Body35 *m);
void func_8005C5D8(MATRIX *m, SVECTOR *a);
Vec35 *func_800997A4(Vec35 *d, Vec35 *s);
int func_800B6318(void); // rand
int func_80020868(Pool35 *p, MATRIX *m, Vec35 *pos, int c);
int func_80020998(Pool35 *p, int h, MATRIX *m, Vec35 *pos, int c);
void func_800583BC(Own35 *o);
}

#ifdef NON_MATCHING
/* The bikes' sounds and smoke: a crash's sound, the skid when braking hard (by the race's kind),
 * the smoke behind, and the engine by its revs. 1 off in an aligned diff (2 insns swapped): the
 * kind's reload for the engine's table read sits after the table's lui where the original has it
 * before (the address is expanded before the index whatever the source's form: a pointer, an
 * inline, the index computed first, `*(T + kind)`). */
void func_800997A4__ret(Vec35 *d, Vec35 *s) __asm__("func_800997A4");
// d: (0, 0, -0x1000) turned by e into r, plus r's translation (zeroed). The two turns take
// their slots from two forms: the first block's r and e at 0x48 and 0x68 with z (0x70) the
// inline's, which stays allocated, so the second block's r and z go to 0x80 and 0xA0.
static inline void Rot35r(MATRIX *r, SVECTOR *e, Vec35 *d) {
    Vec35 z;

    func_8005C5D8(r, e);
    r->t[0] = r->t[1] = r->t[2] = 0;
    SetVec35(&z, 0, 0, -0x1000);
    func_80098768(r, &z, d);
    func_800997D0(d, (Vec35 *)r->t);
}
// The same with r the inline's own (the second block's form)
static inline void Rot35(SVECTOR *e, Vec35 *d) {
    MATRIX r;
    Vec35 z;

    func_8005C5D8(&r, e);
    r.t[0] = r.t[1] = r.t[2] = 0;
    SetVec35(&z, 0, 0, -0x1000);
    func_80098768(&r, &z, d);
    func_800997D0(d, (Vec35 *)r.t);
}
// |x| as the original's sra, xor, subu (__builtin_abs branches)
static inline int Abs35(int x) {
    int s = x >> 31;

    return (x ^ s) - s;
}
// A vector turned by m and moved by its translation. Through the inline the out address is
// the argument itself, rebuilt at each call (addiu $a2/$a0, $sp, 0x38), not one register.
static inline void Xform35(MATRIX *m, Vec35 *in, Vec35 *out) {
    func_80098768(m, in, out);
    func_800997D0(out, (Vec35 *)m->t);
}
void func_800583BC(Own35 *o) {
    int i;
    Bike35 *b;

    for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
        Body35 *m;
        MATRIX *mat;
        int kind;
        int f;
        int rev;
        int dr;
        Vec35 *pos;
        Vec35 *vel;
        Vec35 *ang;
        Vec35 a; // 0x18
        Vec35 c; // 0x28
        Vec35 d; // 0x38

        if ((b->m_00 >> 6) & 1) {
            m = b->m_30;
            mat = m->m_34;
            kind = func_80063A30(m) & 7;
            if (b->m_188) {
                int id;

                SetVec35(&a, 0, 0x1000, 0);
                // m_58 tested twice: the original's second test (bnez) after the 5
                id = m->m_58 ? 5 : 6;
                if (m->m_58 || kind == 1) {
                    func_8001F13C(&D_800CC698, id, &m->m_64, &m->m_64, &a, 0x1000);
                }
            }
            if (b->m_189) {
                continue;
            }
            f = m->m_158;
            SetVec35(&c, 0, 0, 0x1800);
            func_80098768(mat, &c, &a);
            func_800997D0(&a, (Vec35 *)mat->t);
            {
                MATRIX r;
                SVECTOR e;

                e.vx = 0x155;
                e.vy = 0;
                e.vz = 0;
                Rot35r(&r, &e, &d);
            }
            VecCopyL35(&c, &d);
            func_80098768(mat, &c, &c);
            rev = m->m_110;
            // The address in a local declared after `pos` and `vel`, set here: its spill slot
            // (0xBC) then comes before `mat->t`'s (0xC0), as the original's.
            ang = &m->m_138;
            // dr before the call, as the original (its subu in the call's delay slot)
            dr = rev - m->m_114;
            func_800997A4__ret(&d, ang);
            VecCopyL35(&c, &d);
            pos = &m->m_9C;
            vel = &m->m_A8;
            if (m->m_14A && (f & 2)) {
                switch (o->m_378->m_10->m_52C) {
                case 1:
                case 2:
                case 6:
                    // A workaround: the do { } while (0) weighs this use of dr as a loop's,
                    // so dr's priority (3 * 10 / 73) beats b's (4 * 29 / 327) and dr takes $s5
                    // before b, as the original. Without it b takes $s5 (11 off).
                    do {
                        if (dr < -0x800) {
                            func_8001F13C(&D_800CC698, 4, pos, vel, &c, rev + 0x333);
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
                            func_8001F13C(&D_800CC698, s, pos, vel, &c, rev);
                        } else {
                            func_8001F13C(&D_800CC698, s, pos, vel, &c, rev);
                        }
                    }
                    break;
                }
            }
            {
                Pool35 *pl = D_800C5E10;

                if (pl->m_00) {
                    if (!m->m_14A) {
                        b->m_538 = -1;
                    } else if (!(f & 2) || !(dr < -0x333)) {
                        b->m_538 = -1;
                    } else {
                        int c = b->m_53C;
                        MATRIX *mm = m->m_34;

                        if (m->m_14B && b->m_538 != -1) {
                            if (Abs35(pos->y - vel->y) >= 0x334) {
                                b->m_538 = -1;
                            } else {
                                b->m_538 = func_80020998(pl, b->m_538, mm, pos, c);
                            }
                        } else {
                            b->m_538 = func_80020868(pl, mm, pos, c);
                        }
                    }
                }
            }
            if (f & 2) {
                int s;
                int g;
                int v;
                Vec35 h; // 0x48
                Vec35 k; // 0x58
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
                func_80098768(mat, &h, &h);
                switch (o->m_378->m_10->m_52C) {
                case 1:
                case 2:
                case 6:
                    func_800997A4__ret(&k, ang);
                    VecCopyL35(&h, &k);
                    if (g > 0x2000) {
                        func_8001F13C(&D_800CC698, 4, pos, vel, &h, s);
                    }
                    func_8001F13C(&D_800CC698, 9, pos, vel, &h, s);
                    break;
                case 3:
                case 4:
                case 7:
                case 8: {
                    int id = D_800C68DC[kind];

                    if (id < 0) {
                        continue;
                    }
                    s = (func_800B6318() & 0xFFF) + 0x800;
                    func_8001F13C(&D_800CC698, id, pos, vel, &h, s);
                    break;
                }
                }
            }
        }
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_35", func_800583BC);
#endif

extern "C" {
extern int D_800D6124;
extern s8 D_800C5E09;
void func_8001B84C(Cam35 *c, Own35 *o);
void func_80062440(Bike35 *b);
void func_8005E3A4(Own35 *o, Bike35 *b);
int func_800593CC(Own35 *o, int i, Bike35 *b);
int func_80063A5C(Body35 *b);
int func_80056B68(Own35 *o, int i);
int func_80056CD4(Own35 *o, int i, Bike35 *b);
void func_80060980(Bike35 *b, u8 *p);
void func_800264B0(Body35 *b);
void func_80062098(Bike35 *b, void *c);
void func_800583BC(Own35 *o);
void func_80051114(Bike35 *b);
void func_80069C28(u8 *st, int i, Bike35 *b);
int func_80059ECC(Own35 *o);
int func_800589B0(Own35 *o);
}

/* The race's frame: the camera, then the bikes' updates in turn, several on the scratchpad's
 * stack. */
int func_800589B0(Own35 *o) {
    int pl = o->m_378->m_1E24;

    SPAD_STACK(0x1F8003F8);
    func_8001B84C(o->m_3EC, o);
    SPAD_STACK_END();
    {
        int i;
        Bike35 *b;

        for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
            if ((b->m_00 >> 6) & 1) {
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
    if (!(o->m_378->m_00 & 0x3D)) {
        func_800591D4(o);
    }
    SPAD_STACK(0x1F8003F8);
    func_80058FCC(o);
    SPAD_STACK_END();
    {
        int i;
        Bike35 *b;

        for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
            if (((b->m_00 >> 6) & 1) && !b->m_189) {
                SPAD_STACK(0x1F8003F8);
                func_8005E3A4(o, b);
                SPAD_STACK_END();
            }
        }
    }
    {
        Run35 *r = o->m_378;

        if (!(r->m_00 & 0x3C)) {
            {
                int i;
                Bike35 *b;

                for (i = 0, b = r->m_2E8; i < 5; b++, i++) {
                    if ((b->m_00 >> 6) & 1) {
                        func_800593CC(o, i, b);
                    }
                }
            }
        }
    }
    {
        int i;
        Bike35 *b;

        for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
            if ((b->m_00 >> 6) & 1) {
                int t = func_80063A5C(b->m_30);

                if (b->m_34 < t) {
                    b->m_34 = t;
                    if (b->m_43 != -1) {
                        o->m_378->m_1E14[b->m_43] = (int)(D_800D6124 << 2) >> 2;
                        o->m_378->m_1E1C[b->m_43] = -1;
                    }
                }
                func_80056B68(o, i);
            }
        }
    }
    {
        Run35 *r = o->m_378;

        if (!(r->m_00 & 0x3C)) {
            {
                int i;
                Bike35 *b;

                for (i = 0, b = r->m_2E8; i < 5; b++, i++) {
                    if (((b->m_00 >> 6) & 1) && (u32)(b->m_00b[1] - 3) >= 2) {
                        func_80056CD4(o, i, b);
                    }
                }
            }
        }
    }
    {
        int i;
        Bike35 *b;

        for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
            if ((b->m_00 >> 6) & 1) {
                SPAD_STACK(0x1F8003F8);
                func_80060980(b, o->m_3E4 + 4);
                SPAD_STACK_END();
                if (i == pl && !o->m_304) {
                    if (b->m_326) {
                        func_8006BFEC(o->m_308, 4, b->m_3DD);
                    } else if (b->m_3D2 > 0) {
                        func_8006BFEC(o->m_308, 6, b->m_3D2);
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
        Bike35 *b;

        for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
            if ((b->m_00 >> 6) & 1) {
                if (i == pl && D_800C5E09) {
                    D_800C5E09 = 0;
                    b->m_188 = 1;
                }
                if (b->m_189 && b->m_30->m_59) {
                    func_800264B0(b->m_30);
                }
                if (b->m_188 && i == pl && !o->m_304) {
                    func_8006BFEC(o->m_308, 2, 0);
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
        Bike35 *b;

        for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
            if ((b->m_00 >> 6) & 1) {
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
            Bike35 *b;

            for (i = 0, b = o->m_378->m_2E8; i < 5; b++, i++) {
                if ((b->m_00 & 0x7E) == 0x42) {
                    func_80069C28(o->m_9C, n, b);
                    n++;
                }
            }
        }
    }
    func_80059ECC(o);
    return 1;
}

int func_80058FCC(Own35 *o) {
    Cam35 *c = o->m_3EC;

    if (c->m_34) {
        Bike35 *b = c->m_74->m_30->m_1B4;

        if (b && (int)(b->m_00 << 26) >> 27 == 2) {
            Body35 *m = b->m_30;
            int st, v;

            func_80068900(m, c);
            func_80063A68(c->m_74->m_30, o);
            if (o->m_3F4->m_2C) {
                int i;
                Bike35 *p = o->m_378->m_2E8;

                for (i = 0; i < 5; i++, p++) {
                    if ((p->m_00 & 0x7E) == 0x44) {
                        func_8007356C(o->m_3F4, p->m_30, c);
                    }
                }
            }
            func_800681A4(m, b, o, o->m_378->m_10, c);
            st = o->m_378->m_1E08;
            if (st == 5 || st == 7 || st == 3 || st == 4) {
                v = 0xFF;
            } else {
                v = 0;
            }
            switch (b->m_00b[1]) {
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
void func_800591D4(Own35 *race) {
    Own35 *o = race;
    int k = -1;
    int place = -1;
    int on = 0;

    if (!o->m_304) {
        if (o->m_378->m_00 & 0x54) {
            on = 1;
        }
    } else {
        o->m_468 = o->m_378->m_40[o->m_470[0]];
    }
    if (on) {
        k = o->m_378->m_1E24;
        place = o->m_378->m_40[k];
    }
    func_8004FFE4(o->m_378, o->m_304);
    if (place != -1 && on && o->m_378->m_40[k] != place) {
        func_8006BFEC(o->m_308, 1, o->m_378->m_40[k]);
    }
    if (o->m_304) {
        Run35 *r = o->m_378;

        if ((u32)r->m_1DF4 < (u32)(r->m_1E04 * 5) / 6) {
            int i = o->m_470[0];
            int was = o->m_468;
            int now = r->m_40[i];

            if (was >= 0 && now >= 0 && now != was) {
                if (was < now) {
                    on = r->m_2C[was];
                } else {
                    on = i;
                }
                if (D_800CB3C4 != on) {
                    int f = 0;

                    if ((u32)(r->m_10->m_52C - 1) < 3 && D_800D5F38 != 14) {
                        f = D_800D5F38 != 15;
                    }
                    func_80042FF0(o->m_B8, D_800C68FC, 3000, 0, on, 0, f);
                    D_800CB3C4 = on;
                }
            }
        }
    }
}
