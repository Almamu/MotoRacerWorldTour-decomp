#include "common.h"

/* CModuleMenu's file (docs/source_files.md), from its constructor (the old
 * chunk_26's tail) to func_80048A04: a class on chunk_23's named objects, its
 * destructor and its handlers, written as plain functions on a struct
 * (docs/matching/issue-28-langimg-chunk27.md). Its data is 0x800C56B0-0x800C5E0C,
 * which ends with CModuleMenu's vtable. */

#include "langimg/chunk27.h"
#include "langimg/memcard.h"
#include "langimg/sdf.h"
#include "langimg/gamestate.h"
#include "langimg/vtable.h"

// memcard.h's gCardSlots as a plain pointer: chunk_27 allocates and frees
// it, and its code differs with the header's array
extern "C" void *gCardSlotsPtr asm("gCardSlots");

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
extern Pair27b gMenuData[];
extern void *D_800C9C08, *D_800C9C0C, *D_800C9BF8, *D_800C9C18, *D_800C8DCC, *D_800C92C4;
extern void *D_800C9F30;
extern int D_800C8C0C;
extern int gGameSettings;
extern int gGameSound;
extern int gGameTrack;
extern Tab27 *D_800C6710;
extern Sig27 *D_800BC888;
extern int D_800C9D40;
extern Words27 D_800C5BA0, D_800C5BAC;
extern int gGameSetups;      // the player's setups (48), declared small: one la
extern int gGameTrackSetups; // the setups by track (11 by 16), declared small
extern Big27 *D_800C9EDC;
extern int gGameRecords; // declared small
extern int D_800C56B0, D_800C56CC;
extern VtEntry27 D_800C5CB8[];
void func_80046B78(CModuleMenu *o);
void CModuleMenuLoad(CModuleMenu *o, int f);
void func_80046C40(CModuleMenu *o);
Cob27 *CobjetCtor27(void *o) asm("__6Cobjet");
Cob27 *
CobjetInterfaceInit27(void *p) asm("__15CobjetInterface"); // cobjet.h's, on this chunk's type
int sprintf(char *b, const char *fmt, ...);
void SfxLoadMenu(void);
void *func_80078244(void *p);
void func_800A1B54(void);
void func_80086E68(void *b);
void func_80086F20(void *b, int n);
void func_80099F88(void *p);
void func_800AFB98(int n);
void func_800A6788(int a, int b);
void *__builtin_vec_new(unsigned int n);
int CModuleMenuStart(CModuleMenu *o, int *a);
}

/* The start of the file's .data (0x800C56B0): chunk_27's tables, before this
 * chunk's strings (26/27 interleave: one file) */
int D_800C56B0_def[7] __asm__("D_800C56B0") = {0x36957BBC, 0x49265E2F, 0x0FBC2483, 0x73384D47,
                                               0x55CB6271, 0x2D070A9C, 0x7FFF25D5};
// clang-format off
int D_800C56CC_def[72] __asm__("D_800C56CC") = {
    0x6987DDDD, 0xDDDD7896, 0x333380DD, 0xDD086333, 0x3333320D, 0xD0233323,
    0x3551518D, 0xD81555D8, 0x45454537, 0x73533453, 0x45454538, 0x84151453,
    0x45454539, 0x99533453, 0x44444436, 0x644B3443, 0x33333336, 0x63333333,
    0x4A4A4A39, 0x94AAAAA3, 0x4A4A4A38, 0x8444A443, 0x4A4A4A37, 0x7664A336,
    0x4CAAAC8D, 0xD834A336, 0x44444B0D, 0xD0234333, 0x666680DD, 0xDD086333,
    0x6987DDDD, 0xDDDD7896, 0x341F7C0D, 0x001F0000, 0x701F7C18, 0x00000000,
    0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x22204513, 0x31540222,
    0x22045131, 0x13154022, 0x20451315, 0x51315402, 0x04513154, 0x45131540,
    0x45131540, 0x04513154, 0x51315402, 0x20451315, 0x13154022, 0x22045131,
    0x31540222, 0x22204513, 0x31540222, 0x22204513, 0x13154022, 0x22045131,
    0x51315402, 0x20451315, 0x45131540, 0x04513154, 0x04513154, 0x45131540,
    0x20451315, 0x51315402, 0x22045131, 0x13154022, 0x22204513, 0x31540222,
};
// clang-format on
int D_800C57EC_def[3] __asm__("D_800C57EC") = {6, 0, 5};
int D_800C57F8_def[3] __asm__("D_800C57F8") = {60000, 60000, 60000};

