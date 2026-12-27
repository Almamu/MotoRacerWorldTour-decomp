#include "common.h"

/* A file of the race module's (docs/source_files.md): from func_80049B9C (the
 * old chunk_28's tail) to func_8004C184, after func_8004BEE0, its static
 * initializer. Its data is 0x800C5F28-0x800C6518, its vtables last. */
#include "match.h"
#include "langimg/font.h"
#include "psyq.h"
#include "langimg/display.h"
#include "langimg/screen.h"
#include "langimg/vecmath.h"
#include "langimg/strutil.h"
#include "langimg/loading.h"
#include "langimg/timer.h"
#include "langimg/gamestate.h"
#include "langimg/cobjet.h"
#include "langimg/mr3.h"
#include "langimg/vtable.h"
#include "langimg/sdf.h"
#include "langimg/frustum.h"
#include "langimg/vrm.h"
#include "langimg/rumble.h"
#include "langimg/racepanel.h"

void MatRotationYV(MATRIX *m, MATRIX *s) __asm__("MatRotationY");

// Codegen: these match only declared void (their results unused;
// vecmath.h returns the vector)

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
extern int D_800C6508;             // a vtable
// module.h's gModuleRunner declared small (an int): its address is one la, as chunk_26's
extern int gModuleRunnerS __asm__("gModuleRunner");
extern int D_800D5FCC;
void CobjetDtor29(void *o, int f) asm("_._6Cobjet");
void CNameDtor29(void *o, int f) asm("_._5CName");
int func_8004B480_r(void) asm("func_8004B480"); // its result read (the definition is void)
int func_8004B900(int a, int b);
void func_8004BEE0(void);
int func_8004C0E4(void);
int func_8004C0EC(void);
int func_8004C0F4(void);
int func_8004C0FC(void);
void func_8004C184(Named29 *o, int f);
void func_8004C3FC(Tab29 *t, int i, int a, int b, int c);
void func_8004C420(Tab29 *t, int i, int v);
// A player's state
struct Ply29 {
    MATRIX m_00; // its view
    u8 m_20[0xD8];
    Vector3 m_F8; // where it looks from
    u8 m_104[0x18];
    Vector3 m_11C;
    u8 m_128[0x18];
    int m_140;
    int m_144;
    u8 m_148[8]; // with m_150, a vector (func_8004CEFC)
    int m_150;
    int m_154; // a choice, 0 to 5
    u8 m_158[0x38];
    int m_190;
};
// An entry's m_28, its m_31C and its two flag bytes at 0x188 as one, as chunk_29 reads them
#define LP29(e) ((Lp29 *)(e)->m_28)
#define VIEW29(e) ((int *)(e)->m_31C)
#define FLAGS188_29(e) (*(u16 *)&(e)->m_188)
struct Lp29 {
    u8 m_00[0xC];
    s8 m_0C;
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
extern int *D_800CB2F8;
extern char *D_800C9E94; // a table of names
extern char D_800D4798;
extern int D_800CB2C0;
char *strcat(char *d, const char *s);
void func_80054744(CModuleMr3 *g, char *s, int t, int i, int a, int c, int d);
int func_8004C1BC(CModuleMr3 *g, int i, int k);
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
void CockpitResetPose(int *a, RaceEntry *b);
void *func_8008C500(int a, CModuleMr3 *g, int b, RaceEntry *k, void *e);
void *func_8008C678(int a, CModuleMr3 *g, Vector3 *v, int n);
void func_8008BCB0(void *c, Ply29 *p, Body29 *m, RaceEntry *b, Vector3 *v, CModuleMr3 *g);
int func_8004CB5C(CModuleMr3 *g, int i);
void func_8004F0C4(CModuleMr3 *g, int i);
void func_80078280(Ply29 *p);
void func_8004C4E4(CModuleMr3 *g, int i, int c);
void func_8004C764(CModuleMr3 *g, int i);
void func_8004C38C(CModuleMr3 *g);
void func_8004C7EC(CModuleMr3 *g);
char *func_8004B96C(int k);
void func_8004C430(CModuleMr3 *g, int i);
void func_8004CD5C(CModuleMr3 *g, int i);
void func_8004CEFC(CModuleMr3 *g, int i);
void func_80078458(Ply29 *p, Vector3 *at);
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
void func_8004C870(CModuleMr3 *g, int i, RaceEntry *b);
extern int D_800CB3BC;
int func_80052120(int a);
int func_8004C9D0(CModuleMr3 *g, int i);
}

