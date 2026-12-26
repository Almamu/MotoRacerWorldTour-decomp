#include "common.h"
#include "langimg/display.h"
#include "langimg/sdf.h"
#include "langimg/timer.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/vrm.h"
#include "langimg/rumble.h"
#include "langimg/racepanel.h"

// A 0x74-byte object, built and torn down in pairs
struct Snd28 {
    u8 m_00[0x74];
};

// The game object
// The game's vtable: the entry at 0xD0
struct VtG28 {
    u8 m_00[0xD0];
    short m_D0;
    short m_D2;
    void (*m_D4)(void *o);
};
// The tables freed with the game (at its 0xC70)
struct Tabs28 {
    u8 m_00[0x28];
    void *m_28;
    void *m_2C;
    void *m_30;
    u8 m_34[0x10];
    int m_44;
    u8 m_48[0xC];
    int m_54;
    u8 m_58[8];
    int m_60;
};
struct Game28 {
    u8 m_00[0x18];
    int m_18;
    u8 m_1C[0x4C];
    VtG28 *m_68;
    u8 m_6C[4];
    int m_70;
    int m_74;
    int m_78;
    int m_7C;
    int m_80;
    u8 m_84[0x18];
    u8 m_9C[0x274];
    void *m_310[2];
    u8 m_318[0x60];
    void *m_378;
    u8 m_37C[0xC0];
    void *m_43C[2];
    void *m_444[3];
    u8 m_450[0x820];
    Tabs28 *m_C70;
};

// A save: its settings, a 0x20-byte block and a 0x14-byte block
struct Blk28 {
    s8 m_00;
    s8 m_01;
    u8 m_02[2];
    int m[9];
};
struct Blk28b {
    int m[5];
};
struct Save28 {
    u8 m_00[4];
    Blk28 m_04;
    Blk28b m_2C;
    u8 m_40[0xA0];
    int m_E0;
    int m_E4;
    u8 m_E8[4];
    int m_EC;
    u8 m_F0[0x2C];
    int m_11C;
    int m_120;
    int m_124;
    u8 m_128[4];
    int m_12C;
};

struct Buf28 {
    void *m_00;
};

extern int D_800CB1BC; // how many times each was constructed
extern int D_800CAFAC;
extern int D_800CAFA8;
extern int gReplayPathPlayed;
extern int D_800CAFB8; // two Snd28: declared small, so its address is an la
extern int D_800CB02C; // the second
extern int gReplayPathRecorded;
extern char *D_800C9E94; // names, by number
extern int D_800C5E2C;
extern int D_800C5E2C_w[] asm("D_800C5E2C"); // the same word, read the other way
// The same word again under a second linker symbol (linker/langimg/undefined_syms_manual.txt):
// not one of the chunk's small globals, so maspsx reads it with lui/lw, as func_80049B9C does
extern int D_800C5E2C_far;
extern char D_800C5E3C[];
extern char D_800C5F2C[];
extern char D_800C5F48[];
extern char D_800C5F4C[];
extern char D_800D4798;
extern char D_800CB1C0;
extern int gCobjetAnims;
extern int D_800D5F6C;
extern int D_800CB2C0; // small
extern int D_800CB2D8;
extern int gModuleRunner;
extern int D_800C4938;
extern int gModels;
extern int D_800CBE90;
extern int D_800CBE94;
extern int D_800D5F30;
extern int D_800D5F34;
extern int gGameTrack;
extern int D_800D5F3C;
extern int gGameMode; // the mode (8 a championship)
extern int D_800D5F44;
extern int D_800D5F4C;
extern int D_800D5F50;
extern int D_800D5F58;
extern int gGameSeats; // a Blk28, declared small
extern int D_800D5F70; // a Blk28b, declared small
extern int D_800D48B8;
// The race's settings (func_8004AFBC)
struct Tab28 {
    u8 m_00[0x18];
    int m_18;
    int m_1C, m_20, m_24; // the settings for the modes 3, 2 and 1
    int m_28[4][2];       // by player: two values
};
struct Ent28 {
    int *m_00[3];
    int *m_0C;
    u8 m_10[4];
    int m_14;
};
struct Lst28 {
    Ent28 *m_00;
};
struct Sel28 {
    int m_00, m_04;
};
struct Row28 {
    u8 m_00[0x14];
    int m_14;
    u8 m_18[4];
};
struct Rows28 {
    u8 m_00[4];
    Row28 *m_04;
};
struct Car28 {
    int m_00, m_04, m_08, m_0C, m_10;
    int m_14[3];
};
struct Cars28 {
    u8 m_00[4];
    Car28 *m_04;
};
extern Tab28 gGameSettings;
extern int gGameSettingsSmall __asm__("gGameSettings"); // declared small: its address one la
extern int D_800D48B0[];
extern int D_800D48B0_la __asm__("D_800D48B0"); // declared small: its address one la
extern int D_800D5FC8;
extern int D_800D5F2C;
extern int D_800D5F48;
extern int D_800D5F54[];
extern int D_800D5F5C[];
extern int D_800D5F54_la __asm__("D_800D5F54");
extern int D_800D5F5C_la __asm__("D_800D5F5C");
extern Rows28 *D_800C6710;
extern Cars28 *D_800C9EEC;
extern char D_800C6440[];
extern "C" {}
// A screen's layout (60 bytes, chunk_29's Sc29)
struct Scr28 {
    u8 m_00[8];
    short m_08[4];
    short m_10[4];
    short m_18[4];
    short m_20[4];
    int m_28[4];
    int m_38; // the kind
};
extern Scr28 D_800C5FF4[];
struct Id28 {
    int m_00;
};
struct IdP28 {
    Id28 *m_00;
};
// The memory display's owner
struct Mem28 {
    u8 m_00[4];
    Game28 **m_04;
    IdP28 *m_08;
};
// The display's vtable: the entry at 0x60
extern int D_800C8DC4;
extern int D_800C8DC8;
extern int gRndSplitLength;
extern char D_800C642C[];
extern "C" {
int func_800B5A1C(void);
int printf(const char *fmt, ...);
int func_8004C02C(Scr28 *o);
int func_8004BF30(Scr28 *o, int x, int y, int z);
void func_8008A134(void *s, int a, int b, int c, int d, int e, int f, int g, int h);
int func_8004A774(Mem28 *o);
}

