#include "common.h"

/* A class on chunk_23's named objects, its destructor and its handlers,
 * written as plain functions on a struct
 * (docs/matching/issue-28-langimg-chunk27.md). */

extern "C" {
// A GCC 2 vtable entry
struct VtEntry27 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

struct Stage27;

// chunk_59's grid of tiles (0x38 bytes)
struct Grid27 {
    u8 m_00[4];
    int m_04; // the first tile's id
    int m_08; // the ids' stride per player
    int m_0C; // how many tiles
    u8 m_10[0x18];
    int m_28; // the stage's index
    u8 m_2C[0xC];
};

// Another named object, found by its state
struct Peer27 {
    u8 m_00[8];
    int m_08;
    u8 m_0C[0x24];
    Grid27 m_30;         // 0x30, its m_28 at 0x58
    VtEntry27 *m_vtable; // 0x68
    u8 m_6C[0x30];
    void *m_9C;
    u8 m_A0[0xC0];
    int m_160;
    int m_164;
    u8 m_168[4];
    int m_16C;
    u8 m_170[4];
    void (*m_174)(void);
    Stage27 *m_178;
    int m_17C;
    int m_180;
};

// A tile (chunk_66's object): a racer's slot at 0xA0
struct Tile27 {
    u8 m_00[0x9C];
    void *m_9C;
    u8 m_A0[0x50];
    int m_F0;
    int m_F4;
};

// The race's settings (what its m_10 points at)
struct Hold27 {
    u8 m_00[0x4E8];
    int m_4E8;
    int m_4EC[4]; // per stage
    int m_4FC[4];
    int m_50C[4];
    int m_51C[4];
    u8 m_52C[4];
    int m_530;
};

// The race (what m_378 points at)
struct Race27 {
    int m_00; // flags
    u8 m_04[0xC];
    Hold27 *m_10;
    u8 m_14[0x1E28];
    void *m_1E3C;
};

// A racer (chunk_05's, 0x184 bytes)
struct Elem27 {
    u8 m_00[0x184];
};

// What m_A4 points at: a stage
struct Stage27b {
    u8 m_00[0xFC];
    int m_FC;
    int m_100;
};
struct Stage27c {
    u8 m_00[0x1C];
    int m_1C;
};
struct Stage27 {
    u8 m_00[4];
    int m_04;
    int m_08;
    u8 m_0C[0x120];
    int m_12C;
    u8 m_130[2];
    short m_132;
    u8 m_134[0x28];
    int *m_15C;
    int *m_160;
    u8 m_164[0x92C];
    int m_A90; // the stage's state
    u8 m_A94[4];
    Stage27b *m_A98;
    Stage27c *m_A9C;
};

// The object
// Two bytes set to -1, in a 12-byte entry
struct Pair27 {
    s8 m_00;
    s8 m_01;
    u8 m_02[10];
};

// A 0x4C-byte member (chunk_44's func_8006A7D8 makes it)
struct Part27 {
    u8 m_00[0x4C];
};

struct Obj27 {
    u8 m_00[0x10];
    int m_10;
    u8 m_14[4];
    int m_state; // 0x18
    u8 m_1C[0x44];
    int m_60;
    int m_64;
    VtEntry27 *m_vtable; // 0x68
    int m_6C;
    int m_70, m_74;
    struct Set27 *m_78; // chunk_59's voices
    int m_7C, m_80;
    u8 m_84[0x18];
    u8 m_9C[4];
    void *m_A0;
    Stage27 *m_A4;
    void *m_A8;
    int m_AC;
    int m_B0;
    int m_B4;
    int m_B8;
    int m_BC[2]; // the players' tiles
    int m_C4[2]; // and the others'
    int m_CC[2];
    int m_D4[2];
    int m_DC[2];
    u8 m_E4[0xC];
    u8 m_F0[0x200];
    void *m_2F0;
    int m_2F4;
    u8 m_2F8[4];
    int m_2FC;
    u8 m_300[4];
    int m_304;
    void *m_308;
    u8 m_30C[4];
    void *m_310[2];
    u8 m_318[0x30];
    int m_348;
    int m_34C;
    u8 m_350[4];
    int m_354;
    int m_358;
    int m_35C;
    Pair27 m_360[2];
    Race27 *m_378;
    int m_37C;
    u8 m_380[4];
    int m_384, m_388, m_38C, m_390, m_394, m_398;
    u8 m_39C[0x44];
    int m_3E0, m_3E4, m_3E8, m_3EC, m_3F0, m_3F4;
    int m_3F8[2];
    int m_400[2];
    int m_408[2];
    int m_410[2];
    int m_418[2];
    int m_420[2];
    int m_428[2];
    int m_430[2];
    u8 m_438[4];
    void *m_43C[2];
    void *m_444[3];
    int m_450;
    int m_454;
    int m_458, m_45C, m_460, m_464;
    u8 m_468[0xC];
    int m_474[2];
    int m_47C;
    int m_480;
    int m_484;
    u8 m_488[0xC];
    int m_494;
    u8 m_498[4];
    Elem27 m_49C[2];
    Elem27 m_7A4[3];
    u8 m_C30[0x2C]; // chunk_56's object
    int m_C5C;
    void *m_C60;
    u8 m_C64[4];
    int m_C68;
    u8 m_C6C[4];
    struct Cam27 *m_C70;
    Part27 m_C74[2];
};

// What the object's m_C70 points at
struct Cam27 {
    u8 m_00[4];
    int m_04;
    int m_08;
    u8 m_0C[4];
    int m_10;
    u8 m_14[0x4C];
    struct {
        u8 m_00[4];
        short m_04;
    } *m_60;
};

// A tile's racer slot (at its 0xA0)
struct Slot27 {
    u8 m_00[0x44];
    int m_44;
};

// An object on Cobjet: its vtable at 0x50
struct Obj27b {
    u8 m_00[0x50];
    void *m_50;
};

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

extern int D_800CBC94[1];
extern int D_800CABC0;
extern u8 D_800C5CC8[]; // vtables
extern VtEntry27 D_800C5E50[];
extern int D_800D5F6C;
extern int D_800D5F40;
extern int D_800D5FC8;
extern int D_800D4898;
void CobjetDtor27(void *o, int f) asm("_._6Cobjet");
void __builtin_vec_delete(void *p);
Peer27 *func_80078FC4(int *list, int s);
int func_8003FE1C(Obj27 *o);
void func_8003FCF8(Obj27 *o, int f);
int func_80044DB8(Obj27 *o);
void func_80044F34(Obj27 *o);
void func_8003B850(void *a, int s);
void func_8003B734(void *a, int b, int c);
int func_80045168(void *a, int b, int c, int d, ...);
void func_800792DC(Peer27 *p);
void func_8001D180(Elem27 *e, int f);
void func_800816B4(void *p, int f);
void func_8006BE10(void *p, int f);
void func_800A0248(void *p);
void func_80050850(Race27 *r, int a);
void func_800A12C4(int *a);
int func_800A0D48(int *a);
int func_8004B900(Obj27 *o, int a);
int func_8004B844(Obj27 *o, int a);
int func_80044F9C(Obj27 *o, int a, int b, ...);
void func_80087900(struct Set27 *s, int a, int b);
int func_800B5A1C(void);
int func_800A5DA4(const char *fmt, ...);
void func_8003D60C(void);
extern char D_800C5BDC[];
int func_80048824(Obj27 *o);
void func_800481E0(Obj27 *o);
struct Buf27; // chunk_58's buffer
// What D_800C9CEC points at: a buffer at 0x120
struct Snd27 {
    void *m_00[18];
    void *m_48[18];
    void *m_90[18];
    void *m_D8[18];
    u8 m_120[0xC];
    int m_12C, m_130, m_134, m_138;
    int m_13C;
    int m_140;
};
extern Snd27 *D_800C9CEC;
extern void *D_800C5868;
extern void *D_800D6098;
extern int D_800C89E8;
extern Peer27 *D_800C886C;
extern int D_800D5FCC[2]; // and D_800D5FD0
extern int D_800C873C, D_800C4938, D_800C8C68, D_800CBE90, D_800CBE94;
extern char D_800C5BB8[], D_800C5BC8[];
void func_800A67E8(int a);
void func_8006C82C(void);
void func_80086EC0(void *b);
void func_80086E7C(void *b, int f);
void __builtin_delete(void *p);
void free(void *p);
void func_800AFC0C(int a, Obj27 *o);
void func_8008107C(int a, int b);
void func_8004BA04(int a);
void func_8009D3B8(void);
int func_800963BC(void);
void func_800A6650(char *name);
int func_80048EC4(Obj27 *o);
void func_8001D1C4(Elem27 *e, void *slot);
Tile27 *func_800891E8(void *g, int i);
extern Elem27 D_800CA7D8;
int func_800480EC(Obj27 *o);
int func_8004818C(Obj27 *o);
int func_8004845C(Obj27 *o);
void func_800487D0(Obj27 *o);
void func_80048980(Obj27 *o);
void func_800489E4(Obj27b *o, int f);
void func_80048A04(Obj27b *o, int f);
void func_80048CF4(int a, int b, int *p, int v);
void func_80048CFC(Obj27 *o);
void func_80048DD0(Obj27 *o, int f);
int func_800490C8(Obj27 *o);
struct Hd27 {
    u8 m_00[0x14];
    int m_14;
};
extern int D_800D5F64, D_800D5F68, D_800D49EC, D_800D49E8;
extern int D_800D496C, D_800D4970, D_800D5F50, D_800D5F54;
extern int D_800C57EC[], D_800C57F8[];
extern int D_800CB2C0;
void func_80044DFC(Obj27 *o);
void func_8003BF0C(Stage27 *s);
void func_8003E3AC(Stage27 *s);
int func_8004AC78(int a);
void func_8004AEDC(void);
int func_8004B480(void);
Hd27 *func_80078FE8(int *list, int s);
int func_80048494(Obj27 *o);
void *__builtin_new(int n);
void *func_8006AFEC(void *p);
void func_8006B098(void *o, int n);
void func_8006B128(void *o, int a);
void func_8001D760(Elem27 *e, int a, int b, int c, int d, int e2, int f, int g, int h, int i,
                   int j);
void func_800939CC(void *v, int i, Tile27 *t, int a);
void func_8008264C(void);
void func_80079648(Peer27 *p, void (*f)(void), int a);
void func_80069A88(void *p);
void func_80069B24(void);
extern s8 D_800C9D74;
extern int D_800D49A0, D_800D49A4;
int func_8004911C(Obj27 *o, int f);
}