extern "C" {
// A player of the race (8 bytes)
struct Seat29 {
    u8 m_00; // its colour
    u8 m_01[3];
    int m_04; // 1 a player, 3 a computer's, 2 a ghost, 0 none
};
extern Seat29 gGameSeats[1]; // 5 of them, declared 8 bytes long (-G8: the index added first)
extern u8 D_800D5F50[8];     // a colour by seat, 4 bytes each, declared 8 bytes long
extern int D_800CB2C4, D_800CB2C8, D_800CB2CC;
extern int D_800D5F34, gGameTrack, D_800D5F3C, gGameMode, D_800D5F44, D_800D5F48;
int func_80050E88(int i);
int func_8004B4B0(void);
}

extern "C" {
// chunk_31's copy of cobjet.h's MatRotationSV (docs/decomp.md, "Renaming")
void MatRotationSV_31(void *a, short *v);
void func_8004D300(CModuleMr3 *g, int i);
}

// What the code from func_80049B9C to func_8004B480 (the old chunk_28's tail) declares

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

extern int D_800CB1BC;   // how many times each was constructed
extern int D_800CAFB8;   // two Snd28: declared small, so its address is an la
extern int D_800CB02C;   // the second
extern char *D_800C9E94; // names, by number
extern int D_800C5E2C;
extern int D_800C5E2C_w[] asm("D_800C5E2C"); // the same word, read the other way
// The same word again under a second name: not one of the chunk's small globals, so maspsx
// reads it with lui/lw, as func_80049B9C does
extern int D_800C5E2C_far;
SECOND_NAME("D_800C5E2C_far", "D_800C5E2C");
extern char D_800C5F2C[];
extern char D_800C5F48[];
extern char D_800C5F4C[];
extern char D_800D4798;
extern char D_800CB1C0;
extern int D_800D5F6C;
extern int D_800CB2C0; // small
extern int D_800CB2D8;
extern int gModuleRunner_28 asm("gModuleRunner");
extern int D_800D5F30;
extern int D_800D5F34;
extern int gGameTrack;
extern int D_800D5F3C;
extern int gGameMode; // the mode (8 a championship)
extern int D_800D5F44;
extern int D_800D5F4C;
extern int D_800D5F50_28 asm("D_800D5F50");
extern int D_800D5F58;
extern int gGameSeats_28 asm("gGameSeats"); // a Blk28, declared small
extern int D_800D5F70;                      // a Blk28b, declared small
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
int func_8004C02C_28(Scr28 *o) asm("func_8004C02C");
int func_8004BF30_28(Scr28 *o, int x, int y, int z) asm("func_8004BF30");
void func_8008A134(void *s, int a, int b, int c, int d, int e, int f, int g, int h);
int func_8004A774(Mem28 *o);
}

// The four values of a screen, then a sound set from them
static inline void Show28(Scr28 *e, int n, Game28 *g, void *snd, int f) {
    int a = func_8004BF30_28(e, n, e->m_20[e->m_38], 0x92);
    int b = func_8004BF30_28(e, n, e->m_08[e->m_38], 0x3C);
    int c = func_8004BF30_28(e, n, e->m_10[e->m_38], 0x48);
    int d = func_8004BF30_28(e, n, e->m_18[e->m_38], 0x7C);

    func_8008A134(snd, g->m_C70->m_44, a, b, c, d, g->m_C70->m_60, g->m_C70->m_54, f);
}