// The four values of a screen, then a sound set from them
static inline void Show28(Scr28 *e, int n, Game28 *g, void *snd, int f) {
    int a = func_8004BF30(e, n, e->m_20[e->m_38], 0x92);
    int b = func_8004BF30(e, n, e->m_08[e->m_38], 0x3C);
    int c = func_8004BF30(e, n, e->m_10[e->m_38], 0x48);
    int d = func_8004BF30(e, n, e->m_18[e->m_38], 0x7C);

    func_8008A134(snd, g->m_C70->m_44, a, b, c, d, g->m_C70->m_60, g->m_C70->m_54, f);
}

extern int D_800D48BC;
extern int D_800D48C0;

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
int VSync(int mode);
void CModuleKeepDetach(Game28 *g);
void func_80050CA4(void *p);
int func_8004ADB0(void);
int func_8004AFBC(void);
void func_8004B4B0(void);
void func_8004BA04(int a);
void HudFeedDelete(void *p, int f);
void SfxUnloadRace(void);
void ReplayPathInit(void *p);
void ReplayPathDelete(void *p, int f);
void func_8008A06C(Snd28 *s);
void func_8008A0C0(Snd28 *s, int f);
void func_8008A1D0(Snd28 *s);
void func_800A67E8(int a);
void func_8004970C(Game28 *g);
void func_800497AC(Game28 *g);
int func_8004AC78(int k);
int ModuleRunnerPost(void *a, int b, int c, int d, ...);
void func_800544A0(Game28 *g);
void ReplayPathFree(void *p);
void CModuleKeepStop(Game28 *g);
void CModuleKeepDestroy(Game28 *g);
void func_800498E4(Game28 *g);
int func_8004AB7C(Save28 *s);
void func_8004AF0C(int k, int f);
void func_800499B8(Game28 *g);
char *func_800499DC(int i);
void func_80049A24(void);
void func_80049AE8(void);
char *func_80049B9C(int i, int x, int f);
int func_8004AACC(Buf28 *b);
int func_8004AB0C(void);
void func_8004AEDC(void);
void func_8004B480(void);
}