extern "C" {
// A class with its vtable at 0x34 (chunk_49's), and Cobjet's (at 0x50)
struct Anim27 {
    u8 m_00[0x34];
    VtEntry27 *m_vtable;
    u8 m_38[0x5C];
    u8 m_94;
};
struct Cob27 {
    u8 m_00[0x50];
    VtEntry27 *m_vtable;
    int m_54;
    int m_58;
};
// chunk_74's module symbol: a name and a value
struct Sym27 {
    char m_name[0x20];
    int m_20;
};
struct Syms27 {
    Sym27 m_e[10];
};
// A record with an 11-byte name at 0x17C
struct Name27 {
    char m_c[11];
};
struct Rec27 {
    u8 m_00[0x17C];
    Name27 m_name;
    u8 m_187[0x11];
};
struct Tex27 {
    u8 m_00;
    u8 m_01;
    u8 m_02[4];
    u16 m_06;
};
struct Sig27 {
    int m_00; // 0x12345670
    int m_04;
};
struct Ent27 {
    u8 m_00[0x18];
    int m_18;
};
struct Tab27 {
    int m_00;
    Ent27 *m_04;
};
struct Pair27b {
    int m_00;
    void *m_04;
};
struct Sub27 {
    u8 m_00[0xC];
    int m_0C;
};
struct Mod27 {
    u8 m_00[8];
    Sub27 m_08;
};
struct Words27 {
    int m_00, m_04, m_08;
};
struct Big27 {
    int m_00[0xAB0 / 4];
};
extern void *D_800CC030[];
extern int D_800C5A80, D_800C5AC8, D_800C5B10, D_800C5B58; // declared small: one la each
extern Pair27b D_800CBEA0[];
extern void *D_800C9C08, *D_800C9C0C, *D_800C9BF8, *D_800C9C18, *D_800C8DCC, *D_800C92C4;
extern void *D_800C9F30;
extern int D_800C8C0C;
extern int D_800C935C;
extern int D_800D489C;
extern int D_800D497C;
extern int D_800D5F38;
extern Tab27 *D_800C6710;
extern Sig27 *D_800BC888;
extern int D_800C9D40;
extern Words27 D_800C5BA0, D_800C5BAC;
extern int D_800D49F4; // the names (48), declared small: one la
extern int D_800D4C04; // the names by kind (11 by 16), declared small
extern Big27 *D_800C9EDC;
extern int D_800D5394; // declared small
extern char D_800C5994[], D_800C59A4[];
extern int D_800C56B0, D_800C56CC;
extern char D_800C59BC[], D_800C59C8[], D_800C59D4[], D_800C59E4[], D_800C59F0[];
extern char D_800C59F8[], D_800C5A0C[], D_800C5A20[], D_800C5A30[], D_800C5A40[];
extern char D_800C5A50[], D_800C5A68[];
extern VtEntry27 D_800C87B4[], D_800C5CB8[];
void func_80044D0C(Obj27 *o, int *a);
void func_80046B78(Obj27 *o);
void func_80046870(Obj27 *o, int f);
void func_80046C40(Obj27 *o);
int func_800A4264(void *p, char *a, char *b);
Anim27 *func_800774E4(void *p);
Anim27 *func_80074534(void *p);
Anim27 *func_80076468(void *p);
Anim27 *func_800765B4(void *p);
Cob27 *CobjetCtor27(void *o) asm("__6Cobjet");
Cob27 *func_800180F4(void *p);
Cob27 *func_80018130(void *p);
Cob27 *func_8001816C(void *p);
void *memset(void *p, int c, unsigned int n);
void Clear27(void *p, int c, unsigned int n) asm("memset");
void *memcpy(void *d, const void *s, unsigned int n);
int sprintf(char *b, const char *fmt, ...);
void func_8006C7CC(void);
void *func_80078244(void *p);
int func_800A5530(char *name, void **out, int n, Sym27 *syms, int nsyms, int a, int b);
void func_800A1B54(void);
void func_80086E68(void *b);
void func_80086F20(void *b, int n);
void func_80099F88(void *p);
void func_8009D2E0(void);
void func_8003B484(void *a, int b, int c, int *d, int e, int f);
void func_8003B51C(void *a, int *b, int c, int d);
void func_8003F740(void *s);
void func_800A0884(void *p);
void func_800AFB98(int n);
void func_800A6788(int a, int b);
void *__builtin_vec_new(unsigned int n);
int func_80046F2C(Obj27 *o, int *a);
}