// chunk_26's tail's declarations (CModuleMenu's constructor and first methods)
extern "C" {
// The loading screen's table (chunk_72's D_800CC030) as the menu reads it: the
// fonts and the pictures it loaded
struct Config26 {
    u8 m_00[0xBC];
    int m_BC, m_C0, m_C4, m_C8;
    int m_CC[6];
    u8 m_E4[4];
    int m_E8[9];
};
extern Config26 D_800CC030_cfg asm("D_800CC030");
extern u8 D_800C5CD8[];
void CModuleMenuSetupScene(CModuleMenu *o);
int func_800955C4(int a, const char *name);
void *__builtin_new(unsigned int n);
extern s8 D_800C9D3D;
extern int D_800D5FD0, D_800D48A8, D_800D5F3C, D_800D5EF8, D_800D5F0C, gGameRaceFlags;
}

CModuleMenu *CModuleMenuInit(CModuleMenu *o) {
    CModuleKeepInit(o);
    o->m_vtable = gCModuleMenuVtable;
    o->m_life = -1;
    o->m_display = -1;
    o->m_kind = 0x11;
    o->m_60 = D_800C5CD8;
    o->m_A4 = 0;
    o->m_A0 = 0;
    o->m_AC = 0;
    o->m_B0 = 0;
    o->m_B4 = 1;
    o->m_B8 = 0;
    o->m_BC[0] = 0;
    o->m_00 |= 0x80;
    CModuleSetName(o, "CModuleMenu");
    return o;
}

void CModuleMenuDelete(CModuleMenu *o, int f) {
    o->m_vtable = gCModuleMenuVtable;
    CModuleDelete(o, f);
}

void CModuleMenuLoad(CModuleMenu *o, int f) {
    if (f & 1) {
        if (o->m_B4) {
            VrmLoad("data\\menu\\banks\\MMenuVrm.vrm");
        } else {
            VrmLoad("data\\menu\\sc_banks\\MENDVRM.vrm");
        }
    }
    if (f & 2) {
        int v;
        Scene *st;

        CModuleMenuSetupScene(o);
        FontSetKerning((Font *)D_800CC030_cfg.m_C0,
                       (u16)func_800955C4((int)gKernTables, "CENTURGI"), 0x15E);
        v = (u16)func_800955C4((int)gKernTables, "CENTURYG");
        FontSetKerning((Font *)D_800CC030_cfg.m_BC, v, 1000);
        FontSetKerning((Font *)D_800CC030_cfg.m_C4, v, 1000);
        gFontTable = KeyTableInit((KeyTable *)__builtin_new(0xC));
        KeyTableAlloc(gFontTable, 4);
        KeyTableAdd(gFontTable, D_800CC030_cfg.m_C0, 0);
        KeyTableAdd(gFontTable, D_800CC030_cfg.m_BC, 0);
        KeyTableAdd(gFontTable, D_800CC030_cfg.m_C4, 0);
        KeyTableAdd(gFontTable, D_800CC030_cfg.m_C8, 0);
        o->m_A4->m_14C = 6;
        st = o->m_A4;
        st->m_148 = (int *)__builtin_vec_new(st->m_14C * 4);
        o->m_A4->m_148[0] = D_800CC030_cfg.m_CC[0];
        o->m_A4->m_148[1] = D_800CC030_cfg.m_CC[1];
        o->m_A4->m_148[2] = D_800CC030_cfg.m_CC[2];
        o->m_A4->m_148[3] = D_800CC030_cfg.m_CC[3];
        o->m_A4->m_148[4] = D_800CC030_cfg.m_CC[4];
        o->m_A4->m_148[5] = D_800CC030_cfg.m_CC[5];
        o->m_A4->m_light = 0x84;
        func_8003B47C(o->m_A4);
    }
}