extern int D_800D48BC;
extern int D_800D48C0;

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
int func_8004ADB0(void);
int func_8004AFBC(void);
void func_8004B4B0_28(void) asm("func_8004B4B0");
void func_8004BA04(int a);
void SfxUnloadRace(void);
void func_8008A1D0(Snd28 *s);
void func_800A67E8(int a);
int func_8004AC78(int k);
int ModuleRunnerPost_28(void *a, int b, int c, int d, ...) asm("ModuleRunnerPost");
int func_8004AB7C(Save28 *s);
void func_8004AF0C(int k, int f);
char *func_800499DC(int i);
int func_8004AACC(Buf28 *b);
int func_8004AB0C(void);
void func_8004AEDC(void);
void func_8004B480(void);
}

char *func_80049B9C(int i, int x, int f) {
    char *fmt = D_800C5F2C;
    char **name = (char **)((u8 *)&D_800C9E94 + (i << 2));
    int w = D_800C5E2C_far;
    char *s = f == 1 ? D_800C5F48 : D_800C5F4C;

    sprintf(&D_800CB1C0, fmt, *name, w, s, 0x73);
    return &D_800CB1C0;
}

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
void *CanimVertexInit_28(void *o) __asm__("__11CanimVertex");
void CanimBaseInit_28(void *o) asm("CanimBaseInit");
void *CanimSideInit_28(void *o) __asm__("__9CanimSide");
void *CanimMoveCameraInit_28(void *o) __asm__("__15CanimMoveCamera");
void *CobjetCameraMotionInit_28(void *o) __asm__("__18CobjetCameraMotion"); // cobjet.h's, untyped
void *MotoHumainInit(void *o) __asm__("__16CobjetMotoHumain");              // bike.h's, untyped
void *CobjetLightMotionInit_28(void *o) __asm__("__17CobjetLightMotion");   // cobjet.h's, untyped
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

/* The class names are byte copies from the strings in .data plus memsets
 * (the original's `char m_name[0x20] = "..."` initializers, whose literals
 * are in the disassembled .data): the element's clear through a memset
 * returning void * and the tail's through one returning void gave the
 * original's $v0 and $v1. o11 is declared first: global alloc ties o1 and
 * o11 (5 references over 214 insns each) and takes the lower pseudo first,
 * and the original has o11 in $s7, o1 in $fp. The export is an array of one
 * (SdfLoad takes a list and its count, as for the variables and the
 * classes): as an array its initializer starts with a clobber, which keeps
 * the element's memset arguments where the original has them (group D105). */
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
        Ob34 *o1 = (Ob34 *)CanimVertexInit_28(__builtin_new(0x4C));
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

            CanimBaseInit_28(p);
            p->m_vt = (VtC28 *)&gCanimMoveVtable;
            p->m_00[0x94] = 0;
            o2 = p;
        }
        o3 = (Ob34 *)CanimSideInit_28(__builtin_new(0x48));
        o4 = (Ob34 *)CanimMoveCameraInit_28(__builtin_new(0xA0));
        o5 = (Ob50 *)CobjetCtor28(__builtin_new(0x54));
        {
            Ob50 *p = (Ob50 *)__builtin_new(0x64);

            CobjetCtor28(p);
            p->m_vt = (VtC28 *)gCobjetHudVtable;
            o6 = p;
        }
        o7 = (Ob50 *)CobjetCameraMotionInit_28(__builtin_new(0x60));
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
        o11 = (Ob50 *)CobjetLightMotionInit_28(__builtin_new(0x58));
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
        Pair28 p[1] = {{a + 0x47C, a + 0x480}};

        if (!(gTimerNowWord & 0x40000000)) {
            RECT r;

            r.x = 0;
            r.y = 0;
            r.w = 0x200;
            r.h = 0x200;
            ClearImage(&r, 0, 0, 0);
        }
        if ((l->m_00 = SdfLoad(&D_800CB1C0, pv, 0x33, (SdfClass *)&cls, 0xB, (SdfExport *)p, 1)) !=
            0) {
            ok = 1;
        }
    }
    func_800A1B54();
    return ok;
}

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
        int t = func_8004C02C_28(e);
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
        D_800D5F50_28 = s->m_04.m_00;
        D_800D5F58 = s->m_04.m_01;
        *(Blk28 *)&gGameSeats_28 = s->m_04;
        *(Blk28b *)&D_800D5F70 = s->m_2C;
    }
    return r;
}