// An object deleted through its virtual destructor
#define DEL27(p) \
    if (p) { \
        ((void (*)(void *, int))(p)->m_vtable[1].m_func)((char *)(p) + (p)->m_vtable[1].m_delta, \
                                                         3); \
    }

// A module symbol initialised: its name from the data, the rest cleared
#define SYM27(e, n, len, v) \
    memset(&(e), 0, sizeof(Sym27)); \
    memcpy((e).m_name, n, len); \
    Clear27((e).m_name + (len), 0, 0x20 - (len)); \
    (e).m_20 = (int)(v)

// The classes' constructors, inlined
static inline Anim27 *Move27(Anim27 *p) {
    func_80074534(p);
    p->m_vtable = D_800C87B4;
    p->m_94 = 0;
    return p;
}

static inline Cob27 *Fonts27(Cob27 *p) {
    CobjetCtor27(p);
    p->m_vtable = (VtEntry27 *)D_800C5CC8;
    p->m_54 = 0;
    p->m_58 = 0;
    return p;
}

static inline Cob27 *EnvMap27(Cob27 *p) {
    CobjetCtor27(p);
    p->m_vtable = D_800C5CB8;
    return p;
}

// The language's number
static inline int Lang27(void) {
    Sig27 *s = D_800BC888;

    if (s && s->m_00 == 0x12345670) {
        return s->m_04;
    }
    return D_800C9D40;
}

#ifdef NON_MATCHING
/* The menus set up: the classes' vtables given to the menus' module, the
 * module loaded, the sounds' tables, the stage's tables. */
