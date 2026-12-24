#include "common.h"
#include "psyq.h"

/* Classes on Cobjet and CName, their globals (docs/matching/issue-30-langimg-chunk29.md) */

extern "C" {
struct Tab29 {
    u8 m_00[0x3F8];
    int m_3F8[2];
    int m_400[2];
    int m_408[2];
    int m_410[2];
    int m_418[2];
    int m_420[2];
    int m_428[2];
};
// An object on Cobjet: its vtable at 0x50
struct Obj29 {
    u8 m_00[0x50];
    void *m_50;
};
// An object on CName: its flags at 4, its vtable at 8
struct Named29 {
    u8 m_00[4];
    int m_04;
    void *m_08;
};
// A global object's vtable, at 0x10
struct Glob29 {
    int m_00[4];
    void *m_10;
};
extern int D_800CB2D0; // how many times constructed
extern int D_800CB2D8, D_800CB2DC, D_800CB2E0, D_800CB2E4;
extern int D_800C6488, D_800C64B0; // vtables
extern u8 D_800C64D8[];
extern int D_800C6508; // a vtable
extern int D_800CABC0;
extern int D_800D5FCC;
void CobjetDtor29(void *o, int f) asm("_._6Cobjet");
void CNameDtor29(void *o, int f) asm("_._5CName");
int func_80045168(void *a, int b, int c, int d, ...);
int func_8004B480(void);
int func_8004B900(int a, int b);
void func_8004BEE0(void);
int func_8004C0E4(void);
int func_8004C0EC(void);
int func_8004C0F4(void);
int func_8004C0FC(void);
void func_8004C104(Obj29 *o, int f);
void func_8004C12C(Obj29 *o, int f);
void func_8004C14C(Named29 *o, int f);
void func_8004C184(Named29 *o, int f);
void func_8004C3FC(Tab29 *t, int i, int a, int b, int c);
void func_8004C420(Tab29 *t, int i, int v);
struct Vec29 {
    long vx, vy, vz;
};
// A player's state
struct Ply29 {
    MATRIX m_00; // its view
    u8 m_20[0xD8];
    Vec29 m_F8; // where it looks from
    u8 m_104[0x18];
    Vec29 m_11C;
    u8 m_128[0x18];
    int m_140;
    int m_144;
    u8 m_148[8]; // with m_150, a vector (func_8004CEFC)
    int m_150;
    int m_154; // a choice, 0 to 5
    u8 m_158[0x38];
    int m_190;
};
struct Lp29 {
    u8 m_00[0xC];
    s8 m_0C;
};
struct Bk29 {
    int m_00; // bits 1-5: a mode
    u8 m_04[0x24];
    Lp29 *m_28;
    u8 m_2C[4];
    int m_30;
    int m_34;
    int m_38;
    u8 m_3C[7];
    s8 m_43; // its player, or -1
    u8 m_44[0x144];
    union {
        u16 m_188;
        struct {
            u8 m_188b;
            s8 m_189;
        } m_188s;
    };
    u8 m_18A[0x192];
    int *m_31C;
    s8 m_320;
    u8 m_321;
    s8 m_322;
    u8 m_323;
    u8 m_324[0x3C];
    int m_360;
    u8 m_364[0x79];
    s8 m_3DD;
    u8 m_3DE[0x14E];
    int m_52C; // the race's state
    u8 m_530[0x38];
};
struct Rc29 {
    int m_00; // the race's kind of game
    u8 m_04[0xC];
    struct Bk29 *m_10;
    u8 m_14[0x2D4];
    struct Bk29 m_2E8[5];
    u8 m_1DF0[0x18];
    int m_1E08;
    u8 m_1E0C[8];
    int m_1E14[2];
    int m_1E1C[2];
    u8 m_1E24[0x1C];
    u8 m_1E40[0x10A];
    s8 m_1F4A;
};
struct Cur29 {
    u8 m_00[4];
    int m_04;
    u8 m_08[0x2C];
    MATRIX *m_34;
    u8 m_38[0x24];
    int m_5C; // its target, or -1
    u8 m_60[0x1C0];
    int m_220;
};
// The scene's objects
struct Objs29 {
    void **m_00;
};
// The game: the players' views
struct Game29 {
    u8 m_00[0x10];
    int m_10;
    u8 m_14[4];
    int m_18;
    u8 m_1C[0x58];
    Objs29 *m_74;
    u8 m_78[0x44];
    int m_BC[2];
    int m_C4[2]; // the players' text boxes
    u8 m_CC[0x238];
    int m_304;
    u8 m_308[4];
    int m_30C;
    u8 m_310[0x68];
    struct Rc29 *m_378;
    u8 m_37C[0xB4];
    int m_430[2];
    u8 m_438[4];
    Ply29 *m_43C[2];
    u8 m_444[0x14];
    void *m_458;
    void *m_45C; // the camera's target
    u8 m_460[4];
    Cur29 **m_464;
    int m_468[2];
    s8 m_470[2];
    u8 m_472[2];
    int m_474[2];
    u8 m_47C[0xC];
    int m_488[2];
    u8 m_490[4];
    int m_494;
};
extern int *D_800CB2F8;
extern char D_800C6444[]; // "Data\\Final\\"
extern char D_800C6450[]; // ".bs"
extern char *D_800C9E94;  // a table of names
extern char D_800D4798;
extern int D_800CBC94;
extern int D_800CB2C0;
char *strcat(char *d, const char *s);
// A slot of D_800CBC94's (chunk_51's): its list at 0x30
struct Ref29 {
    u8 m_00[0x30];
    u8 m_30[4];
};
struct Ent29 {
    u8 m_00[0x48];
    int m_48;
    int m_4C;
};
Ref29 *func_80078FC4(void *a, int b);
Ent29 *func_800891E8(void *l, int i);
void func_80054744(Game29 *g, char *s, int t, int i, int a, int c, int d);
int func_8004C1BC(Game29 *g, int i, int k);
// A bike's model: its matrix at 0x34
struct Body29 {
    u8 m_00[0x34];
    MATRIX *m_34;
    u8 m_38[0x21];
    s8 m_59;
    u8 m_5A[0x3BD];
    u8 m_417;
};
extern int *D_800CB2F4;
void func_8003491C(int *a, Bk29 *b);
extern int D_800D60EC;
void *func_8008C500(void *a, Game29 *g, int b, Bk29 *k, void *e);
void *func_8008C678(void *a, Game29 *g, Vec29 *v, int n);
void func_8008BCB0(void *c, Ply29 *p, Body29 *m, Bk29 *b, Vec29 *v, Game29 *g);
int func_8004CB5C(Game29 *g, int i);
void func_8004F0C4(Game29 *g, int i);
void func_80078280(Ply29 *p);
void func_8004C4E4(Game29 *g, int i, int c);
void func_8004C764(Game29 *g, int i);
void func_8004C38C(Game29 *g);
void func_8004C7EC(Game29 *g);
char *func_8004B96C(int k);
void func_8004C430(Game29 *g, int i);
void func_8004CD5C(Game29 *g, int i);
void func_8004CEFC(Game29 *g, int i);
void func_800167B8(void *o, Vec29 *out);
void func_80078458(Ply29 *p, Vec29 *at);
extern int D_800CB2F0;
void func_8004FE38(void *a, Ply29 *p, int c);
int func_8004B844(int a, int b);
// A scale's four weights for each of its kinds, and its sizes
struct Sc29 {
    u8 m_00[8];
    short m_08[4];
    short m_10[4];
    short m_18[4];
    short m_20[4];
    int m_28[4];
    int m_38; // the kind
};
int func_8004C02C(Sc29 *o);
int func_8004BF30(Sc29 *o, int x, int y, int z);
void func_8004C870(Game29 *g, int i, Bk29 *b);
extern int D_800CB3BC;
int func_80052120(int a);
int func_8004C9D0(Game29 *g, int i);
}