/* A demo set up for k: the settings reset, then three of chunk_24's items. */
int func_8004AC78(int k) {
    gGameTrack = k;
    D_800D5F6C = 2;
    D_800D5F44 = 1;
    D_800D5F34 = 0;
    gGameMode = 7;
    D_800D5F3C = 0;
    D_800D5F30 = 0;
    D_800D5F4C = 0;
    D_800D5F50_28 = 0;
    D_800D5F58 = 0;
    D_800CB2C0 = 0;
    ModuleRunnerPost_28(&gModuleRunner_28, 1, -1, 8, &D_800CB2D8, 0x10, 0x12, 0);
    ModuleRunnerPost_28(&gModuleRunner_28, 2, -1, 2, 0x10, 2, &D_800CB2C0, 7);
    ModuleRunnerPost_28(&gModuleRunner_28, 2, -1, 2, 0x12, 1, &D_800CB2C0, 0);
    return 1;
}

extern int D_800D5F60;
extern int D_800D48A8[];  // the state by player (Tab28's 0x0C)
extern int gGameChamps[]; // the championships' progress, 20 bytes each
extern "C" {}

extern int D_800D48A8s[2] __asm__("D_800D48A8");
/* The race's settings taken from the cards' block, then the card set up
 * by the state. The seven stores and the state's load go through volatile:
 * the original's load of the state stays below the stores (as a load that
 * may alias them), while the index's shift and the table's address float
 * among them. Two volatile references never pass each other in the
 * schedulers; GCC's alias analysis gives the plain forms different symbols
 * as bases, so they don't conflict. The index is added first, so its shift
 * is expanded before the table's address: sched2 then keeps the two in that
 * order, the shift after D_800D5F30's store and the address after
 * D_800D5F50_28's (the stores that free their registers). */
int func_8004ADB0(void) {
    Tab28 *t = (Tab28 *)&gGameSettingsSmall;
    int a = *(int *)((u8 *)t + 4);
    int b = *(int *)((u8 *)t + 0xD0);
    int c = *(int *)((u8 *)t + 0xD4);
    int d = *(int *)((u8 *)t + 0x38);
    int k = *(int *)((u8 *)t + 8);

    *(volatile int *)&D_800D5F6C = 0;
    *(volatile int *)&D_800D5F60 = 0;
    *(volatile int *)&D_800D5F30 = a;
    *(volatile int *)&D_800D5F50_28 = b;
    *(volatile int *)&D_800D5F54_la = c;
    *(volatile int *)&D_800D5F58 = d;
    *(volatile int *)&D_800D5F3C = k;
    gGameMode = *(volatile int *)((k << 2) + (char *)D_800D48A8s);
    D_800D5F4C = 0;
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
            D_800D5F50_28 = D_800D5F58;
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
            D_800D5F50_28 = 0;
            D_800D5F58 = 0;
            D_800D5F34 = 0;
            D_800D5F4C = 0;
        }
        D_800D5F44 = D_800C6710->m_04[gGameTrack].m_14;
    } else if (gGameMode == 4) {
        Car28 *k = &D_800C9EEC->m_04[D_800D5F2C];

        gGameTrack = k->m_04;
        D_800D5F34 = k->m_00;
        D_800D5F58 = D_800D5F50_28 = k->m_0C;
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
            D_800D5F50_28 = 0;
        } else if (gGameMode == 2) {
            D_800D5F50_28 = 0;
            gGameTrack = t->m_20;
        } else if (gGameMode == ok) {
            D_800D5F50_28 = 0;
            gGameTrack = t->m_24;
        } else if (gGameMode == 3) {
            D_800D5F50_28 = 0;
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
        func_8004B4B0_28();
    }
}