int func_80046F2C(Obj27 *o, int *a) {
    Syms27 syms;
    int dbg;
    Anim27 *an0, *an1, *an2, *an3;
    Cob27 *c0, *c1, *c2, *c3, *c4, *c5;

    D_800C886C = func_80078FC4(D_800CBC94, *a);
    func_80044D0C(o, a);
    func_80046B78(o);
    dbg = D_800D49EC != 0;
    if (o->m_B4) {
        o->m_BC[1] = 1;
        o->m_C4[0] = (int)&D_800C56B0;
        o->m_C4[1] = (int)&D_800C56CC;
        o->m_CC[0] = (int)&D_800C56CC;
        o->m_CC[1] = (int)&D_800C56CC;
        func_800A4264(&o->m_BC[1], D_800C5994, D_800C59A4);
    }
    // In a loop of its own: the first object's references weigh more, and
    // it takes $s5 before the third (46 off to 38; the move to $s5 then
    // can't go in the next call's delay slot)
    do {
        an0 = func_800774E4(__builtin_new(0x4C));
    } while (0);
    an1 = Move27((Anim27 *)__builtin_new(0x9C));
    an2 = func_80076468(__builtin_new(0xA0));
    an3 = func_800765B4(__builtin_new(0x48));
    c0 = CobjetCtor27(__builtin_new(0x54));
    c1 = func_800180F4(__builtin_new(0x60));
    c2 = func_80018130(__builtin_new(0x58));
    c3 = func_8001816C(__builtin_new(0x74));
    c4 = Fonts27((Cob27 *)__builtin_new(0x5C));
    c5 = EnvMap27((Cob27 *)__builtin_new(0x58));
    {
        Syms27 t;

        SYM27(t.m_e[0], D_800C59BC, 12, an0->m_vtable);
        SYM27(t.m_e[1], D_800C59C8, 10, an1->m_vtable);
        SYM27(t.m_e[2], D_800C59D4, 16, an2->m_vtable);
        SYM27(t.m_e[3], D_800C59E4, 10, an3->m_vtable);
        SYM27(t.m_e[4], D_800C59F0, 7, c0->m_vtable);
        SYM27(t.m_e[5], D_800C59F8, 19, c1->m_vtable);
        SYM27(t.m_e[6], D_800C5A0C, 18, c2->m_vtable);
        SYM27(t.m_e[7], D_800C5A20, 16, c3->m_vtable);
        SYM27(t.m_e[8], D_800C5A30, 13, c4->m_vtable);
        SYM27(t.m_e[9], D_800C5A40, 13, c5->m_vtable);
        syms = t;
    }
    DEL27(an0);
    DEL27(an1);
    DEL27(an2);
    DEL27(an3);
    DEL27(c0);
    DEL27(c1);
    DEL27(c3);
    DEL27(c4);
    DEL27(c2);
    DEL27(c5);
    func_80046870(o, 1);
    func_8006C7CC();
    o->m_A0 = func_80078244(__builtin_new(0x194));
    void *out[15] = {&o->m_A4,    &o->m_78,    &o->m_70,    &o->m_7C,    &o->m_80,
                     &o->m_B0,    &o->m_AC,    &D_800C9C08, &D_800C9C0C, &D_800C9BF8,
                     &D_800C9C18, &D_800C8DCC, &D_800C92C4, &o->m_9C,    &D_800C9F30};
    {
        char name[0x20];

        if (o->m_B4) {
            sprintf(name, D_800C5A50, Lang27());
        } else {
            sprintf(name, D_800C5A68, Lang27());
        }
        o->m_A8 = (void *)func_800A5530(name, out, 15, syms.m_e, 10, 0, 0);
        // An empty macro's remnant (a check compiled out?): it keeps the next
        // load after this store, as the original's (the permuter's find)
        do {
        } while (0);
    }
    D_800C8C0C = *(int *)o->m_9C;
    func_800A1B54();
    if (o->m_B4) {
        u32 i;
        Snd27 *b = (Snd27 *)__builtin_new(0x144);

        func_80086E68(b->m_120);
        b->m_13C = -1;
        D_800C9CEC = b;
        for (i = 0; i < 18; i++) {
            D_800C9CEC->m_00[i] = D_800CC030[(&D_800C5A80)[i]];
            D_800C9CEC->m_48[i] = D_800CC030[(&D_800C5AC8)[i]];
            if ((&D_800C5B10)[i] == -1) {
                D_800C9CEC->m_90[i] = 0;
            } else {
                D_800C9CEC->m_90[i] = D_800CC030[(&D_800C5B10)[i]];
            }
            if ((&D_800C5B58)[i] == -1) {
                D_800C9CEC->m_D8[i] = 0;
            } else {
                D_800C9CEC->m_D8[i] = D_800CC030[(&D_800C5B58)[i]];
            }
        }
        {
            Tex27 *t = (Tex27 *)D_800CC030[0x82];

            D_800C9CEC->m_12C = ((t->m_06 << 6) & 0x3FF) + t->m_00;
            D_800C9CEC->m_130 = ((t->m_06 << 4) & 0x100) + t->m_01;
            t = (Tex27 *)D_800CC030[0x83];
            D_800C9CEC->m_134 = ((t->m_06 << 6) & 0x3FF) + t->m_00;
            D_800C9CEC->m_138 = ((t->m_06 << 4) & 0x100) + t->m_01;
            func_80086F20(D_800C9CEC->m_120, 0x2400);
        }
        func_80099F88(D_800C8DCC);
        D_800CBEA0[0].m_04 = D_800C9C08;
        D_800CBEA0[1].m_04 = D_800C9C0C;
        D_800CBEA0[2].m_04 = D_800C9CEC;
        D_800CBEA0[3].m_04 = D_800C9BF8;
        D_800CBEA0[4].m_04 = D_800C9C18;
        D_800CBEA0[5].m_04 = D_800C8DCC;
        D_800CBEA0[6].m_04 = D_800C92C4;
        D_800CBEA0[7].m_04 = D_800C92C4;
        D_800CBEA0[8].m_04 = D_800C92C4;
        D_800CBEA0[9].m_04 = D_800C9BF8;
        D_800CBEA0[10].m_04 = D_800C9CEC;
        D_800CBEA0[11].m_04 = D_800C9CEC;
        D_800CBEA0[12].m_04 = D_800C9CEC;
        D_800CBEA0[13].m_04 = D_800C9CEC;
        D_800CBEA0[14].m_04 = D_800C9CEC;
    }
    func_8009D2E0();
    func_8003B484(o->m_A4, o->m_60, D_800C935C, &D_800D489C, 0x154, 1);
    Sub27 *q = &((Mod27 *)o->m_A4->m_A9C)->m_08;
    Words27 t = D_800C5BA0;
    {
        int *pt = (int *)&t;
        int k;

        k = D_800C6710->m_04[D_800D5F38].m_18 - 1;
        q->m_0C = -1;
        if ((u32)k < 3) {
            q->m_0C = *(int *)((char *)pt + (k << 2));
        }
    }
    func_8003F740(o->m_A4);
    D_800C873C = o->m_70;
    D_800C4938 = o->m_74;
    D_800C8C68 = (int)o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    func_80046870(o, 2);
    D_800C8C0C = *(int *)o->m_9C;
    func_80046C40(o);
    o->m_A4->m_15C = new int[21];
    o->m_A4->m_15C[1] = 1;
    o->m_A4->m_15C[2] = 0;
    o->m_A4->m_15C[3] = 2;
    o->m_A4->m_15C[4] = 3;
    o->m_A4->m_15C[5] = 4;
    o->m_A4->m_15C[6] = 5;
    o->m_A4->m_15C[7] = 6;
    o->m_A4->m_15C[8] = 7;
    o->m_A4->m_15C[9] = 8;
    o->m_A4->m_15C[10] = 9;
    o->m_A4->m_15C[11] = 11;
    o->m_A4->m_15C[12] = -1;
    o->m_A4->m_15C[13] = -1;
    o->m_A4->m_15C[14] = -1;
    o->m_A4->m_15C[15] = -1;
    o->m_A4->m_15C[16] = -1;
    o->m_A4->m_15C[17] = -1;
    o->m_A4->m_15C[18] = -1;
    o->m_A4->m_15C[19] = -1;
    o->m_A4->m_15C[20] = -1;
    o->m_A4->m_160 = new int[9];
    o->m_A4->m_160[0] = 7;
    o->m_A4->m_160[1] = 4;
    o->m_A4->m_160[2] = 3;
    o->m_A4->m_160[3] = 1;
    o->m_A4->m_160[4] = -1;
    o->m_A4->m_160[5] = -1;
    o->m_A4->m_160[6] = -1;
    o->m_A4->m_160[7] = -1;
    o->m_A4->m_160[8] = -1;
    func_800A0884(&D_800D497C);
    D_800D6098 = __builtin_new(0x46CC);
    func_800AFB98(2);
    if (dbg) {
        if (D_800D49EC == 10) {
            goto end;
        }
        func_8003B51C(o->m_A4, &D_800D489C, 0x154, o->m_B4);
        if (o->m_B4) {
            func_800A6788(11, 1);
        }
        goto done;
    } else {
        Words27 u = D_800C5BAC;
        int *pu;
        int i, j, k;

        for (i = 0; i < 48; i++) {
            ((Name27 *)&D_800D49F4)[i] = ((Rec27 *)o->m_AC)[i].m_name;
        }
        for (j = 0, pu = (int *)&u; j < 16; j++) {
            Name27 *dst = &((Name27(*)[16]) & D_800D4C04)[0][j];

            for (k = 0; k < 11; k++) {
                int m = D_800C6710->m_04[k].m_18 - 1;

                *dst = ((Rec27 *)o->m_AC)[*(int *)((char *)pu + (m << 2)) * 16 + j].m_name;
                dst += 16;
            }
        }
        *(Big27 *)&D_800D5394 = *D_800C9EDC;
    }
end:
    if (o->m_B4) {
        func_800A6788(0x13, 0);
    }
done:
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_27", func_80046F2C);
#endif

int func_800480EC(Obj27 *o) {
    Peer27 *p = func_80078FC4(D_800CBC94, o->m_state);
    int r = VCALL1(o, 20, 1);

    if (r) {
        ((Tile27 *)VCALL1(p, 14, o->m_A4->m_08))->m_9C = o->m_A0;
    }
    return r;
}

int func_8004818C(Obj27 *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = func_8003FE1C(o) != 0;
    }
    return r;
}