void func_8004970C(Game28 *g) {
    int i;

    DisplaySetVSyncHook(DisplayTableGetDisplay(&gDisplayTable, g->m_18), 0, 0);
    VSync(0);
    RumbleStop((Rumble *)g->m_9C);
    VSync(0);
    for (i = 1; i >= 0; i--) {
        if (g->m_310[i]) {
            HudFeedDelete(g->m_310[i], 3);
            g->m_310[i] = 0;
        }
    }
    CModuleKeepDetach(g);
}

/* The game ended: its race and sounds released, its tables freed, the
 * virtual function at 0xD0, then the globals it had saved put back. */
void func_800497AC(Game28 *g) {
    func_800544A0(g);
    FrustumFree((Frustum *)&gFrustumSmall);
    ReplayPathFree(&gReplayPathPlayed);
    ReplayPathFree(&gReplayPathRecorded);
    if (g->m_C70->m_30) {
        delete[] (u8 *)g->m_C70->m_30;
        g->m_C70->m_30 = 0;
    }
    if (g->m_C70->m_2C) {
        delete[] (u8 *)g->m_C70->m_2C;
        g->m_C70->m_2C = 0;
    }
    if (g->m_C70->m_28) {
        delete[] (u8 *)g->m_C70->m_28;
        g->m_C70->m_28 = 0;
    }
    g->m_68->m_D4((u8 *)g + g->m_68->m_D0);
    CModuleKeepStop(g);
    gCobjetAnims = g->m_70;
    D_800C4938 = g->m_74;
    gModels = g->m_78;
    D_800CBE90 = g->m_7C;
    D_800CBE94 = g->m_80;
}

void func_800498E4(Game28 *g) {
    int i;

    for (i = 1; i >= 0; i--) {
        if (g->m_43C[i]) {
            operator delete(g->m_43C[i]);
            g->m_43C[i] = 0;
        }
    }
    for (i = 2; i >= 0; i--) {
        if (g->m_444[i]) {
            operator delete(g->m_444[i]);
            g->m_444[i] = 0;
        }
    }
    gCobjetAnims = g->m_70;
    D_800C4938 = g->m_74;
    gModels = g->m_78;
    D_800CBE90 = g->m_7C;
    D_800CBE94 = g->m_80;
    CModuleKeepDestroy(g);
}

void func_800499B8(Game28 *g) {
    func_80050CA4(g->m_378);
}

char *func_800499DC(int i) {
    sprintf(&D_800D4798, D_800C5E3C, *(char **)((u8 *)&D_800C9E94 + (i << 2)), D_800C5E2C);
    return &D_800D4798;
}

/* The static objects destroyed, the last time. */
void func_80049A24(void) {
    if (--D_800CAFA8 == 0) {
        Snd28 *b = (Snd28 *)&D_800CAFB8;

        if (b) {
            Snd28 *p = (Snd28 *)&gReplayPathRecorded;

            while (p != b) {
                p--;
                func_8008A0C0(p, 2);
            }
        }
    }
    if (--D_800CAFAC == 0) {
        ReplayPathDelete(&gReplayPathRecorded, 2);
    }
    if (--D_800CB1BC == 0) {
        ReplayPathDelete(&gReplayPathPlayed, 2);
    }
}

/* The static objects constructed, the first time. */
void func_80049AE8(void) {
    if (++D_800CB1BC == 1) {
        ReplayPathInit(&gReplayPathPlayed);
    }
    if (++D_800CAFAC == 1) {
        ReplayPathInit(&gReplayPathRecorded);
    }
    if (++D_800CAFA8 == 1) {
        Snd28 *p = (Snd28 *)&D_800CAFB8;
        int i;

        for (i = 1; i != -1; i--) {
            func_8008A06C(p);
            p++;
        }
    }
}

char *func_80049B9C(int i, int x, int f) {
    char *fmt = D_800C5F2C;
    char **name = (char **)((u8 *)&D_800C9E94 + (i << 2));
    int w = D_800C5E2C_far;
    char *s = f == 1 ? D_800C5F48 : D_800C5F4C;

    sprintf(&D_800CB1C0, fmt, *name, w, s, 0x73);
    return &D_800CB1C0;
}