/* The stage given the race's settings. */
void CModuleMenuSetupScene(CModuleMenu *o) {
    o->m_A4->m_images[0] = 0;
    o->m_A4->m_images[1] = (void *)D_800CC030_cfg.m_E8[0];
    o->m_A4->m_images[2] = (void *)D_800CC030_cfg.m_E8[1];
    o->m_A4->m_images[3] = (void *)D_800CC030_cfg.m_E8[2];
    o->m_A4->m_images[4] = (void *)D_800CC030_cfg.m_E8[3];
    o->m_A4->m_images[5] = (void *)D_800CC030_cfg.m_E8[4];
    o->m_A4->m_images[6] = (void *)D_800CC030_cfg.m_E8[5];
    o->m_A4->m_images[7] = (void *)D_800CC030_cfg.m_E8[6];
    o->m_A4->m_images[8] = (void *)D_800CC030_cfg.m_E8[7];
    o->m_A4->m_images[9] = (void *)D_800CC030_cfg.m_E8[8];
    o->m_A4->m_font = (void *)D_800CC030_cfg.m_C4;
    o->m_A4->m_BC = D_800CC030_cfg.m_C8;
    o->m_A4->m_C0 = &gGameSettings;
    o->m_A4->m_C8 = 50;
    o->m_A4->m_CC = 240;
    o->m_A4->m_D0 = 400;
    o->m_A4->m_D4 = 230;
}

void func_80046B78(CModuleMenu *o) {
    if (D_800C9D3D ||
        (D_800D5FD0 && (D_800D48A8 == 8 || D_800D48A8 == 4) && !D_800D5F3C && D_800D5EF8 == 1 &&
         (!(D_800D5F0C == -1 || D_800D5F0C == 0 || D_800D5F0C == 3) || (gGameRaceFlags & 0xD)))) {
        o->m_B4 = 0;
    } else {
        o->m_B4 = 1;
    }
    D_800D5FD0 = 0;
}

extern "C" {
// The race's display settings, at 8 in its owner
struct Sel26 {
    u8 m_00[4];
    int m_04, m_08, m_0C, m_10, m_14;
    u8 m_18[0xC];
    int m_24;
};
struct Hud26 {
    u8 m_00[8];
    Sel26 m_08;
};
// Tables of names, copied to the stack
struct Names26 {
    char *m[11];
};
struct Names3 {
    char *m[3];
};
extern Names26 D_800C58D8;
extern Names3 D_800C5924, D_800C5954, D_800C5988;
extern char D_800C5930[];
/* After the menu's strings (0x800C5868): chunk_27's word (read with $gp
 * there), then the scenes' names and their tables, named: "erreur" is in the
 * first table twice */
void *D_800C5868 = 0;
char D_800C586C[] = "erreur";
char D_800C5874[] = "sc.500";
char D_800C587C[] = "sc.drag";
char D_800C5884[] = "sc.250";
char D_800C588C[] = "sc.freestyle";
char D_800C589C[] = "sc.traffic";
char D_800C58A8[] = "sc.trial";
char D_800C58B4[] = "sc.drag2";
char D_800C58C0[] = "sc.traffic2";
char D_800C58CC[] = "sc.trial2";
Names26 D_800C58D8 = {{D_800C586C, D_800C5874, D_800C587C, D_800C586C, D_800C5884, D_800C588C,
                       D_800C589C, D_800C58A8, D_800C58B4, D_800C58C0, D_800C58CC}};
char D_800C5904[] = "sc.Gold";
char D_800C590C[] = "sc.Silver";
char D_800C5918[] = "sc.Bronze";
Names3 D_800C5924 = {{D_800C5904, D_800C590C, D_800C5918}};
char D_800C5930[] = "sc.quick";
char D_800C593C[] = "sc.quick2";
char D_800C5948[] = "sc.quick3";
Names3 D_800C5954 = {{D_800C5930, D_800C593C, D_800C5948}};
char D_800C5960[] = "sc.course";
char D_800C596C[] = "sc.cross";
char D_800C5978[] = "sc.worldtour";
Names3 D_800C5988 = {{D_800C5960, D_800C596C, D_800C5978}};
// D_800D5F0C again, as a struct's field: GCC 2 assumes a store through a struct pointer
// can't change a plain scalar global, so it kept D_800D5F0C's value across the stores
// through e; the original reads it again, as it does a field of a global struct
struct Word26 {
    int m_00;
};
extern Word26 D_800D5F0C_s asm("D_800D5F0C");
extern int D_800D5F08, D_800D5F10, D_800D5F1C, D_800D5F20, gGameCurChamp;
void func_800A6788(int a, int b);
// scene.h's SceneOpenPage declared int: $v1 for the 1 after it
int SceneOpenPageI(Scene *s, char *name, int a) asm("SceneOpenPage");
}