int D_800C5F28 = 0;
char D_800C5F2C[] = "Data\\Final\\%s%s%s_P%c.sdf";
char D_800C5F48[] = "2";
int D_800C5F4C_def __asm__("D_800C5F4C") = 0;
char D_800C5F50[] = "CanimVertex";
char D_800C5F5C[] = "CanimSide";
char D_800C5F68[] = "CanimMove";
char D_800C5F74[] = "CanimMoveCamera";
char D_800C5F84[] = "Cobjet";
char D_800C5F8C[] = "CobjetHud";
char D_800C5F98[] = "CobjetCameraMotion";
char D_800C5FAC[] = "CobjetMotoHumain";
char D_800C5FC0[] = "CobjetVFonts";
char D_800C5FD0[] = "Cobjet2dVFonts";
char D_800C5FE0[] = "CobjetLightMotion";
// clang-format off
int D_800C5FF4_def[270] __asm__("D_800C5FF4") = {
    0x264C26C0, 0x26C026C0, 0x000101A8, 0x03200320, 0x000100BA, 0x01900190,
    0x00000000, 0x00000000, 0x00010017, 0x00460046, 0x00019778, 0x00000001,
    0x00015FB4, 0x00018690, 0x00000001, 0x264C26C0, 0x26C026C0, 0x000105B6,
    0x01E001CE, 0x0001010C, 0x007A0091, 0x00000000, 0x00000000, 0x000100EE,
    0x0046003F, 0x00011458, 0x00000001, 0x00014C68, 0x0000FA60, 0x00000001,
    0x264C26C0, 0x26C026C0, 0x00010578, 0x03200320, 0x000104B0, 0x01900190,
    0x00000000, 0x00000000, 0x000100BA, 0x00500050, 0x00014C08, 0x00000001,
    0x00017318, 0x00017318, 0x00000001, 0x264C26C0, 0x26C026C0, 0x0001048C,
    0x03200320, 0x0001016C, 0x01900190, 0x00000000, 0x00000000, 0x0001002E,
    0x00500050, 0x00014BCC, 0x00000001, 0x00017318, 0x00017318, 0x00000001,
    0x264C26C0, 0x26C026C0, 0x00010608, 0x04D20475, 0x00010112, 0x01B600B7,
    0x00000000, 0x00000000, 0x00010100, 0x005C003F, 0x000108E0, 0x00000001,
    0x0001166C, 0x000131F8, 0x00000001, 0x264C26C0, 0x26C026C0, 0x000103E4,
    0x029D0124, 0x0001036C, 0x01CD011A, 0x00000000, 0x00000000, 0x00010125,
    0x008F0054, 0x00011878, 0x00000001, 0x00015FB4, 0x00015FB4, 0x00000001,
    0x000026C0, 0x26C026C0, 0x000006DA, 0x01BF0475, 0x00000112, 0x005400B7,
    0x00000000, 0x00000000, 0x0000014B, 0x0036003F, 0x000108E0, 0x00000000,
    0x0001166C, 0x0000B8D8, 0x00000001, 0x264C26C0, 0x26C026C0, 0x000105DC,
    0x0248028E, 0x00010352, 0x0019001A, 0x00000000, 0x00000000, 0x00010106,
    0x0021003D, 0x00017318, 0x00000001, 0x00013FD0, 0x000134B4, 0x00000001,
    0x264C26C0, 0x26C026C0, 0x000105C1, 0x0402032C, 0x00010167, 0x00B20096,
    0x00000000, 0x00000000, 0x00010088, 0x003D0039, 0x0000EFF4, 0x00000001,
    0x00017014, 0x00017078, 0x00000001, 0x264C26C0, 0x26C026C0, 0x000105B6,
    0x04D20475, 0x000100F2, 0x00B200B7, 0x00000000, 0x00000000, 0x0001007E,
    0x0046003F, 0x0000D9F4, 0x00000001, 0x0001166C, 0x00010384, 0x00000001,
    0x264C26C0, 0x26C026C0, 0x000106DC, 0x04D204E5, 0x000101F9, 0x008E00B7,
    0x00000000, 0x00000000, 0x00010064, 0x0046003F, 0x00012D6C, 0x00000001,
    0x0001166C, 0x0000E7B8, 0x00000001, 0x000026C0, 0x26C026C0, 0x00000252,
    0x017A0154, 0x000004EE, 0x0394033B, 0x00000000, 0x00000000, 0x000100C8,
    0x0064006E, 0x00017250, 0x00000001, 0x0001F958, 0x000186A0, 0x00000001,
    0x264C26C0, 0x26C026C0, 0x000103E8, 0x0334035D, 0x0001035F, 0x028A033B,
    0x00000000, 0x00000000, 0x000100C8, 0x00780078, 0x00016184, 0x00000001,
    0x0001F958, 0x000186A0, 0x00000001, 0x264C26C0, 0x26C026C0, 0x00010EA2,
    0x02EE02EE, 0x00010302, 0x01CE0238, 0x00000000, 0x00000000, 0x00010259,
    0x006F009C, 0x000121D4, 0x00000001, 0x00014C08, 0x00014C08, 0x00000001,
    0x264C26C0, 0x26C026C0, 0x000103D0, 0x01620162, 0x0001006E, 0x00340034,
    0x00000000, 0x00000000, 0x00010075, 0x00200020, 0x0000F26C, 0x00000001,
    0x00011F40, 0x00011F40, 0x00000001, 0x264C26C0, 0x26C026C0, 0x00010708,
    0x03200320, 0x000100F4, 0x01900190, 0x00000000, 0x00000000, 0x00010106,
    0x00460046, 0x00011170, 0x00000001, 0x00014C08, 0x00014C08, 0x00000001,
    0x264C26C0, 0x26C026C0, 0x00010672, 0x03E802E0, 0x00010000, 0x00A80085,
    0x00000000, 0x00000000, 0x000101B9, 0x00F80082, 0x0000CF08, 0x00000001,
    0x0000C86C, 0x0000A288, 0x00000001, 0x264C26C0, 0x26C026C0, 0x00010672,
    0x03D702E0, 0x000100B4, 0x00A60085, 0x00000000, 0x00000000, 0x00010122,
    0x00A70082, 0x0000EA60, 0x00000001, 0x0000C86C, 0x0000A288, 0x00000001,
};
// clang-format on
char D_800C642C[] = "Mem. Used: %d ko\n";
char D_800C6440[] = "b";