#ifdef NON_MATCHING
// A class's name and its vtable, as the loader's table has them (0x24 bytes)
struct Cls28 {
    char m_name[0x20];
    void *m_vt;
};
// The eleven classes, copied as one
struct Clss28 {
    Cls28 m_e[11];
};
// A string of n bytes, copied as a block (byte-aligned: lwl/lwr)
template <int N> struct Str28 {
    char m_c[N];
};
// A vtable's entry: the this offset and the function
struct VtE28 {
    short m_delta;
    short m_index;
    void (*m_func)(void *o, int f);
};
struct VtC28 {
    VtE28 m_e[2];
};
// The objects whose vtables the table takes: the vtable at 0x34, 0x50 or 8
struct Ob34 {
    u8 m_00[0x34];
    VtC28 *m_vt;
};
struct Ob50 {
    u8 m_00[0x50];
    VtC28 *m_vt;
};
struct Ob08 {
    u8 m_00[8];
    VtC28 *m_vt;
};
// The game's two blocks
struct BlkL28 {
    u8 *m_00;
    u8 *m_04;
};
struct Ld28 {
    int m_00;
    BlkL28 *m_04;
};
struct Pair28 {
    void *m_00;
    void *m_04;
};
extern char D_800C5F50[], D_800C5F5C[], D_800C5F68[], D_800C5F74[], D_800C5F84[], D_800C5F8C[],
    D_800C5F98[], D_800C5FAC[], D_800C5FC0[], D_800C5FD0[], D_800C5FE0[];
// cobjet.h's vtables (cobjet.h isn't included: this chunk's own declarations clash with it)
extern int gCobjetVFontsVtable[] __asm__("_vt.12CobjetVFonts");
extern int gCobjetHudVtable[] __asm__("_vt.9CobjetHud");
extern int gCobjet2dVFontsVtable[] __asm__("_vt.14Cobjet2dVFonts");
extern int D_800C5E0C, gSkidMarks, gSceneSounds, D_800C9F30, D_800C89F8, D_800CBDB8, D_800CBD50,
    D_800C89FC, D_800C8A00, D_800C5F28, gTrackVis;
char *func_800499DC_3(int i, int x, int f) asm("func_800499DC");
void *CobjetCtor28(void *o) asm("__6Cobjet");
void CNameCtor28(void *o) asm("__5CName");
extern "C" {
void func_800200E4(void);
void RaceLoadSounds(void);
// canim.h's, untyped (canim.h comes with cobjet.h, which this chunk doesn't include)
extern int gCanimMoveVtable __asm__("_vt.9CanimMove");
void *CanimVertexInit(void *o) __asm__("__11CanimVertex");
void CanimBaseInit(void *o);
void *CanimSideInit(void *o) __asm__("__9CanimSide");
void *CanimMoveCameraInit(void *o) __asm__("__15CanimMoveCamera");
void *CobjetCameraMotionInit(void *o) __asm__("__18CobjetCameraMotion"); // cobjet.h's, untyped
void *MotoHumainInit(void *o) __asm__("__16CobjetMotoHumain");           // bike.h's, untyped
void *CobjetLightMotionInit(void *o) __asm__("__17CobjetLightMotion");   // cobjet.h's, untyped
void func_800A1B54(void);
int func_80049C14(Ld28 *l);
void *__builtin_new(unsigned int n);
void memset28(void *p, int c, unsigned int n) asm("memset");
void *memset(void *p, int c, unsigned int n);
}

#define DEL28(o) \
    if (o) { \
        (o)->m_vt->m_e[1].m_func((char *)(o) + (o)->m_vt->m_e[1].m_delta, 3); \
    }
#define CLS28(e, s, n, v) \
    memset(&(e), 0, sizeof(Cls28)); \
    *(Str28<n> *)(e).m_name = *(Str28<n> *)(s); \
    memset28((e).m_name + (n), 0, 0x20 - (n)); \
    (e).m_vt = (v);

/* Equivalent, 7 off aligned (two opcode runs out of place): every
 * call, load and store is the original's, frame and spills included. Left:
 * the pair's memset arguments are scheduled first in the variables' block,
 * where the original sets them (and &vars in $s2) just before the second
 * block's pointer is reloaded, and &p and &vars swap $s0 and $s2. The
 * class names are byte copies from the strings in .data plus memsets (the
 * original's `char m_name[0x20] = "..."` initializers, whose literals are in
 * the disassembled .data): the element's clear through a memset returning
 * void * and the tail's through one returning void gave the original's $v0
 * and $v1. o11 is declared first: global alloc ties o1 and o11 (5 references
 * over 214 insns each) and takes the lower pseudo first, and the original
 * has o11 in $s7, o1 in $fp. */