/* The race's display set from the settings, then the name shown. */
void func_80046C40(CModuleMenu *o) {
    if (!D_800C9D3D) {
        Sel26 *e = &((Hud26 *)o->m_A4->m_varBuf)->m_08;
        Names26 a = D_800C58D8;
        Names3 b = D_800C5924;
        Names3 c = D_800C5954; // copied, never read
        Names3 d = D_800C5988;

        if (!o->m_B4) {
            int k;

            e->m_24 = 0;
            k = -1;
            if (D_800D5F20 && D_800D5F08 < 3) {
                k = gGameCurChamp;
            }
            e->m_04 = D_800D5F10;
            e->m_08 = D_800D5F0C;
            e->m_0C = D_800D5F08;
            e->m_10 = k;
            if (D_800D5F0C_s.m_00 != -1 && D_800D5F0C_s.m_00 != 1 && D_800D5F0C_s.m_00 != 4) {
                e->m_14 = 1;
            } else {
                e->m_14 = 0;
            }
            if (k == 2 && D_800D5F20 && D_800D5F08 < 3) {
                o->m_B8 = 1;
            }
            if (((u32)gGameRaceFlags >> 2) & 1) {
                func_800A6788(16, 0);
                SceneOpenPageI(o->m_A4, D_800C5930, 0);
                o->m_B8 = 1;
            } else if (D_800D5F1C && D_800D5F08 < 3 && D_800D5F08 >= 0) {
                func_800A6788(16, 0);
                SceneOpenPageI(o->m_A4, b.m[D_800D5F08], 0);
            } else if (D_800D5F20 && D_800D5F08 < 3) {
                func_800A6788(16, 0);
                SceneOpenPageI(o->m_A4, d.m[k], 0);
            } else if (D_800D5F0C != -1) {
                SceneOpenPageI(o->m_A4, a.m[D_800D5F0C], 0);
            }
        }
    }
}

// An object deleted through its virtual destructor
#define DEL27(p) \
    if (p) { \
        ((void (*)(void *, int))(p)->m_vtable[1].m_func)((char *)(p) + (p)->m_vtable[1].m_delta, \
                                                         3); \
    }