/* The race over: what it made freed, the settings kept. */
void func_800481E0(Obj27 *o) {
    Snd27 *b;
    Stage27 *a;

    func_800A67E8(0);
    func_8006C82C();
    if ((b = D_800C9CEC)) {
        func_80086EC0(b->m_120);
        func_80086E7C(b->m_120, 2);
        __builtin_delete(b);
        D_800C9CEC = 0;
    }
    func_800AFC0C(o->m_60, o);
    if (D_800C5868) {
        __builtin_vec_delete(D_800C5868);
        D_800C5868 = 0;
    }
    if (D_800D6098) {
        __builtin_delete(D_800D6098);
        D_800D6098 = 0;
    }
    if (o->m_A0) {
        __builtin_delete(o->m_A0);
        o->m_A0 = 0;
    }
    if (D_800C89E8) {
        func_8008107C(D_800C89E8, 3);
        D_800C89E8 = 0;
    }
    if ((a = o->m_A4)) {
        if (a->m_15C) {
            __builtin_vec_delete(a->m_15C);
            o->m_A4->m_15C = 0;
        }
        if (o->m_A4->m_160) {
            __builtin_vec_delete(o->m_A4->m_160);
            o->m_A4->m_160 = 0;
        }
    }
    if (o->m_A8) {
        free(o->m_A8);
        o->m_A8 = 0;
    }
    o->m_78 = 0;
    o->m_70 = 0;
    o->m_7C = 0;
    o->m_80 = 0;
    o->m_A4 = 0;
    D_800D5FCC[0] = 1;
    if (o->m_B4) {
        D_800D5FCC[1] = 1;
    }
    if (!o->m_B8) {
        func_8004BA04(o->m_B4 == 0);
    }
    func_8009D3B8();
    VCALL(D_800C886C, 13);
    func_800963BC();
    D_800C873C = o->m_70;
    D_800C4938 = o->m_74;
    D_800C8C68 = (int)o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    if (o->m_B8) {
        func_800A5DA4(D_800C5BB8);
        func_800A6650(D_800C5BC8);
        func_8004BA04(1);
        o->m_B8 = 0;
    }
}