// The race's seats from the mode. The 1 is a local (one) set before func_80050E88 and stored
// by the first switch's case 0, so the compare with 1 takes its saved register. The colours'
// loop has a counter of its own (j): with i's pseudo the three pointers' registers were
// the other way round. The original loads D_800D5F34 again in each pass of that loop, as if
// the byte store could alias it; read through a volatile (a workaround, the source's form not
// found: GCC hoists the product otherwise).
int func_8004B4B0(void) {
    int n1, n2, n3;
    int i, m;
    int one;

    one = 1;
    func_800A0CBC((GameState *)&gGameStateSmall);
    D_800CB2CC = func_80050E88(gGameTrack);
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
    switch (gGameMode) {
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
                gGameSeats[i++].m_04 = 1;
            } while (0);
        }
        for (; k2 >= 0; k2--) {
            gGameSeats[i++].m_04 = 3;
        }
        for (; k3 >= 0; k3--) {
            gGameSeats[i++].m_04 = 2;
        }
    }
    for (; i < 5; i++) {
        gGameSeats[i].m_04 = 0;
    }
    m = 8;
    if ((u32)(D_800CB2CC - 3) < 2 || D_800CB2CC == 6) {
        m = 1;
    }

    {
        int j = 0;

        do {
            gGameSeats[j].m_00 = ((u8(*)[4])D_800D5F50)[j][0] + m * *(volatile int *)&D_800D5F34;
            j++;
        } while (j < n1);
    }
    D_800CB2C0 = 0;
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 1, -1, 8, &D_800CB2D8, 16, 18, 0);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 16, 2, &D_800CB2C0, 7);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 18, 1, &D_800CB2C0, 0);
    return 1;
}

int func_8004B844(int a, int b) {
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, a);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, b);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 1, -1, 8, 0);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2, &D_800CB2C0, 7);
    D_800D5FCC = 0;
    return 1;
}

int func_8004B900(int a, int b) {
    int r;

    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, a);
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, b);
    r = func_8004B480_r();
    D_800D5FCC = 1;
    return r;
}

/* "Data\\Final\\", a name from the table, ".bs". */
char *func_8004B96C(int k) {
    char *b = &D_800D4798;
    char *n = (&D_800C9E94)[k];

    memcpy(&D_800D4798, "Data\\Final\\", 12);
    strcat(b, n);
    strcat(b, ".bs");
    return b;
}