// The classes' constructors, inlined
static inline Anim27 *Move27(Anim27 *p) {
    CanimBaseInit((CanimBase *)p);
    p->m_vtable = (VtEntry27 *)&gCanimMoveVtable;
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

// The SDF file's name for the language: a sprintf in each arm, which cross-jumping merges from
// the format's address on (the name's address set first in each arm, as the original's; through
// an inline returning the number, the name's address is set after the fallback's load)
#define LangPrint27(name, fmt) \
    { \
        Sig27 *s = D_800BC888; \
\
        if (s && s->m_00 == 0x12345670) { \
            sprintf(name, fmt, s->m_04); \
        } else { \
            sprintf(name, fmt, D_800C9D40); \
        } \
    }

/* The menus set up: the classes' vtables given to the menus' module, the
 * module loaded, the sounds' tables, the stage's tables. */
// Lang27's pointer and the track loop's counter pinned to the original's registers, the track
// loop's offset stepped by hand, the SDF's name and load written in each arm. The class table is
// an initializer: GCC builds it in a temporary and copies it in, and the initializer's clobber of
// the temporary is what puts c5's store to its stack slot before the vtable's (issue-28's D105).
// The chunk is built with -fwritable-strings (langimg's literals are .data, none merged), so its
// literals are its own .data, at 0x800C5994 in config/langimg.yaml.
int CModuleMenuStart(CModuleMenu *o, int *a) {
    int dbg;
    Anim27 *an0, *an1, *an2, *an3;
    Cob27 *c0, *c1, *c2, *c3, *c4, *c5;

    gDisplay = DisplayTableGetDisplay(&gDisplayTable, *a);
    CModuleKeepStart(o, (int)a);
    func_80046B78(o);
    dbg = D_800D49EC != 0;
    if (o->m_B4) {
        o->m_BC[1] = 1;
        o->m_C4[0] = (int)&D_800C56B0;
        o->m_C4[1] = (int)&D_800C56CC;
        o->m_CC[0] = (int)&D_800C56CC;
        o->m_CC[1] = (int)&D_800C56CC;
        CardSetup((CardIcon *)&o->m_BC[1], "BESCES-03037O", "Moto Racer World Tour");
    }
    an0 = (Anim27 *)CanimVertexInit((CanimVertex *)__builtin_new(0x4C));
    an1 = Move27((Anim27 *)__builtin_new(0x9C));
    an2 = (Anim27 *)CanimMoveCameraInit((CanimMoveCamera *)__builtin_new(0xA0));
    an3 = (Anim27 *)CanimSideInit((CanimSide *)__builtin_new(0x48));
    c0 = CobjetCtor27(__builtin_new(0x54));
    c1 = (Cob27 *)CobjetCameraMotionInit((CobjetCameraMotion *)__builtin_new(0x60));
    c2 = (Cob27 *)CobjetLightMotionInit((CobjetLightMotion *)__builtin_new(0x58));
    c3 = CobjetInterfaceInit27(__builtin_new(0x74));
    c4 = Fonts27((Cob27 *)__builtin_new(0x5C));
    c5 = EnvMap27((Cob27 *)__builtin_new(0x58));
    SdfClass syms[10] = {{"CanimVertex", (int)an0->m_vtable},
                         {"CanimMove", (int)an1->m_vtable},
                         {"CanimMoveCamera", (int)an2->m_vtable},
                         {"CanimSide", (int)an3->m_vtable},
                         {"Cobjet", (int)c0->m_vtable},
                         {"CobjetCameraMotion", (int)c1->m_vtable},
                         {"CobjetLightMotion", (int)c2->m_vtable},
                         {"CobjetInterface", (int)c3->m_vtable},
                         {"CobjetVFonts", (int)c4->m_vtable},
                         {"CobjetEnvMap", (int)c5->m_vtable}};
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
    CModuleMenuLoad(o, 1);
    SfxLoadMenu();
    o->m_A0 = func_80078244(__builtin_new(0x194));
    void *out[15] = {&o->m_A4,    &o->m_78,    &o->m_70,    &o->m_7C,    &o->m_80,
                     &o->m_B0,    &o->m_AC,    &D_800C9C08, &D_800C9C0C, &D_800C9BF8,
                     &D_800C9C18, &D_800C8DCC, &D_800C92C4, &o->m_9C,    &D_800C9F30};
    {
        char name[0x20];

        // The load in each arm too: through one after the if, jump threading sends the first
        // arm's jumps past it, and cross-jumping merges only the last call
        // Each format a static array: one copy for both sprintfs (writable literals aren't merged)
        if (o->m_B4) {
            static char fmt[] = "data\\final\\Menu_%d.Sdf";

            LangPrint27(name, fmt);
            o->m_A8 = (void *)SdfLoad(name, out, 15, syms, 10, 0, 0);
        } else {
            static char fmt[] = "data\\final\\EndM_%d.Sdf";

            LangPrint27(name, fmt);
            o->m_A8 = (void *)SdfLoad(name, out, 15, syms, 10, 0, 0);
        }
    }
    D_800C8C0C = *(int *)o->m_9C;
    func_800A1B54();
    int b4 = o->m_B4;
    if (b4) {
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
        gMenuData[0].m_04 = D_800C9C08;
        gMenuData[1].m_04 = D_800C9C0C;
        gMenuData[2].m_04 = D_800C9CEC;
        gMenuData[3].m_04 = D_800C9BF8;
        gMenuData[4].m_04 = D_800C9C18;
        gMenuData[5].m_04 = D_800C8DCC;
        gMenuData[6].m_04 = D_800C92C4;
        gMenuData[7].m_04 = D_800C92C4;
        gMenuData[8].m_04 = D_800C92C4;
        gMenuData[9].m_04 = D_800C9BF8;
        gMenuData[10].m_04 = D_800C9CEC;
        gMenuData[11].m_04 = D_800C9CEC;
        gMenuData[12].m_04 = D_800C9CEC;
        gMenuData[13].m_04 = D_800C9CEC;
        gMenuData[14].m_04 = D_800C9CEC;
    }
    MenuBindingsInit();
    SceneInit(o->m_A4, o->m_60, gMenuBindings, &gGameSettings, 0x154, 1);
    Sub27 *q = &((Mod27 *)o->m_A4->m_varBuf)->m_08;
    Words27 t = D_800C5BA0;
    {
        int *pt = (int *)&t;
        int k;

        k = D_800C6710->m_04[gGameTrack].m_18 - 1;
        q->m_0C = -1;
        if ((u32)k < 3) {
            q->m_0C = *(int *)((char *)pt + (k << 2));
        }
    }
    SceneBindScript(o->m_A4);
    gCobjetAnims = o->m_70;
    D_800C4938 = o->m_74;
    gModels = o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    CModuleMenuLoad(o, 2);
    D_800C8C0C = *(int *)o->m_9C;
    func_80046C40(o);
    o->m_A4->m_sounds = new int[21];
    o->m_A4->m_sounds[1] = 1;
    o->m_A4->m_sounds[2] = 0;
    o->m_A4->m_sounds[3] = 2;
    o->m_A4->m_sounds[4] = 3;
    o->m_A4->m_sounds[5] = 4;
    o->m_A4->m_sounds[6] = 5;
    o->m_A4->m_sounds[7] = 6;
    o->m_A4->m_sounds[8] = 7;
    o->m_A4->m_sounds[9] = 8;
    o->m_A4->m_sounds[10] = 9;
    o->m_A4->m_sounds[11] = 11;
    o->m_A4->m_sounds[12] = -1;
    o->m_A4->m_sounds[13] = -1;
    o->m_A4->m_sounds[14] = -1;
    o->m_A4->m_sounds[15] = -1;
    o->m_A4->m_sounds[16] = -1;
    o->m_A4->m_sounds[17] = -1;
    o->m_A4->m_sounds[18] = -1;
    o->m_A4->m_sounds[19] = -1;
    o->m_A4->m_sounds[20] = -1;
    o->m_A4->m_eventSounds = new int[9];
    o->m_A4->m_eventSounds[0] = 7;
    o->m_A4->m_eventSounds[1] = 4;
    o->m_A4->m_eventSounds[2] = 3;
    o->m_A4->m_eventSounds[3] = 1;
    o->m_A4->m_eventSounds[4] = -1;
    o->m_A4->m_eventSounds[5] = -1;
    o->m_A4->m_eventSounds[6] = -1;
    o->m_A4->m_eventSounds[7] = -1;
    o->m_A4->m_eventSounds[8] = -1;
    SoundSettingsApply((SoundSettings *)&gGameSound);
    gCardSlotsPtr = __builtin_new(0x46CC);
    func_800AFB98(2);
    if (dbg) {
        if (D_800D49EC == 10) {
            goto end;
        }
        SceneBegin(o->m_A4, &gGameSettings, 0x154, o->m_B4);
        if (o->m_B4) {
            func_800A6788(11, 1);
        }
        goto done;
    } else {
        Words27 u = D_800C5BAC;
        int *pu;
        int i, j;
        // The track loop's counter in $a1 and the entries' offset in $a2, as the original's
        // (pinned; the offset stepped by hand, added in the original's operand order)
        register int k asm("$5");

        for (i = 0; i < 48; i++) {
            ((Name27 *)&gGameSetups)[i] = ((Rec27 *)o->m_AC)[i].m_name;
        }
        for (j = 0, pu = (int *)&u; j < 16; j++) {
            Name27 *dst;
            int off;

            k = 0;
            dst = &((Name27(*)[16]) & gGameTrackSetups)[0][j];
            off = 0;
            for (; k < 11; k++) {
                int m = ((Ent27 *)(off + (u32)D_800C6710->m_04))->m_18 - 1;

                off += sizeof(Ent27);

                *dst = ((Rec27 *)o->m_AC)[*(int *)((char *)pu + (m << 2)) * 16 + j].m_name;
                dst += 16;
            }
        }
        *(Big27 *)&gGameRecords = *D_800C9EDC;
    }
end:
    if (o->m_B4) {
        func_800A6788(0x13, 0);
    }
done:
    return 1;
}

int CModuleMenuDisplayOn(CModuleMenu *o) {
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);
    int r = VCALL1(o, 20, 1);

    if (r) {
        ((Screen *)VCALLD1(p, 14, o->m_A4->m_screen))->m_camera = (Camera *)o->m_A0;
    }
    return r;
}