int func_8004845C(Obj27 *o) {
    func_80044DB8(o);
    func_8003B850(o->m_A4, o->m_state);
    return 1;
}

#ifdef NON_MATCHING
// The demo index's clamp, stored to D_800D5F64 before the two tables are read into locals (as the original), is an if (v >= 0) around the upper bound, the stage read through a local, func_8004AC78 declared int as its definition; the store to D_800D5F64 in a do { } while (0) and func_8004B480 declared int (as chunk_29 has it; its definition is void) gave the global load after the call the original's $v1. The two tables declared 8 bytes long (-G8 small data: the index added before each address, as the original) put the addresses in the original's order. Left (8 off, from 14): their registers, the scaled index in $v0 where the original shifts it in place in $v1.
extern int D_800C57ECs[2] __asm__("D_800C57EC");
extern int D_800C57F8s[2] __asm__("D_800C57F8");
int func_80048494(Obj27 *o) {
    int s;

    func_80044DFC(o);
    func_8003BF0C(o->m_A4);
    {
        Stage27 *a = o->m_A4;

        a->m_04 = o->m_64;
        s = a->m_A90;
    }
    switch (s) {
    case 4:
        func_800AFC0C(o->m_60, o);
        func_8003E3AC(o->m_A4);
        o->m_A4->m_A90 = 3;
        break;
    case 7: {
        func_800487D0(o);
        D_800D49EC = 10;
        {
            int v = D_800D5F64;
            int r;

            if (v >= 0) {
                r = 2;
                if (v < 3) {
                    r = v;
                }
            } else {
                r = 0;
            }
            do {
                D_800D5F64 = r;
            } while (0);
            {
                int b = D_800C57F8s[r];
                int c = D_800C57ECs[r];

                D_800D5F68 = b;
                func_8004AC78(c);
            }
        }
        if (++D_800D5F64 >= 3) {
            D_800D5F64 = 0;
        }
        break;
    }
    case 6:
        if (o->m_B4) {
            if (o->m_BC[0]) {
                if (o->m_A4->m_132 >= o->m_A4->m_12C) {
                    VCALL1(D_800C886C, 4, 0);
                    func_800487D0(o);
                    o->m_B8 = 1;
                    o->m_BC[0] = 0;
                    func_80045168(&D_800CABC0, 2, -1, 2, 0x11, 2, &D_800CB2C0, 7);
                    D_800D49EC = s;
                }
            } else {
                func_800487D0(o);
                if ((u32)(D_800D49EC - 4) < 2) {
                    if (D_800D49EC == 4) {
                        D_800D5F50 = D_800D496C;
                        D_800D5F54 = D_800D4970;
                    }
                    func_8004B480();
                } else {
                    func_8004AEDC();
                }
            }
        } else if (o->m_A4->m_A9C->m_1C) {
            func_800487D0(o);
            D_800D5FC8 = D_800D49E8;
            func_8004B480();
        } else {
            func_800487D0(o);
            func_80045168(&D_800CABC0, 2, -1, 2, 0x11, 2, &D_800CB2C0, 7);
        }
        break;
    }
    if (o->m_state != -1) {
        func_80078FE8(D_800CBC94, o->m_state)->m_14 |= 1;
    }
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_27", func_80048494);
#endif

void func_800487D0(Obj27 *o) {
    func_80045168(&D_800CABC0, 0, -1, 1, o);
    if (o->m_A4) {
        func_8003B734(o->m_A4, 1, 1);
    }
}

int func_80048824(Obj27 *o) {
    int r = 0;
    Peer27 *p = func_80078FC4(D_800CBC94, o->m_state);

    if (p) {
        r = func_80044F9C(o, 1, 1);
        if (r) {
            func_80087900(o->m_78, 0x3C, 0x3C);
            if (p->m_08 == 6) {
                int v;
                int a;

                p->m_180 = 1;
                p->m_16C = 0;
                p->m_160 = o->m_A4->m_A98->m_FC;
                p->m_164 = o->m_A4->m_A98->m_100;
                func_800792DC(p);
                p->m_174 = func_8003D60C;
                p->m_178 = o->m_A4;
                p->m_17C = 0;
                r = 1;
                v = func_800B5A1C();
                a = v - 0x8000;
                func_800A5DA4(D_800C5BDC, v);
                VCALL1(p, 12, (a / 2) & ~3);
            }
        }
    }
    if (!r) {
        VCALL(o, 21);
    }
    return r;
}

void func_80048980(Obj27 *o) {
    Peer27 *p = func_80078FC4(D_800CBC94, o->m_state);

    if (p->m_08 == 6) {
        p->m_174 = 0;
        p->m_17C = 1;
        p->m_180 = 0;
        func_800792DC(p);
    }
    func_80044F34(o);
}

void func_800489E4(Obj27b *o, int f) {
    CobjetDtor27(o, f);
}

void func_80048A04(Obj27b *o, int f) {
    o->m_50 = D_800C5CC8;
    CobjetDtor27(o, f);
}

extern "C" {
extern VtEntry27 D_800C5E50[];
extern char D_800C5E30[];
extern int D_800C71BC;
Obj27 *func_80044CC4(Obj27 *o);
void func_80069A28(void *p);
void func_8001D108(Elem27 *e);
void func_800815B0(void *p);
void func_8006A7D8(Part27 *p);
void *func_8006BDDC(void *p);
void func_8005F358(void *p);
void func_8003FE2C(Obj27 *o, const char *name);
void *memset(void *p, int c, unsigned int n);
void *__builtin_vec_new(unsigned int n);
Obj27 *func_80048A2C(Obj27 *o);
}

/* The constructor: chunk_23's, the vtable, its members', then its fields. */
Obj27 *func_80048A2C(Obj27 *o) {
    int i;
    int k;

    func_80044CC4(o);
    o->m_vtable = D_800C5E50;
    func_80069A28(o->m_9C);
    {
        Pair27 *p = o->m_360;
        int n = 1;

        do {
            p->m_00 = p->m_01 = -1;
            p++;
        } while (--n != -1);
    }
    {
        Elem27 *e = o->m_49C;

        i = 1;
        do {
            func_8001D108(e);
            e++;
        } while (--i != -1);
    }
    {
        Elem27 *e = o->m_7A4;

        i = 2;
        do {
            func_8001D108(e);
            e++;
        } while (--i != -1);
    }
    func_800815B0(o->m_C30);
    {
        Part27 *e = o->m_C74;

        i = 1;
        do {
            func_8006A7D8(e);
            e++;
        } while (--i != -1);
    }
    o->m_10 = 0x10;
    o->m_B8 = 0;
    o->m_35C = 0;
    for (k = 0; k < 2; k++) {
        o->m_400[k] = 0;
        o->m_408[k] = 0;
        o->m_410[k] = 0;
        o->m_3F8[k] = 0x7000;
        o->m_418[k] = 0x15;
        o->m_420[k] = -0x5B;
        o->m_428[k] = -0xFB;
        o->m_430[k] = 4;
        o->m_438[k] = 1;
        o->m_474[k] = 0;
        o->m_43C[k] = 0;
        o->m_444[k] = 0;
        o->m_310[k] = 0;
    }
    o->m_354 = 1;
    o->m_34C = 0;
    o->m_60 = (int)&D_800C71BC;
    o->m_C5C = 0;
    o->m_C60 = 0;
    memset(o->m_F0, 0, 0x200);
    o->m_45C = 0;
    o->m_458 = 0;
    o->m_460 = 0;
    o->m_464 = 0;
    func_8003FE2C(o, D_800C5E30);
    o->m_358 = 0;
    o->m_308 = 0;
    o->m_308 = func_8006BDDC(__builtin_new(0x458));
    o->m_3E4 = 0;
    o->m_3E0 = 0;
    o->m_3E8 = 0;
    o->m_3F4 = 0;
    o->m_3EC = 0;
    o->m_37C = 0;
    o->m_AC = 0;
    o->m_394 = 0;
    o->m_2F4 = 0;
    o->m_304 = 0;
    o->m_C68 = 1;
    o->m_450 = 0x1000;
    o->m_454 = 0x1000;
    o->m_390 = 0;
    o->m_384 = 0;
    o->m_388 = 0;
    o->m_38C = 0;
    o->m_398 = 0;
    o->m_3F0 = 0;
    o->m_47C = 0;
    o->m_480 = 0;
    {
        u8 *v = (u8 *)__builtin_vec_new(0x660);
        u8 *q = v;

        i = 1;
        do {
            func_8005F358(q);
            q += 0x330;
        } while (--i != -1);
        o->m_2F0 = v;
    }
    o->m_494 = 0;
    o->m_484 = 0;
    o->m_B0 = 0;
    o->m_B4 = 0;
    o->m_2FC = 0;
    return o;
}

void func_80048CF4(int a, int b, int *p, int v) {
    *p = v;
}

static inline int func_80048CFC_is8(void) {
    return D_800D5F40 == 8;
}

void func_80048CFC(Obj27 *o) {
    if (D_800D5F6C == 0) {
        if (o->m_378->m_1E3C) {
            func_800A0248(o->m_378->m_1E3C);
        }
        if (func_80048CFC_is8() && D_800D5FC8 == -1) {
            func_80050850(o->m_378, 0);
            func_800A12C4(&D_800D4898);
        }
        if (func_800A0D48(&D_800D4898)) {
            func_8004B900(o, o->m_B8);
        } else {
            func_8004B844(o, o->m_B8);
        }
    } else {
        func_8004B844(o, o->m_B8);
    }
    o->m_348 = 1;
}

/* The destructor: its members' destructors, last first, then chunk_23's. */
/* The destructor: its members' destructors, last first, then chunk_23's. */
void func_80048DD0(Obj27 *o, int f) {
    Elem27 *e;

    o->m_vtable = D_800C5E50;
    if (o->m_2F0) {
        __builtin_vec_delete(o->m_2F0);
        o->m_2F0 = 0;
    }
    if (o->m_308) {
        func_8006BE10(o->m_308, 3);
        o->m_308 = 0;
    }
    func_800816B4(o->m_C30, 2);
    if (o->m_7A4) {
        e = o->m_7A4 + 3;
        while (o->m_7A4 != e) {
            func_8001D180(--e, 2);
        }
    }
    if (o->m_49C) {
        e = o->m_49C + 2;
        while (o->m_49C != e) {
            func_8001D180(--e, 2);
        }
    }
    func_8003FCF8(o, f);
}

/* Each racer given its tile's slot: the players', the race's, then the others'. */
int func_80048EC4(Obj27 *o) {
    Peer27 *p = func_80078FC4(D_800CBC94, o->m_state);
    int r = VCALL1(o, 20, 1);

    if (r) {
        int n = 1;
        int i;
        Tile27 *t;

        if (o->m_378->m_00 & 0xA8) {
            n = 2;
        }
        i = n - 1;
        do {
            t = (Tile27 *)VCALL1(p, 14, o->m_BC[i]);
            func_8001D1C4(&o->m_49C[i], t->m_A0);
            t->m_F0 = o->m_450;
            t->m_F4 = o->m_454;
            t->m_9C = o->m_43C[i];
            i--;
        } while (i >= 0);
        func_8001D1C4(&D_800CA7D8, func_800891E8(&p->m_30, o->m_BC[0])->m_A0);
        for (i = 2; i >= 0; i--) {
            if (i < n || i == 2) {
                if (i == 2) {
                    t = (Tile27 *)VCALL1(p, 14, 2);
                } else {
                    t = (Tile27 *)VCALL1(p, 14, o->m_C4[i]);
                }
                func_8001D1C4(&o->m_7A4[i], t->m_A0);
                t->m_9C = o->m_444[i];
            }
        }
    }
    return r;
}

int func_800490C8(Obj27 *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = func_8003FE1C(o) != 0;
    }
    return r;
}