// The display's vtable entries called with no argument
struct VtE29 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};
// A virtual call of the display by the vtable's offset
#define VCALL29(o, off) \
    (((VtE29 *)((u8 *)(o)->m_vt + (off))) \
         ->m_func((u8 *)(o) + ((VtE29 *)((u8 *)(o)->m_vt + (off)))->m_delta))
#define VCALL29A(o, off, v) \
    (((DisplayVtEntry *)((u8 *)(o)->m_vt + (off))) \
         ->m_func((u8 *)(o) + ((DisplayVtEntry *)((u8 *)(o)->m_vt + (off)))->m_delta, v))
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
extern Fonts29 D_800CC030;
extern Best29 gGameRecords[], D_800D53E0[];
extern int gGameRecordsSmall asm("gGameRecords");
extern int D_800D53E0s asm("D_800D53E0");
extern int gGameMode;
extern char D_800C6454[], D_800C6464[], D_800C6470[], D_800C647C[];
int sprintf(char *buf, const char *fmt, ...);
void func_8004BA04(int a);
}

// The records' formats, named: func_8004BA04 reads two of them twice, and the
// data has each once (the file's literals aren't merged)
char D_800C6454[] = "%02d:%02d:%02d";
char D_800C6464[] = "       %02d";
char D_800C6470[] = "--:--:--";
char D_800C647C[] = "       --";

// The text's colour, set if it changed
static inline void Colour29(int c) {
    if (gFontColour != c) {
        gFontColour = c;
        FontSetColour();
    }
}

/* The course's records shown: the five best times with their names, and
 * the best lap's unless the course has none; or, with a, nothing. */
void func_8004BA04(int a) {
    if (D_800D5FCC && !a) {
        char *name = func_8004B96C(gGameTrack);
        void *font = D_800CC030.m_C4;
        Display *d = gDisplay;
        Best29 *b;
        int i;
        char buf[0x38];

        if (!font) {
            font = D_800CC030.m_4C;
        }
        VCALL29(d, 0x40);
        ShowPicture(0, name);
        VCALL29(d, 0x28);
        if (gGameMode == 4) {
            b = &((Best29 *)&gGameRecordsSmall)[gGameTrack];
        } else {
            b = &((Best29 *)&D_800D53E0s)[gGameTrack];
        }
        gFontFlags = 0;
        if (gFontMode != 8 || gFontGrey) {
            gFontMode = 8;
            gFontGrey = 0;
            FontSetColour();
        }
        VCALL29A(gDisplay, 0x70, 0);
        for (i = 0; i < 5; i++) {
            int t;

            Colour29(0xFFFF);
            char *n;

            // The do keeps CSE from sharing i * 12 with the time's address, so each gets a
            // pointer of its own, and puts the name's pointer below i in allocation order
            do {
                n = b->m_04[i].m_name;
            } while (0);
            FontDrawText(font, n, 0x1E, i * 10 + 0x5B);
            Colour29(0xFFFFFF);
            t = b->m_04[i].m_time;
            if (t != -1) {
                if (gGameTrack != 13) {
                    int m, s, c;

                    TimeSplit(t, &m, &s, &c);
                    sprintf(buf, D_800C6454, m, s, c);
                } else {
                    sprintf(buf, D_800C6464, t);
                }
                if (!i) {
                    Colour29(0xFF);
                }
            } else if (gGameTrack != 13) {
                sprintf(buf, D_800C6470);
            } else {
                sprintf(buf, D_800C647C);
            }
            FontDrawText(font, buf, 0x46, i * 10 + 0x5B);
        }
        if (gGameTrack != 13 && gGameTrack != 11 && gGameTrack != 12) {
            Colour29(0xFFFF);
            FontDrawText(font, b->m_44, 0x1E, 0xAA);
            if (b->m_40 != -1) {
                int m, s, c;

                TimeSplit(b->m_40, &m, &s, &c);
                sprintf(buf, D_800C6454, m, s, c);
            } else {
                sprintf(buf, D_800C6470);
            }
            Colour29(0xFFFFFF);
            FontDrawText(font, buf, 0x46, 0xAA);
        }
        VCALL29(d, 0x30);
        VCALL29(d, 0x38);
        VCALL29(d, 0x40);
        VCALL29(d, 0x28);
        VCALL29(d, 0x30);
        VCALL29(d, 0x38);
        VCALL29(d, 0x40);
    } else {
        ShowPicture(1, 0);
    }
}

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