int CModuleMenuDisplayOff(CModuleMenu *o) {
    int v = VCALL(o, 21);
    int r = 0;

    if (v) {
        r = CModuleDisplayOff(o) != 0;
    }
    return r;
}

/* The race over: what it made freed, the settings kept. */
void CModuleMenuDestroy(CModuleMenu *o) {
    Snd27 *b;
    Scene *a;

    func_800A67E8(0);
    SfxUnloadMenu();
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
    if (gCardSlotsPtr) {
        __builtin_delete(gCardSlotsPtr);
        gCardSlotsPtr = 0;
    }
    if (o->m_A0) {
        __builtin_delete(o->m_A0);
        o->m_A0 = 0;
    }
    if (gFontTable) {
        KeyTableDelete(gFontTable, 3);
        gFontTable = 0;
    }
    if ((a = o->m_A4)) {
        if (a->m_sounds) {
            __builtin_vec_delete(a->m_sounds);
            o->m_A4->m_sounds = 0;
        }
        if (o->m_A4->m_eventSounds) {
            __builtin_vec_delete(o->m_A4->m_eventSounds);
            o->m_A4->m_eventSounds = 0;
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
    MenuBindingsFree();
    VCALLD(gDisplay, 13);
    VrmFree();
    gCobjetAnims = o->m_70;
    D_800C4938 = o->m_74;
    gModels = o->m_78;
    D_800CBE90 = o->m_7C;
    D_800CBE94 = o->m_80;
    if (o->m_B8) {
        printf(D_800C5BB8);
        DxrRun(D_800C5BC8);
        func_8004BA04(1);
        o->m_B8 = 0;
    }
}

int CModuleMenuDraw(CModuleMenu *o) {
    CModuleKeepDraw(o);
    SceneDraw(o->m_A4, o->m_display);
    return 1;
}

// The game menu's step by the stage's state: 4 sets up the keys, 7 starts the next demo from two tables by D_800D5F64 (clamped to 0-2), 6 quits to the module the flags at 0xB4 and 0xBC pick. func_8004AC78 and func_8004B480 are declared int (chunk_29 has the latter so; the global load after the call takes the original's $v1). D_800C57F8 is declared 8 bytes long (-G8 small data to cc1: its address one la) and D_800C57EC is the header's array (split).
extern int D_800C57F8s[2] __asm__("D_800C57F8");
int CModuleMenuFrame(CModuleMenu *o) {
    int s;

    CModuleKeepFrame(o);
    SceneFrame(o->m_A4);
    {
        Scene *a = o->m_A4;

        a->m_04 = o->m_64;
        s = a->m_state;
    }
    switch (s) {
    case 4:
        func_800AFC0C(o->m_60, o);
        SceneKeysInit(o->m_A4);
        o->m_A4->m_state = 3;
        break;
    case 7: {
        CModuleMenuQuit(o);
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
            D_800D5F64 = r;
            {
                int k;

                // Two nested do { } while (0)s weigh the scaled index's set by two loop levels: with 7 references it outranks D_800C57F8's la in local alloc and keeps $v1, while the shift written first stays above D_800C57EC's lui/addiu in both schedulers.
                do {
                    do {
                        k = r << 2;
                    } while (0);
                } while (0);
                int c = *(int *)(k + (char *)D_800C57EC);
                int b = *(int *)(k + (char *)D_800C57F8s);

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
                if (o->m_A4->m_layer.m_58h[1] >= o->m_A4->m_layer.m_54) {
                    VCALLD1(gDisplay, 4, 0);
                    CModuleMenuQuit(o);
                    o->m_B8 = 1;
                    o->m_BC[0] = 0;
                    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2, &D_800CB2C0,
                                     7);
                    D_800D49EC = s;
                }
            } else {
                CModuleMenuQuit(o);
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
        } else if (((Stage27c *)o->m_A4->m_varBuf)->m_1C) {
            CModuleMenuQuit(o);
            D_800D5FC8 = gGameFlagIndex;
            func_8004B480();
        } else {
            CModuleMenuQuit(o);
            ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2, &D_800CB2C0, 7);
        }
        break;
    }
    if (o->m_display != -1) {
        DisplayTableGet(&gDisplayTable, o->m_display)->m_14 |= 1;
    }
    return 1;
}

void CModuleMenuQuit(CModuleMenu *o) {
    ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, o);
    if (o->m_A4) {
        SceneFree(o->m_A4, 1, 1);
    }
}