extern "C" {
// A player of the race (8 bytes)
struct Seat29 {
    u8 m_00; // its colour
    u8 m_01[3];
    int m_04; // 1 a player, 3 a computer's, 2 a ghost, 0 none
};
extern Seat29 D_800D5E48[5];
extern u8 D_800D5F50[][4];
extern int D_800CB2C4, D_800CB2C8, D_800CB2CC;
extern int D_800D5F34, D_800D5F38, D_800D5F3C, D_800D5F40, D_800D5F44, D_800D5F48;
extern int D_800D4898;
void func_800A0CBC(int *a);
int func_80050E88(int i);
int func_8004B4B0(void);
}

extern "C" {
int func_80097AC8(int x); // a square root
void func_8004FE58(void *a, short *v);
void func_80099898(Vec29 *out, Vec29 *a, Vec29 *b);
MATRIX *func_80098674(MATRIX *a, MATRIX *b, MATRIX *out); // a product
long *func_8009887C(long *in, long *out);
Vec29 *func_80098768(MATRIX *m, Vec29 *v, Vec29 *out);
Vec29 *func_800997D0(Vec29 *v, Vec29 *a); // v += a
void func_800980F4(MATRIX *m);
void func_8004D300(Game29 *g, int i);
}

#ifdef NON_MATCHING
// The race's seats from the mode, written in full: the original keeps the constant 1 in a saved register across the second call (for the player count's switch), which shifts everything after it by one instruction; the cases and loops are laid out as the original's. The seats' table declared 8 bytes long (-G8 small data, the index added before its address): 150 to 144 off.
// Group 2i: the seats' store in the loop in a do { } while (0): 144 to 100.
// Group 2l: the 1 set before func_80050E88 as a local (one) that the first switch's case 0
// stores, so the compare with 1 takes its register (the original's $s0), and the three
// loops' counts all taken first (k1, k3, k2, the original's order): 212 to 61 off (60 to 52
// aligned). Then (wave 4b) i = 0 and the first loop's store each in a do { } while (0)
// (tools/sweep.py greedy) and m = 8 set before its test (the original sets 8 in the
// first branch's delay slot and 1 on the taken paths): 35 off, 31 aligned. Left: the
// slots' address in the three loops (the original shifts i first, then adds the
// table's), and the last loop's registers. The kinds' loops then store through the
// seats declared 8 bytes long (D_800D5E48s, as D_800D5F50s: the index shifted before the
// table's address is added) and the do { } around i = 0 dropped: 19 off, 15 aligned. The
// original loads D_800D5F34 again in each pass of the colours' loop, as if the byte
// store could alias it; GCC hoists the product. Read through a volatile (a workaround,
// the source's form not found: the same table seen as ints, a pointer stepped through
// the seats or the colours don't change it): 12 off (10 aligned), the loop's registers
// left.
extern u8 D_800D5F50s[8] __asm__("D_800D5F50");
extern Seat29 D_800D5E48s[1] __asm__("D_800D5E48");
int func_8004B4B0(void) {
    int n1, n2, n3;
    int i, m;
    int one;

    one = 1;
    func_800A0CBC(&D_800D4898);
    D_800CB2CC = func_80050E88(D_800D5F38);
    n1 = 0;
    n3 = 0;
    D_800CB2C8 = D_800D5F44;
    n2 = 0;
    switch (D_800D5F3C) {
    case 0:
        n1 = one;
        break;
    case 1:
        n1 = 2;
        break;
    }
    switch (D_800D5F40) {
    case 5:
        D_800CB2C8 = 1;
        n1 = 1;
        if (D_800D5F3C == n1) {
            D_800CB2C4 = 2;
            n2 = 1;
        } else {
            D_800CB2C4 = n1;
        }
        break;
    case 6:
        D_800CB2C4 = 0x100;
        n1 = 1;
        n2 = 1;
        break;
    case 9:
        D_800CB2C4 = 2;
        n1 = 1;
        n2 = 1;
        break;
    case 1:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x80;
        } else {
            D_800CB2C4 = 0x40;
            n3 = 1;
        }
        break;
    case 3:
    case 7:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x80;
            break;
        }
    case 8:
        D_800CB2C4 = 0x40;
        n3 = 4;
        break;
    case 4:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x80;
        } else {
            n3 = D_800D5F48;
            D_800CB2C4 = 0x40;
        }
        break;
    case 2:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 8;
        } else {
            D_800CB2C4 = 4;
        }
        break;
    case 0:
        if (D_800D5F3C == 1) {
            D_800CB2C4 = 0x20;
        } else {
            D_800CB2C4 = 0x10;
        }
        break;
    default:
        D_800CB2C4 = 0;
        break;
    }
    D_800D5F48 = n3;
    i = 0;
    {
        int k1 = n1 - 1, k3 = n3 - 1, k2 = n2 - 1;

        for (; k1 >= 0; k1--) {
            do {
                D_800D5E48s[i++].m_04 = 1;
            } while (0);
        }
        for (; k2 >= 0; k2--) {
            D_800D5E48s[i++].m_04 = 3;
        }
        for (; k3 >= 0; k3--) {
            D_800D5E48s[i++].m_04 = 2;
        }
    }
    for (; i < 5; i++) {
        D_800D5E48s[i].m_04 = 0;
    }
    m = 8;
    if ((u32)(D_800CB2CC - 3) < 2 || D_800CB2CC == 6) {
        m = 1;
    }

    i = 0;
    do {
        D_800D5E48[i].m_00 = ((u8(*)[4])D_800D5F50s)[i][0] + m * *(volatile int *)&D_800D5F34;
        i++;
    } while (i < n1);
    D_800CB2C0 = 0;
    func_80045168(&D_800CABC0, 1, -1, 8, &D_800CB2D8, 16, 18, 0);
    func_80045168(&D_800CABC0, 2, -1, 2, 16, 2, &D_800CB2C0, 7);
    func_80045168(&D_800CABC0, 2, -1, 2, 18, 1, &D_800CB2C0, 0);
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_29", func_8004B4B0);
#endif