// The objects as this chunk reads them
#define OBJ29(o) ((Obj29 *)(void *)(o))
#define NAMED29(o) ((Named29 *)(void *)(o))

void CobjetVFontsDelete(CobjetVFonts *o, int f) {
    OBJ29(o)->m_50 = gCobjetVFontsVtable;
    CobjetDtor29(o, f);
}

void CobjetHudDelete(CobjetHud *o, int f) {
    CobjetDtor29(o, f);
}

void Cobjet2dVFontsDelete(Cobjet2dVFonts *o, int f) {
    NAMED29(o)->m_08 = &D_800C6508;
    NAMED29(o)->m_04 &= ~0x7FF;
    CNameDtor29(o, f);
}

void func_8004C184(Named29 *o, int f) {
    o->m_08 = &D_800C6508;
    o->m_04 &= ~0x7FF;
    CNameDtor29(o, f);
}

/* The file's vtables, its last data (0x800C6488): two of the texts' (their
 * functions chunk_28's, then this chunk's), the class table's texts' and HUD
 * objects' (chunk_28 makes them) and the base of Cobjet2dVFonts'. chunk_28's
 * classes' vtables end this file: 28 and 29 are one file. */
extern "C" {
// clang-format off
VtEntry D_800C6488_def[5] __asm__("D_800C6488") = {
    VT_NONE, VT_FUNC(func_80049C14), VT_FUNC(func_8004A774), VT_FUNC(func_8004AACC), VT_FUNC(func_8004AB0C),
};
VtEntry D_800C64B0_def[5] __asm__("D_800C64B0") = {
    VT_NONE, VT_FUNC(func_8004C0FC), VT_FUNC(func_8004C0F4), VT_FUNC(func_8004C0EC), VT_FUNC(func_8004C0E4),
};
VtEntry gCobjetVFontsVtable_def[2] __asm__("_vt.12CobjetVFonts") = {VT_NONE, VT_FUNC(CobjetVFontsDelete)};
VtEntry gCobjetHudVtable_def[2] __asm__("_vt.9CobjetHud") = {VT_NONE, VT_FUNC(CobjetHudDelete)};
VtEntry gCobjet2dVFontsVtable_def[2] __asm__("_vt.14Cobjet2dVFonts") = {VT_NONE, VT_FUNC(Cobjet2dVFontsDelete)};
VtEntry D_800C6508_def[2] __asm__("D_800C6508") = {VT_NONE, VT_FUNC(func_8004C184)};
// clang-format on
}

/* The file's .sbss (0x800CB1C0-0x800CB2F0; docs/data_map.md, ".bss"), under
 * names of their own so the order is theirs: func_80049B9C's buffer, four
 * words, then func_8004BEE0's (the file's static initializer) users count and
 * the 0x18-byte object it builds, on 8 (the names of its other words are
 * second names). */
extern "C" {
char D_800CB1C0_def[0x100] asm("D_800CB1C0");
int D_800CB2C0_def asm("D_800CB2C0");
int D_800CB2C4_def asm("D_800CB2C4");
int D_800CB2C8_def asm("D_800CB2C8");
int D_800CB2CC_def asm("D_800CB2CC");
int D_800CB2D0_def asm("D_800CB2D0");
int D_800CB2D8_def[6] asm("D_800CB2D8");
}
__asm__(".globl D_800CB2DC, D_800CB2E0, D_800CB2E4");
SECOND_NAME("D_800CB2DC", "D_800CB2D8 + 4");
SECOND_NAME("D_800CB2E0", "D_800CB2D8 + 8");
SECOND_NAME("D_800CB2E4", "D_800CB2D8 + 0xC");