int CModuleMenuAttach(CModuleMenu *o) {
    int r = 0;
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

    if (p) {
        r = CModuleKeepSetLayout(o, 1, 1);
        if (r) {
            func_80087900((struct Set27 *)o->m_78, 0x3C, 0x3C);
            if (p->m_08 == 6) {
                int v;
                int a;

                p->m_180 = 1;
                *(int *)p->m_bg = 0; // the colour and m_16F
                p->m_x = ((Stage27b *)o->m_A4->m_shared)->m_FC;
                p->m_y = ((Stage27b *)o->m_A4->m_shared)->m_100;
                DisplayApplySettings(p);
                p->m_hook = SceneDisp;
                p->m_hookArg = o->m_A4;
                p->m_17C = 0;
                r = 1;
                v = func_800B5A1C();
                a = v - 0x8000;
                printf(D_800C5BDC, v);
                VCALLD1(p, 12, (a / 2) & ~3);
            }
        }
    }
    if (!r) {
        VCALL(o, 21);
    }
    return r;
}

void CModuleMenuDetach(CModuleMenu *o) {
    Display *p = DisplayTableGetDisplay(&gDisplayTable, o->m_display);

    if (p->m_08 == 6) {
        p->m_hook = 0;
        p->m_17C = 1;
        p->m_180 = 0;
        DisplayApplySettings(p);
    }
    CModuleKeepDetach(o);
}