int func_8004B844(int a, int b) {
    func_80045168(&D_800CABC0, 0, -1, 1, a);
    func_80045168(&D_800CABC0, 0, -1, 1, b);
    func_80045168(&D_800CABC0, 1, -1, 8, 0);
    func_80045168(&D_800CABC0, 2, -1, 2, 0x11, 2, &D_800CB2C0, 7);
    D_800D5FCC = 0;
    return 1;
}

int func_8004B900(int a, int b) {
    int r;

    func_80045168(&D_800CABC0, 0, -1, 1, a);
    func_80045168(&D_800CABC0, 0, -1, 1, b);
    r = func_8004B480();
    D_800D5FCC = 1;
    return r;
}

/* "Data\\Final\\", a name from the table, ".bs". */
char *func_8004B96C(int k) {
    char *b = &D_800D4798;
    char *n = (&D_800C9E94)[k];

    memcpy(&D_800D4798, D_800C6444, 12);
    strcat(b, n);
    strcat(b, D_800C6450);
    return b;
}

#ifdef NON_MATCHING
// The calls, strings and stack slots are the original's. Left: the loop's registers. The
// original steps two pointers (the time at 4 and the name at 8, in $s4 and $s3) and keeps y in
// $s0; GCC keeps one pointer and an offset for the other, spilling its base, and gives y and
// the display other registers (257 off, most of it the three instructions that shifts). Two
// explicit pointers give the original's pointer registers but not the rest (276 off); a
// record pointer and a 15-minute permuter run did no better.
// The 2D drawing state (chunk_03's DrawState): its vtable at 0x68
struct VtE29 {
    short m_delta;
    short m_index;
    void (*m_func)(void *self);
};
struct VtE29a {
    short m_delta;
    short m_index;
    void (*m_func)(void *self, int v);
};
struct Draw29 {
    u8 m_00[0x68];
    VtE29 *m_68;
};
// A virtual call by the vtable's offset
#define VCALL29(o, off) \
    (((VtE29 *)((u8 *)(o)->m_68 + (off))) \
         ->m_func((u8 *)(o) + ((VtE29 *)((u8 *)(o)->m_68 + (off)))->m_delta))