// a / b, for constants the original divides at run time
static inline int Ratio27(int a, int b) {
    return a / b;
}

/* The race set up on its stage: the tiles' ids, the voices' banks, the
 * racers' lights and the cameras' fog. */
#ifdef NON_MATCHING
// Written in full, the calls and their arguments as the original's. Group 2o (116 to 56 aligned): `&o->m_BC` in a local (`bc`, the original's $fp) read in both loops, and the tiles' loop counted by a variable of its own (`n`), give the original's frame and spills (p, r and s); each id's base and constant summed in a local first (`b = m_04 + 2`, then `i * m_08 + b`), the five stored in the original's order; the fog's stage index read before the table, and its scaling as `fog <<= 13; fog /= 360;`. The ids' loop takes the grid as `&p->m_30` in its body: loop.c hoists it and CSE makes it a copy of g ($a1), so g itself is allocated late ($s7), as the original (19 aligned). Left: the first light's block has run and c in each other's registers ($a3/$t0; local-alloc ties them at the same priority), and its argument stores scheduled otherwise.
int func_8004911C(Obj27 *o, int f) {
    int r = 0;
    Peer27 *p = func_80078FC4(D_800CBC94, o->m_state);
    int k;

    if (f) {
        k = 0;
        if (o->m_378->m_00 & 0xA8) {
            k = 3;
            if (!D_800D49A4) {
                k = 2;
            }
        }
    } else {
        k = p->m_30.m_28;
    }
    if (func_80044F9C(o, 1, k, 0, 1, 0x16, 0x10)) {
        Grid27 *g = &p->m_30;
        int s = g->m_28;
        int *bc = o->m_BC;
        int i, n;

        for (i = 0; i < 2; i++) {
            Grid27 *h = &p->m_30;

            o->m_CC[i] = i * h->m_08 + h->m_04;
            {
                int b = h->m_04 + 2;

                o->m_D4[i] = i * h->m_08 + b;
            }
            {
                int b = h->m_04 + 3;

                o->m_C4[i] = i * h->m_08 + b;
            }
            {
                int b = h->m_04 + 6;

                o->m_DC[i] = i * h->m_08 + b;
            }
            {
                int b = h->m_04 + 7;

                bc[i] = i * h->m_08 + b;
            }
        }
        o->m_310[0] = func_8006AFEC(__builtin_new(0x20));
        func_8006B098(o->m_310[0], 0x20);
        func_8006B128(o->m_310[0], o->m_D4[0]);
        if (o->m_378->m_00 & 0xA8) {
            o->m_310[1] = func_8006AFEC(__builtin_new(0x20));
            func_8006B098(o->m_310[1], 0x20);
            func_8006B128(o->m_310[1], o->m_D4[1]);
        }
        D_800C9D74 = !D_800D49A0;
        for (n = 0; n < g->m_0C; n++) {
            Slot27 *t = (Slot27 *)func_800891E8(g, bc[n])->m_A0;

            if (D_800C9D74) {
                t->m_44 = Ratio27(0x30000, 36);
            } else {
                t->m_44 = Ratio27(0xC000, 12);
            }
        }
        {
            Race27 *run = o->m_378;
            Cam27 *c = o->m_C70;

            func_8001D760(&D_800CA7D8, c->m_60->m_04, c->m_08 * c->m_10, run->m_10->m_4EC[s],
                          run->m_10->m_4FC[s], run->m_10->m_50C[s], run->m_10->m_51C[s],
                          run->m_10->m_530, c->m_04, c->m_08, c->m_10);
        }
        for (i = 1; i >= 0; i--) {
            Race27 *run = o->m_378;

            func_8001D760(&o->m_49C[i], 0, 0, run->m_10->m_4EC[s], run->m_10->m_4FC[s],
                          run->m_10->m_50C[s], run->m_10->m_51C[s], run->m_10->m_530,
                          o->m_C70->m_04, o->m_C70->m_08, o->m_C70->m_10);
        }
        for (i = 2; i >= 0; i--) {
            func_8001D760(&o->m_7A4[i], 0, 0, 400, 400, 0, 80, 0, 0, 0, 0);
        }
        func_80087900(o->m_78, o->m_378->m_10->m_4EC[s], o->m_378->m_10->m_4E8);
        if (p->m_08 == 6) {
            func_80079648(func_80078FC4(D_800CBC94, o->m_state), func_80069B24, 0);
            r = 1;
            func_80069A88(o->m_9C);
        }
        {
            int k = func_80078FC4(D_800CBC94, o->m_state)->m_30.m_28;
            int fog = o->m_378->m_10->m_51C[k];
            Tile27 *t = func_800891E8(&D_800C886C->m_30, o->m_BC[0]);

            fog <<= 13;
            fog /= 360;
            func_800939CC(o->m_C60, 0, t, fog);
            if (o->m_378->m_00 & 0xA8) {
                func_800939CC(o->m_C60, 1, func_800891E8(&D_800C886C->m_30, o->m_BC[1]), fog);
            }
        }
        func_8008264C();
    }
    if (!r) {
        VCALL(o, 21);
    }
    return r;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_27", func_8004911C);
#endif