void func_800489E4(Obj27b *o, int f) {
    CobjetDtor27(o, f);
}

void func_80048A04(Obj27b *o, int f) {
    o->m_50 = D_800C5CC8;
    CobjetDtor27(o, f);
}

/* The rest of the file's .data (0x800C5A80): the menu's tables, its strings
 * (chunk27.h), then what GCC writes at the end of the file: CModuleMenu's
 * vtable, two small ones, and chunk_26's zero table (CModuleMenuInit's m_60),
 * with chunk_35's D_800C5E09 a second name in its last bytes. 26/27 are one
 * file: chunk_26's data is before (0x800C56B0) and in this run. */
// clang-format off
int D_800C5A80_def[18] __asm__("D_800C5A80") = {
    104, 106, 102, 99, 100, 101, 95, 111, 105, 103, 96, 97, 97, 107, 109, 98, 107, 110,
};
int D_800C5AC8_def[18] __asm__("D_800C5AC8") = {
    105, 106, 95, 96, 103, 111, 104, 99, 100, 101, 102, 109, 110, 107, 107, 108, 97, 98,
};
int D_800C5B10_def[18] __asm__("D_800C5B10") = {
    122, 124, 120, 117, 118, 119, 113, 129, 123, 121, 114, -1, -1, -1, -1, -1, -1, -1,
};
int D_800C5B58_def[18] __asm__("D_800C5B58") = {
    123, 124, 113, 114, 121, 129, 122, 117, 118, 119, 120, -1, -1, -1, -1, -1, -1, -1,
};
// clang-format on
Words27 D_800C5BA0 = {1, 1, 0};
Words27 D_800C5BAC = {2, 1, 0};
char D_800C5BB8[] = "Go End Cine\n";
char D_800C5BC8[] = "data\\cineendr.dxr";
char D_800C5BDC[] = "available mem : %d\n";
extern "C" {
void func_8003FF44(), func_8003FF3C(), func_8003FF34(), func_8003FF2C(), func_8003FF24();
void func_8003FF1C(), func_8003FF14(), func_8003FF0C(), func_8003FF04(), func_8003FEFC();
VtEntry gCModuleMenuVtable_def[25] __asm__("_vt.11CModuleMenu") = {
    VT_NONE,
    VT_FUNC(CModuleMenuDelete),
    VT_FUNC(CModuleKeepCreate),
    VT_FUNC(CModuleMenuStart),
    VT_FUNC(CModuleMenuDraw),
    VT_FUNC(CModuleMenuFrame),
    VT_FUNC(CModuleKeepStop),
    VT_FUNC(CModuleMenuDestroy),
    VT_FUNC(func_8003FF44),
    VT_FUNC(func_8003FF3C),
    VT_FUNC(func_8003FF34),
    VT_FUNC(func_8003FF2C),
    VT_FUNC(func_8003FF24),
    VT_FUNC(func_8003FF1C),
    VT_FUNC(func_8003FF14),
    VT_FUNC(func_8003FF0C),
    VT_FUNC(func_8003FF04),
    VT_FUNC(func_8003FEFC),
    VT_FUNC(CModuleMenuDisplayOn),
    VT_FUNC(CModuleMenuDisplayOff),
    VT_FUNC(CModuleMenuAttach),
    VT_FUNC(CModuleMenuDetach),
    VT_FUNC(CModuleSetActive),
    VT_FUNC(CModuleSetVisible),
    VT_FUNC(func_8003FE78),
};
VtEntry D_800C5CB8_def[2] __asm__("D_800C5CB8") = {VT_NONE, VT_FUNC(func_800489E4)};
VtEntry D_800C5CC8_def[2] __asm__("D_800C5CC8") = {VT_NONE, VT_FUNC(func_80048A04)};
}
int D_800C5CD8_def[77] __asm__("D_800C5CD8") = {0};
__asm__(".globl D_800C5E09\n.set D_800C5E09, D_800C5CD8 + 0x131");