#define VCALL29A(o, off, v) \
    (((VtE29a *)((u8 *)(o)->m_68 + (off))) \
         ->m_func((u8 *)(o) + ((VtE29a *)((u8 *)(o)->m_68 + (off)))->m_delta, v))
// A record: five best times with their names, and the best lap's
struct Best29 {
    int m_00;
    struct {
        int m_time;
        char m_name[8];
    } m_04[5];
    int m_40;
    char m_44[0x54];
};
struct Fonts29 {
    u8 m_00[0x4C];
    void *m_4C;
    u8 m_50[0x74];
    void *m_C4;
};
extern "C" {
extern Draw29 *D_800C886C;
extern Fonts29 D_800CC030;
extern Best29 D_800D5394[], D_800D53E0[];
extern int D_800D5F40;
extern int D_800C89D0;
extern u8 D_800C89D4, D_800C89D5;
extern int D_800C89D8;
extern char D_800C6454[], D_800C6464[], D_800C6470[], D_800C647C[];
int sprintf(char *buf, const char *fmt, ...);
void func_800A17EC(int a, char *name);
void func_80080F8C(void);
int func_80080F30(void *font, char *text, int x, int y);
void func_800A5CD0(int t, int *m, int *s, int *c);
void func_8004BA04(int a);
}

// The text's colour, set if it changed
static inline void Colour29(int c) {
    if (D_800C89D8 != c) {
        D_800C89D8 = c;
        func_80080F8C();
    }
}

/* The course's records shown: the five best times with their names, and
 * the best lap's unless the course has none; or, with a, nothing. */