/* The level's loader: each class's vtable taken from a made object (then
 * deleted), the 51 variables it may set, and the level read. */
int func_80049C14(Ld28 *l) {
    Clss28 cls;
    int ok = 0;
    u8 *a = l->m_04->m_00;
    u8 *b = l->m_04->m_04;

    VrmLoad(func_800499DC_3(gGameTrack, gGameMode, D_800D5F3C));
    func_800200E4();
    RaceLoadSounds();
    func_80049B9C(gGameTrack, gGameMode, D_800D5F3C);
    {
        Ob50 *o11; // first: its pseudo before o1's (above)
        Ob34 *o1 = (Ob34 *)CanimVertexInit(__builtin_new(0x4C));
        Ob34 *o2;
        Ob34 *o3;
        Ob34 *o4;
        Ob50 *o5;
        Ob50 *o6;
        Ob50 *o7;
        Ob50 *o8;
        Ob50 *o9;
        Ob08 *o10;

        {
            Ob34 *p = (Ob34 *)__builtin_new(0x9C);

            CanimBaseInit(p);
            p->m_vt = (VtC28 *)&gCanimMoveVtable;
            p->m_00[0x94] = 0;
            o2 = p;
        }
        o3 = (Ob34 *)CanimSideInit(__builtin_new(0x48));
        o4 = (Ob34 *)CanimMoveCameraInit(__builtin_new(0xA0));
        o5 = (Ob50 *)CobjetCtor28(__builtin_new(0x54));
        {
            Ob50 *p = (Ob50 *)__builtin_new(0x64);

            CobjetCtor28(p);
            p->m_vt = (VtC28 *)gCobjetHudVtable;
            o6 = p;
        }
        o7 = (Ob50 *)CobjetCameraMotionInit(__builtin_new(0x60));
        o8 = (Ob50 *)MotoHumainInit(__builtin_new(0x5D4));
        {
            Ob50 *p = (Ob50 *)__builtin_new(0x5C);

            CobjetCtor28(p);
            p->m_vt = (VtC28 *)gCobjetVFontsVtable;
            *(int *)&p->m_00[0x54] = 0;
            *(int *)&p->m_00[0x58] = 0;
            o9 = p;
        }
        {
            Ob08 *p = (Ob08 *)__builtin_new(0x14);

            CNameCtor28(p);
            p->m_vt = (VtC28 *)gCobjet2dVFontsVtable;
            *(int *)&p->m_00[0xC] = 0;
            *(int *)&p->m_00[0x10] = 0;
            o10 = p;
        }
        o11 = (Ob50 *)CobjetLightMotionInit(__builtin_new(0x58));
        {
            Clss28 t;

            CLS28(t.m_e[0], D_800C5F50, 12, o1->m_vt);
            CLS28(t.m_e[1], D_800C5F5C, 10, o3->m_vt);
            CLS28(t.m_e[2], D_800C5F68, 10, o2->m_vt);
            CLS28(t.m_e[3], D_800C5F74, 16, o4->m_vt);
            CLS28(t.m_e[4], D_800C5F84, 7, o5->m_vt);
            CLS28(t.m_e[5], D_800C5F8C, 10, o6->m_vt);
            CLS28(t.m_e[6], D_800C5F98, 19, o7->m_vt);
            CLS28(t.m_e[7], D_800C5FAC, 17, o8->m_vt);
            CLS28(t.m_e[8], D_800C5FC0, 13, o9->m_vt);
            CLS28(t.m_e[9], D_800C5FD0, 15, o10->m_vt);
            CLS28(t.m_e[10], D_800C5FE0, 18, o11->m_vt);
            cls = t;
        }
        DEL28(o1);
        DEL28(o3);
        DEL28(o2);
        DEL28(o4);
        DEL28(o5);
        DEL28(o6);
        DEL28(o7);
        DEL28(o8);
        DEL28(o9);
        DEL28(o10);
        DEL28(o11);
    }
    {
        void *vars[51] = {
            a + 0x74,    a + 0x78,      a + 0x70,    a + 0x7C,    a + 0x80,    a + 0xC6C,
            a + 0xC70,   a + 0x6C,      a + 0x3E0,   a + 0x3E4,   a + 0x3E8,   &D_800C5E0C,
            &gSkidMarks, &gSceneSounds, &D_800C9F30, a + 0x378,   a + 0x458,   a + 0x45C,
            a + 0x84,    &gRacePanel,   &D_800C89F8, &D_800CBDB8, &D_800CBD50, &D_800C89FC,
            &D_800C8A00, a + 0xC64,     a + 0x498,   a + 0xC60,   a + 0x3EC,   a + 0x37C,
            a + 0x3F4,   a + 0x390,     a + 0x388,   a + 0x38C,   a + 0x398,   a + 0x460,
            a + 0x464,   a + 0x494,     a + 0x484,   b + 0x78,    b + 0x7C,    b + 0xA0,
            b + 0x70,    b + 0x144,     a + 0xB0,    a + 0xB4,    a + 0x2FC,   &D_800C5F28,
            &gTrackVis,  a + 0x3B8,     a + 0xAC,
        };
        void **pv = vars;
        Pair28 p = {a + 0x47C, a + 0x480};

        if (!(gTimerNowWord & 0x40000000)) {
            RECT r;

            r.x = 0;
            r.y = 0;
            r.w = 0x200;
            r.h = 0x200;
            ClearImage(&r, 0, 0, 0);
        }
        if ((l->m_00 = SdfLoad(&D_800CB1C0, pv, 0x33, (SdfClass *)&cls, 0xB, (SdfExport *)&p, 1)) !=
            0) {
            ok = 1;
        }
    }
    func_800A1B54();
    return ok;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_28", func_80049C14);
#endif

/* The free memory shown: D_800C5FF4 through an 8-byte alias (the index scaled before the
 * table's address), the margin 16 in a local, t scaled in a statement of its own (it then
 * takes $v0, and D_800C8DC8 loads after it is added) and the vtable's function returning an
 * int. */
extern u8 D_800C5FF4s[8] __asm__("D_800C5FF4");
int func_8004A774(Mem28 *o) {
    Scr28 *e = &((Scr28 *)D_800C5FF4s)[gGameTrack];
    Game28 *g = *o->m_04;
    int n, s;
    int m = 16;
    DisplayVtEntry *v;

    e->m_38 = DisplayTableGetDisplay(&gDisplayTable, o->m_08->m_00->m_00)->m_screens.m_layout;
    n = func_800B5A1C() - m;
    s = g->m_C70->m_44 << 2;
    if (e->m_38) {
        s = g->m_C70->m_44 << 3;
    }
    {
        int t = func_8004C02C(e);
        t = t * 281 / 256;
        printf(D_800C642C, (u32)(D_800C8DC4 - m - n + t + s + D_800C8DC8 + 0x3FF) >> 10);
    }
    n -= s;
    Show28(e, n, g, &D_800CAFB8, 0);
    gRndSplitLength = 80;
    if (e->m_38) {
        Show28(e, n, g, &D_800CB02C, 1);
        gRndSplitLength = 190;
    }
    n = func_800B5A1C() - m;
    v = gDisplay->m_vt; // entry 12: the packets' buffer allocated
    v[12].m_func((char *)gDisplay + v[12].m_delta, (n / 2) & ~3);
    return 1;
}

int func_8004AACC(Buf28 *b) {
    func_800A67E8(0);
    free(b->m_00);
    SfxUnloadRace();
    return 1;
}

int func_8004AB0C(void) {
    Display *d;

    func_8008A1D0((Snd28 *)&D_800CAFB8);
    func_8008A1D0((Snd28 *)&D_800CB02C);
    func_8004BA04(0);
    VrmFree();
    d = gDisplay;
    ((int (*)(void *))d->m_vt[13].m_func)((u8 *)d + d->m_vt[13].m_delta); // freed
    return 1;
}

/* A save's settings copied out. */
int func_8004AB7C(Save28 *s) {
    int r = 0;

    if (s) {
        D_800D5F44 = s->m_12C;
        gGameTrack = s->m_E0;
        D_800D5F34 = s->m_11C;
        gGameMode = s->m_E4;
        D_800D5F3C = s->m_EC;
        r = 1;
        D_800D5F30 = s->m_120;
        D_800D5F4C = s->m_124;
        D_800D5F50 = s->m_04.m_00;
        D_800D5F58 = s->m_04.m_01;
        *(Blk28 *)&gGameSeats = s->m_04;
        *(Blk28b *)&D_800D5F70 = s->m_2C;
    }
    return r;
}

/* A demo set up for k: the settings reset, then three of chunk_25's items. */
int func_8004AC78(int k) {
    gGameTrack = k;
    D_800D5F6C = 2;
    D_800D5F44 = 1;
    D_800D5F34 = 0;
    gGameMode = 7;
    D_800D5F3C = 0;
    D_800D5F30 = 0;
    D_800D5F4C = 0;
    D_800D5F50 = 0;
    D_800D5F58 = 0;
    D_800CB2C0 = 0;
    ModuleRunnerPost(&gModuleRunner, 1, -1, 8, &D_800CB2D8, 0x10, 0x12, 0);
    ModuleRunnerPost(&gModuleRunner, 2, -1, 2, 0x10, 2, &D_800CB2C0, 7);
    ModuleRunnerPost(&gModuleRunner, 2, -1, 2, 0x12, 1, &D_800CB2C0, 0);
    return 1;
}

extern int D_800D5F60;
extern int D_800D48A8[];  // the state by player (Tab28's 0x0C)
extern int gGameChamps[]; // the championships' progress, 20 bytes each
extern "C" {}

#ifdef NON_MATCHING
// The loads, stores and calls are the original's. Left: GCC schedules the state's load from
// D_800D48A8 (and the index's load from the block) first, above the zero stores, where the
// original loads the five fields in their stores' order and the state after the store to
// D_800D5F3C, as if that load could alias the stores. Reads in place, through the
// block's address, a volatile load and a 15-minute permuter run didn't change it. Three stores
// in do { } while (0) (tools/sweep.py dowhile, run three times) gave the five loads' registers
// and the call's arguments (13 off, from 38). The state table declared 8 bytes long (-G8 small
// data, the index added before the address as the original) and four stores in do { } while
// (0)s (every combination of the eight tried): 11 off; left: the index's shift and the table's
// address, which the original schedules among the stores.
extern int D_800D48A8s[2] __asm__("D_800D48A8");
/* The race's settings taken from the cards' block, then the card set up
 * by the state. */
int func_8004ADB0(void) {
    Tab28 *t = (Tab28 *)&gGameSettingsSmall;
    int a = *(int *)((u8 *)t + 4);
    int b = *(int *)((u8 *)t + 0xD0);
    int c = *(int *)((u8 *)t + 0xD4);
    int d = *(int *)((u8 *)t + 0x38);
    int k = *(int *)((u8 *)t + 8);

    D_800D5F6C = 0;
    D_800D5F60 = 0;
    do {
        D_800D5F30 = a;
    } while (0);
    do {
        D_800D5F50 = b;
    } while (0);
    do {
        D_800D5F54_la = c;
    } while (0);
    do {
        D_800D5F58 = d;
    } while (0);
    D_800D5F3C = k;
    D_800D5F4C = 0;
    gGameMode = D_800D48A8s[k];
    if (gGameMode == 4) {
        func_800A1110((GameState *)&gGameStateSmall);
    } else if (gGameMode == 8) {
        int n = *(int *)((u8 *)t + 0x78);

        do {
            GameStateChampChoose((GameState *)&gGameStateSmall, n, gGameChamps[n * 5]);
        } while (0);
    } else if (k == 1) {
        GameStateClearPoints((GameState *)&gGameStateSmall);
        func_800A1248((GameState *)&gGameStateSmall);
    }
    func_800A1268((GameState *)&gGameStateSmall);
    return 1;
}
#else
INCLUDE_ASM("asm/langimg/nonmatchings/chunk_28", func_8004ADB0);
#endif

void func_8004AEDC(void) {
    if (func_8004ADB0()) {
        func_8004B480();
    }
}

/* The state from a key. */
void func_8004AF0C(int k, int f) {
    switch (k) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        gGameMode = 7;
        break;
    case 11:
    case 12:
        if (f) {
            D_800D48BC = k;
        }
        gGameMode = 2;
        break;
    case 13:
        gGameMode = 0;
        break;
    case 14:
    case 15:
        if (f) {
            D_800D48C0 = k;
        }
        gGameMode = 1;
        break;
    case 16:
    case 17:
        if (f) {
            D_800D48B8 = k;
        }
        gGameMode = 3;
        break;
    }
}