int func_800A17EC_int(int a, char *name) __asm__("func_800A17EC");
void func_8004BA04(int a) {
    if (D_800D5FCC && !a) {
        char *name = func_8004B96C(D_800D5F38);
        void *font = D_800CC030.m_C4;
        Draw29 *d = D_800C886C;
        Best29 *b;
        int i, y;
        char buf[0x38];

        if (!font) {
            font = D_800CC030.m_4C;
        }
        VCALL29(d, 0x40);
        func_800A17EC_int(0, name);
        VCALL29(d, 0x28);
        if (D_800D5F40 == 4) {
            b = &D_800D5394[D_800D5F38];
        } else {
            b = &D_800D53E0[D_800D5F38];
        }
        D_800C89D0 = 0;
        if (D_800C89D4 != 8 || D_800C89D5) {
            D_800C89D4 = 8;
            D_800C89D5 = 0;
            func_80080F8C();
        }
        VCALL29A(D_800C886C, 0x70, 0);
        for (i = 0, y = 0x5B; i < 5; i++, y += 10) {
            int t;

            Colour29(0xFFFF);
            do {
                func_80080F30(font, b->m_04[i].m_name, 0x1E, y);
            } while (0);
            Colour29(0xFFFFFF);
            t = b->m_04[i].m_time;
            if (t != -1) {
                if (D_800D5F38 != 13) {
                    int m, s, c;

                    func_800A5CD0(t, &m, &s, &c);
                    sprintf(buf, D_800C6454, m, s, c);
                } else {
                    sprintf(buf, D_800C6464, t);
                }
                if (!i) {
                    Colour29(0xFF);
                }
            } else if (D_800D5F38 != 13) {
                sprintf(buf, D_800C6470);
            } else {
                sprintf(buf, D_800C647C);
            }
            func_80080F30(font, buf, 0x46, y);
        }
        if (D_800D5F38 != 13 && D_800D5F38 != 11 && D_800D5F38 != 12) {
            Colour29(0xFFFF);
            func_80080F30(font, b->m_44, 0x1E, 0xAA);
            if (b->m_40 != -1) {
                int m, s, c;

                func_800A5CD0(b->m_40, &m, &s, &c);
                sprintf(buf, D_800C6454, m, s, c);
            } else {
                sprintf(buf, D_800C6470);
            }
            Colour29(0xFFFFFF);
            func_80080F30(font, buf, 0x46, 0xAA);
        }
        VCALL29(d, 0x30);
        VCALL29(d, 0x38);
        VCALL29(d, 0x40);
        VCALL29(d, 0x28);
        VCALL29(d, 0x30);
        VCALL29(d, 0x38);
        VCALL29(d, 0x40);
    } else {
        func_800A17EC_int(1, 0);
    }
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_29", func_8004BA04);
#endif

/* A global object constructed once: its base's vtable, its fields, its own vtable. */
void func_8004BEE0(void) {
    if (++D_800CB2D0 == 1) {
        Glob29 *g = (Glob29 *)&D_800CB2D8;

        g->m_10 = &D_800C64B0;
        D_800CB2D8 = 0;
        D_800CB2DC = 0;
        D_800CB2E0 = 0;
        D_800CB2E4 = 0;
        g->m_10 = &D_800C6488;
    }
}

// The scale's start: its size times 281/256, doubled
static inline int Base29(Sc29 *o) {
    return o->m_28[o->m_38] * 281 / 256 * 2;
}

// A kind's third weight times 31 (an inline of its own: the original reads it
// through a copy of the column's address)
static inline int W18_29(Sc29 *o, int k) {
    return o->m_18[k] * 31;
}

// Its length: the kind's weighted sum (doubled past the first kind), plus the start
static inline int Len29(Sc29 *o) {
    int k = o->m_38;
    int t = (o->m_08[k] * 15 + W18_29(o, k)) * 4 + o->m_10[k] * 72 + o->m_20[k] * 146;
    int b = Base29(o);

    return (k ? t * 2 : t) + b;
}

/* x placed on the scale, in steps of y. */
int func_8004BF30(Sc29 *o, int x, int y, int z) {
    int b = Base29(o);

    x -= b;
    return x / z * y / ((Len29(o) - b) / z + 1);
}

int func_8004C02C(Sc29 *o) {
    return Len29(o);
}

int func_8004C0E4(void) {
    return 1;
}

int func_8004C0EC(void) {
    return 1;
}

int func_8004C0F4(void) {
    return 1;
}

int func_8004C0FC(void) {
    return 1;
}

void func_8004C104(Obj29 *o, int f) {
    o->m_50 = D_800C64D8;
    CobjetDtor29(o, f);
}

void func_8004C12C(Obj29 *o, int f) {
    CobjetDtor29(o, f);
}

void func_8004C14C(Named29 *o, int f) {
    o->m_08 = &D_800C6508;
    o->m_04 &= ~0x7FF;
    CNameDtor29(o, f);
}

void func_8004C184(Named29 *o, int f) {
    o->m_08 = &D_800C6508;
    o->m_04 &= ~0x7FF;
    CNameDtor29(o, f);
}

static inline s8 *Picks29(Game29 *g) {
    return g->m_470;
}

int func_8004C1BC(Game29 *g, int i, int k) {
    Ref29 *r = func_80078FC4(&D_800CBC94, g->m_18);
    s8 *pk = Picks29(g) + i;
    Bk29 *b;

    if (*pk != (s8)-1) {
        b = &g->m_378->m_2E8[*pk];
        b->m_43 = -1;
        b->m_38 = 0x110;
    }
    *pk = k;
    g->m_468[i] = -1;
    if (k >= 0) {
        Ent29 *e;

        b = &g->m_378->m_2E8[k];
        e = func_800891E8(r->m_30, g->m_BC[i]);
        if (e && e->m_48) {
            b->m_43 = i;
            b->m_38 = e->m_4C;
        } else {
            b->m_38 = 0x110;
        }
    } else {
        b = 0;
    }
    if (b) {
        if (b->m_34 != -1) {
            g->m_378->m_1E14[i] = 0;
        } else {
            g->m_378->m_1E14[i] = b->m_34;
        }
        g->m_378->m_1E1C[i] = -1;
        if (g->m_378->m_00 & 0xA8) {
            char buf[2];

            buf[0] = k + '1';
            buf[1] = 0;
            func_80054744(g, buf, 3000, i, 4, 0xFFFF, 4);
        }
    }
    return 1;
}

void func_8004C38C(Game29 *g) {
    int i;

    for (i = 1; i >= 0; i--) {
        func_8004C764(g, i);
    }
    if (g->m_30C != -1 && !g->m_304) {
        func_8004C4E4(g, 0, g->m_30C);
        g->m_30C = -1;
    }
}

void func_8004C3FC(Tab29 *t, int i, int a, int b, int c) {
    t->m_400[i] = a;
    t->m_408[i] = b;
    t->m_410[i] = c;
}

void func_8004C420(Tab29 *t, int i, int v) {
    t->m_3F8[i] = v;
}

/* The player's choice stepped back (from 0 to 5), unless their bike is busy. */
void func_8004C430(Game29 *g, int i) {
    if (g->m_10 == 0x10 && !g->m_304) {
        int k = g->m_470[i];
        Rc29 *r = g->m_378;
        Bk29 *b = 0;

        if (k >= 0) {
            b = &r->m_2E8[k];
        }
        if (!b->m_188) {
            Ply29 *p = g->m_43C[i];

            if (--p->m_154 < 0) {
                p->m_154 = 5;
            }
            func_8004C4E4(g, i, p->m_154);
        }
    }
}

void func_8004C4E4(Game29 *g, int i, int c) {
    Ply29 *p = g->m_43C[i];
    int k = g->m_470[i];
    Rc29 *r = g->m_378;
    Bk29 *b = 0;
    int m;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    if (c >= 0) {
        m = 5;
        if (c < 6) {
            m = c;
        }
    } else {
        m = 0;
    }
    p->m_154 = m;
    switch (m) {
    case 1:
        p->m_190 = 0x1AE1;
        b->m_320 = m;
        b->m_322 = 0;
        if (b->m_31C && *b->m_31C && g->m_378->m_10->m_52C != 5 && g->m_378->m_10->m_52C != 6) {
            func_8003491C(b->m_31C, b);
            break;
        }
        p->m_154 = 0;
    case 0:
        p->m_190 = 0x1AE1;
        b->m_322 = 1;
        b->m_320 = 0;
        if ((u32)(g->m_378->m_10->m_52C - 5) >= 2) {
            break;
        }
        p->m_154 = 5;
    default:
        func_8004C420((Tab29 *)g, i, D_800CB2F8[p->m_154]);
        p->m_190 = D_800CB2F4[p->m_154];
        b->m_320 = 0;
        b->m_322 = 0;
        break;
    case 2:
        func_8004C420((Tab29 *)g, i, D_800CB2F8[2]);
        p->m_190 = D_800CB2F4[2];
        b->m_320 = 0;
        b->m_322 = 0;
        break;
    }
    {
        Body29 *m2 = (Body29 *)b->m_30;

        if (m2->m_59) {
            m2->m_417 = 0;
        }
    }
    p->m_144 = ((Tab29 *)g)->m_408[i] * 652;
    p->m_150 = -((Tab29 *)g)->m_3F8[i];
    g->m_438[i] = 1;
    if (b->m_188s.m_189) {
        u8 a = b->m_320;
        u8 d = b->m_322;

        b->m_320 = 0;
        b->m_322 = 0;
        b->m_321 = a;
        b->m_323 = d;
    }
}

void func_8004C764(Game29 *g, int i) {
    Ply29 *p = g->m_43C[i];

    func_80078280(p);
    func_8004C420((Tab29 *)g, i, D_800CB2F8[p->m_154]);
    func_8004C3FC((Tab29 *)g, i, *(int *)((u8 *)g->m_378->m_10 + 0x55C), 0, 0);
}

void func_8004C7EC(Game29 *g) {
    int i;

    if (func_80078FC4(&D_800CBC94, g->m_18)) {
        for (i = 0; i < 2; i++) {
            g->m_488[i] &= ~1;
            func_8004F0C4(g, i);
        }
    }
}

/* The player's state from their bike: 9 when it can go on, else 7, 8 or 1; 0 when it isn't racing. */
void func_8004C870(Game29 *g, int i, Bk29 *b) {
    if (b->m_320) {
        if (((b->m_00 << 26) >> 27) == 1 && b->m_28 && b->m_28->m_0C && !b->m_188) {
            g->m_430[i] = 9;
        } else {
            g->m_430[i] = 7;
        }
    } else if (b->m_322) {
        if (((b->m_00 << 26) >> 27) == 1 && b->m_28 && b->m_28->m_0C && !b->m_188) {
            g->m_430[i] = 9;
        } else {
            g->m_430[i] = 8;
        }
    } else if (((b->m_00 << 26) >> 27) == 1) {
        if (b->m_28) {
            if (b->m_28->m_0C && !b->m_188) {
                g->m_430[i] = 9;
            } else {
                g->m_430[i] = 1;
            }
        }
    } else {
        g->m_474[i] = b->m_30;
        g->m_430[i] = 0;
    }
}

int func_8004C9D0(Game29 *g, int i) {
    int r = 1;
    int k = g->m_470[i];
    Rc29 *rc = g->m_378;
    Bk29 *b = 0;
    int x;
    Cur29 *c;

    if (k >= 0) {
        b = &rc->m_2E8[k];
    }
    x = func_80052120(g->m_494);
    if (i == 0 && (c = *g->m_464) && (g->m_378->m_1E08 == 1 || (c->m_04 & 0x200))) {
        g->m_430[0] = 3;
    } else if (i == 0 && (g->m_304 ||
                          ((D_800CB3BC || x) && !(g->m_378->m_00 & 0xA8) && g->m_378->m_00 != 2))) {
        g->m_430[i] = 5;
    } else {
        // A workaround (the permuter): the last test in a do/while (0)
        do {
            if ((g->m_378->m_00 & 0xA8) || i == 0) {
                func_8004C870(g, i, b);
            } else {
                r = 0;
            }
        } while (0);
    }
    return r;
}

// The identity, rows from the diagonal out (chunk_48's IdentMat48)
static inline void IdentMat29(MATRIX *m) {
    m->m[0][0] = 0x1000;
    m->m[1][1] = 0x1000;
    m->m[2][2] = 0x1000;
    m->m[0][1] = m->m[0][2] = m->t[0] = 0;
    m->m[1][0] = m->m[1][2] = m->t[1] = 0;
    m->m[2][0] = m->m[2][1] = m->t[2] = 0;
}

static inline void ZeroVec29(Vec29 *v) {
    v->vx = v->vy = v->vz = 0;
}

int func_8004CB5C(Game29 *g, int i) {
    int r = 0;
    int k = g->m_470[i];
    Rc29 *rc = g->m_378;
    Bk29 *b = 0;

    if (k >= 0) {
        b = &rc->m_2E8[k];
    }
    if (b) {
        Body29 *m = (Body29 *)b->m_30;

        if (m) {
            Ply29 *p = g->m_43C[i];
            void *c;
            Vec29 v;

            if (rc->m_1F4A) {
                c = func_8008C500(g->m_458, g, D_800D60EC, b, rc->m_1E40);
            } else {
                int n = 0;

                v = *(Vec29 *)m->m_34->t;
                if (b->m_360 && b->m_3DD >= 26) {
                    n = b->m_3DD - 25;
                }
                c = func_8008C678(g->m_458, g, &v, n);
            }
            if (c) {
                v = *(Vec29 *)m->m_34->t;
                func_8008BCB0(c, p, m, b, &v, g);
                r = 1;
            }
            if (g->m_45C != c) {
                g->m_438[i] = 1;
            }
            g->m_45C = c;
            if (!r) {
                IdentMat29(&p->m_00);
                ZeroVec29(&p->m_F8);
                func_8004C870(g, i, b);
            }
        }
    }
    return r;
}

static inline void VecCopyL29(Vec29 *d, Vec29 *s) {
    int x = s->vx;
    int y = s->vy;
    int z = s->vz;

    d->vx = x;
    d->vy = y;
    d->vz = z;
}

void func_8004CD5C(Game29 *g, int i) {
    Cur29 *c = g->m_464[i];
    Ply29 *p = g->m_43C[i];
    MATRIX *m = c->m_34;
    Cur29 *a = 0;
    Vec29 v;

    if (c->m_04 & 0x8000) {
        a = c;
    }
    if (a && a->m_5C != -1) {
        int k = a->m_5C;
        Objs29 *objs = g->m_74;
        void *o = 0;

        if (k >= 0) {
            o = objs->m_00[k];
        }
        {
            int x = m->t[0];
            int y = m->t[1];
            int z = m->t[2];

            v.vx = x;
            v.vy = y;
            v.vz = z;
        }
        VecCopyL29(&p->m_F8, &v);
        func_800167B8(o, &v);
        VecCopyL29(&p->m_11C, &v);
        func_80078458(p, &v);
    } else {
        p->m_00 = *m;
        p->m_00.t[0] = p->m_00.t[1] = p->m_00.t[2] = 0;
        {
            int x = m->t[0];
            int y = m->t[1];
            int z = m->t[2];

            v.vx = x;
            v.vy = y;
            v.vz = z;
        }
        VecCopyL29(&p->m_F8, &v);
        if (c->m_04 & 0x1000000) {
            func_8004FE38(&D_800CB2F0, p, c->m_220);
        }
    }
}

// A vector set, the first and last stores at the stack's offsets
static inline void SetVec29(Vec29 *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// An angle set from ints
static inline void SetSv29(SVECTOR *v, int x, int y, int z) {
    v->vx = x;
    v->vy = y;
    v->vz = z;
}

// The player's view turned about y, then about x: a gets the first turn, out the product
static inline void View29(Ply29 *p, MATRIX *a, MATRIX *out) {
    SVECTOR ra;
    MATRIX b;
    SVECTOR rb;

    SetSv29(&ra, 0, p->m_144, 0);
    func_8004FE58(a, &ra.vx);
    a->t[0] = a->t[1] = a->t[2] = 0;
    SetSv29(&rb, p->m_140, 0, 0);
    func_8004FE58(&b, &rb.vx);
    b.t[0] = b.t[1] = b.t[2] = 0;
    func_80098674(a, &b, out);
    func_8009887C(b.t, out->t);
}

// A matrix's translation as a vector
static inline Vec29 *MatTrans29(MATRIX *m) {
    return (Vec29 *)m->t;
}

// The eye: the offset turned by m and moved by t, then aimed from v
static inline void Eye29(MATRIX *m, Vec29 *off, Vec29 *t, Vec29 *v, Vec29 *e) {
    Vec29 w;

    func_80098768(m, off, &w);
    func_800997D0(&w, t);
    func_80099898(e, v, &w);
}

/* The player's view turned by the camera's two angles, its eye placed
 * from the camera's offset and the view aimed. */
void func_8004CEFC(Game29 *g, int i) {
    Ply29 *p = g->m_43C[i];
    Tab29 *t = (Tab29 *)g;
    Vec29 v;
    MATRIX out;

    p->m_140 = t->m_400[i];
    p->m_144 = t->m_408[i];
    p->m_150 = -t->m_3F8[i];
    SetVec29(&v, t->m_418[i] << 2, t->m_420[i] << 2, t->m_428[i] << 2);
    {
        MATRIX a;

        View29(p, &a, &out);
        func_800997D0(MatTrans29(&out), MatTrans29(&a));
    }
    {
        Vec29 e;
        Vec29 *pe = &e;

        Eye29(&out, (Vec29 *)p->m_148, MatTrans29(&out), &v, pe);
        VecCopyL29(&p->m_F8, &e);
    }
    func_80078458(p, &v);
}

// What func_8006AA30 returns
struct Txt29 {
    u8 m_00[0x3C];
    int m_3C;
};
extern "C" {
extern void *D_800CB478;
extern char D_800C66D8[];
Txt29 *func_8006AA30(void *c, int a, char *s, int d, int e, int f, int g);
void func_8004D068(Game29 *g, int i);
void func_80098354(MATRIX *m, MATRIX *s);
}

// The bodies the players follow
static inline Body29 **Bodies29(Game29 *g) {
    return (Body29 **)g->m_474;
}

// in turned about y by the player's first angle into o1, then about x by
// the second into out, the translations carried along
static inline void Turn2_29(Ply29 *p, MATRIX *in, MATRIX *o1, MATRIX *out) {
    MATRIX r1;
    SVECTOR s1;
    MATRIX r2;
    SVECTOR s2;

    SetSv29(&s1, 0, p->m_144, 0);
    func_8004FE58(&r1, &s1.vx);
    r1.t[0] = r1.t[1] = r1.t[2] = 0;
    func_80098674(in, &r1, o1);
    func_8009887C(r1.t, o1->t);
    func_800997D0(MatTrans29(o1), MatTrans29(in));
    SetSv29(&s2, p->m_140, 0, 0);
    func_8004FE58(&r2, &s2.vx);
    r2.t[0] = r2.t[1] = r2.t[2] = 0;
    func_80098674(o1, &r2, out);
    func_8009887C(r2.t, out->t);
    func_800997D0(MatTrans29(out), MatTrans29(o1));
}

// v turned by m and moved by t
static inline void Apply29(MATRIX *m, Vec29 *v, Vec29 *t, Vec29 *out) {
    func_80098768(m, v, out);
    func_800997D0(out, t);
}

/* The player's view from the body they follow: its matrix turned by the
 * camera's two angles, the eye from the camera's offset, aimed at the
 * body raised by the view's height; with no body, a text box. */
void func_8004D068(Game29 *g, int i) {
    // The index shifted first, then added to the array's address: written g->m_474 + i,
    // GCC adds 0x474 to the shifted index.
    int k = i << 2;
    u8 *b0 = (u8 *)g->m_474;
    Body29 **pb = (Body29 **)(b0 + k);

    if (*pb) {
        Tab29 *t = (Tab29 *)g;
        Ply29 *p;
        MATRIX r;

        {
            MATRIX m;

            func_80098354(&m, (*pb)->m_34);
            r = m;
        }
        p = g->m_43C[i];
        p->m_140 = t->m_400[i];
        p->m_144 = t->m_408[i];
        p->m_150 = -t->m_3F8[i];
        {
            MATRIX o2;

            {
                MATRIX o1;

                Turn2_29(p, &r, &o1, &o2);
            }
            {
                Vec29 y, x, w, h;
                Vec29 *px;

                {
                    MATRIX *mm = (*pb)->m_34;
                    int a = mm->t[0];
                    int b = mm->t[1];
                    int c = mm->t[2];

                    px = &x;
                    SetVec29(&x, a, b, c);
                    SetVec29(&y, a, b, c);
                }
                Apply29(&o2, (Vec29 *)p->m_148, MatTrans29(&o2), &w);
                func_80099898(px, &w, &y);
                VecCopyL29(&p->m_F8, &x);
                SetVec29(&h, 0, p->m_190, 0);
                func_80099898(&w, &y, &h);
                VecCopyL29(&x, &w);
                VecCopyL29(&p->m_11C, &w);
                func_80078458(p, px);
            }
        }
    } else {
        Txt29 *b = func_8006AA30(D_800CB478, g->m_C4[i], D_800C66D8, 0x800000, 0x800000, 0xFFFF, 0);

        if (b) {
            b->m_3C = 0x110;
        }
    }
}

// The racer's bike, or 0
static inline Bk29 *Bike29At(Rc29 *r, int k) {
    Bk29 *b = 0;

    if (k >= 0) {
        b = &r->m_2E8[k];
    }
    return b;
}

// A rotation about y (its angle in a local of its own, so the call's
// argument is computed straight into $a1)
static inline void Rot29(MATRIX *r, int y) {
    SVECTOR a;

    a.vx = 0;
    a.vy = y;
    a.vz = 0;
    func_8004FE58(r, &a.vx);
}

// The matrix turned by half a turn about y into out (through
// func_8004FE58, r the turn), its translation added to t
static inline void Turn29(MATRIX *m, long *t, MATRIX *out, MATRIX *r) {
    Rot29(r, 0x800);
    r->t[0] = r->t[1] = r->t[2] = 0;
    func_80098674(m, r, out);
    func_8009887C(r->t, out->t);
    func_800997D0((Vec29 *)out->t, (Vec29 *)t);
}

void func_8004D300(Game29 *g, int i) {
    int k = g->m_470[i];
    Body29 *m = 0;
    Bk29 *b = Bike29At(g->m_378, (s8)g->m_378->m_1E24[k]);

    if (b && (b->m_00 & 0x7E) == 0x42) {
        m = (Body29 *)b->m_30;
    }
    if (m) {
        long unused[8];
        MATRIX *mm = m->m_34;
        int cs, sn;

        sn = mm->m[0][2];
        cs = mm->m[2][2];
        Ply29 *p = g->m_43C[i];
        int l = func_80097AC8(sn * sn + cs * cs);

        if (l) {
            l = 0x1000000 / l;
        }
        sn = sn * l >> 12;
        cs = cs * l >> 12;
        p->m_00.m[1][0] = 0;
        p->m_00.m[0][1] = 0;
        p->m_00.m[1][1] = 0x1000;
        p->m_00.m[2][1] = 0;
        p->m_00.m[1][2] = 0;
        p->m_00.m[2][0] = -sn;
        p->m_00.m[0][2] = sn;
        p->m_00.m[0][0] = cs;
        p->m_00.m[2][2] = cs;
        {
            MATRIX out;
            MATRIX r;

            Turn29(&p->m_00, p->m_00.t, &out, &r);
            p->m_00 = out;
        }
        VecCopyL29(&p->m_F8, (Vec29 *)((u8 *)m + 0x64));
        p->m_00.t[0] = p->m_00.t[1] = p->m_00.t[2] = 0;
        {
            Vec29 w, v;

            SetVec29(&v, 0, 0x2000, 0);
            func_80098768(&p->m_00, &v, &w);
            func_800997D0(&w, (Vec29 *)p->m_00.t);
            func_800997D0(&p->m_F8, &w);
        }
        func_800980F4(&p->m_00);
    }
}