int func_8004AFBC(void) {
    Tab28 *t = (Tab28 *)&gGameSettingsSmall;
    int ok = 1;

    if (gGameMode == 8) {
        Lst28 *l = (Lst28 *)ChampionshipCurrent();
        Sel28 *c = (Sel28 *)ChampProgressCurrent();
        Ent28 *e = &l->m_00[c->m_00];

        if (D_800D5FC8 == -1) {
            gGameTrack = e->m_0C[c->m_04];
            D_800D5F34 = l->m_00[c->m_00].m_14;
            D_800D5F50 = D_800D5F58;
            D_800D5F4C = e->m_00[D_800D5F30][c->m_04];
        } else {
            switch (D_800D5FC8) {
            case 2:
                gGameTrack = 16;
                break;
            case 5:
                gGameTrack = 13;
                break;
            case 6:
                gGameTrack = 14;
                break;
            case 7:
                gGameTrack = 11;
                break;
            case 8:
                gGameTrack = 17;
                break;
            case 9:
                gGameTrack = 15;
                break;
            case 10:
                gGameTrack = 12;
                break;
            }
            func_8004AF0C(gGameTrack, 0);
            D_800D5F50 = 0;
            D_800D5F58 = 0;
            D_800D5F34 = 0;
            D_800D5F4C = 0;
        }
        D_800D5F44 = D_800C6710->m_04[gGameTrack].m_14;
    } else if (gGameMode == 4) {
        Car28 *k = &D_800C9EEC->m_04[D_800D5F2C];

        gGameTrack = k->m_04;
        D_800D5F34 = k->m_00;
        D_800D5F58 = D_800D5F50 = k->m_0C;
        D_800D5F44 = k->m_10;
        D_800D5F48 = k->m_08;
        D_800D5F4C = k->m_14[D_800D5F30];
    } else {
        int n, i;
        int *p, *q;

        func_800A1268((GameState *)&gGameStateSmall);
        if (D_800D5F3C == ok) {
            func_8004AF0C(t->m_18, 1);
        }
        if (!gGameMode) {
            gGameTrack = 13;
            D_800D5F50 = 0;
        } else if (gGameMode == 2) {
            D_800D5F50 = 0;
            gGameTrack = t->m_20;
        } else if (gGameMode == ok) {
            D_800D5F50 = 0;
            gGameTrack = t->m_24;
        } else if (gGameMode == 3) {
            D_800D5F50 = 0;
            gGameTrack = t->m_1C;
        } else {
            gGameTrack = *(int *)((u8 *)&D_800D48B0_la + (D_800D5F3C << 2));
        }
        i = 0;
        if (gGameTrack == 0 || gGameTrack == 2 || gGameTrack == 3 || gGameTrack == 4 ||
            gGameTrack == 5 || gGameTrack == 11 || gGameTrack == 12 || gGameTrack == 13) {
            i = 1;
        }
        D_800D5F34 = t->m_28[D_800D5F3C][i];
        if (gGameMode == 9) {
            D_800D5F44 = 1;
        } else {
            D_800D5F44 = D_800C6710->m_04[gGameTrack].m_14;
        }
        n = 1;
        p = &D_800D5F5C_la;
        q = &D_800D5F54_la;
        do {
            *p-- = *q--;
        } while (--n >= 0);
    }
    {
        int c = D_800D5F44;
        int r;

        if (c > 0) {
            r = 8;
            if (c < 9) {
                r = c;
            }
        } else {
            r = 1;
        }
        D_800D5F44 = r;
    }
    if ((u32)(gGameTrack - 11) < 7 && D_800D5F34 == 1) {
        D_800D5F34 = 0;
    }
    if (ok) {
        D_800C5E2C_far = (int)(D_800D5F34 == 1 ? D_800C6440 : D_800C5F4C);
    }
    return 1;
}

// The word after its jump table
extern "C" const int D_800B7544 __attribute__((section(".rodata"))) = 0;

void func_8004B480(void) {
    if (func_8004AFBC()) {
        func_8004B4B0();
    }
}
