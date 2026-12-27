#include "common.h"

/* The end of CModuleMr3's file (docs/source_files.md: chunk_27a, chunk_27b and
 * this, three objects for their flags): from func_8004970C to func_80049AE8, its
 * static initializer. It defines the file's data (0x800C5E18-0x800C5F28: the
 * colours, then CModuleMr3's vtable). */
#include "match.h"
#include "langimg/display.h"
#include "langimg/sdf.h"
#include "langimg/timer.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/vrm.h"
#include "langimg/rumble.h"
#include "langimg/racepanel.h"
#include "langimg/vtable.h"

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
// The same word again under a second name: not one of the chunk's small globals, so maspsx
// reads it with lui/lw, as func_80049B9C does
extern int D_800C5E2C_far;
SECOND_NAME("D_800C5E2C_far", "D_800C5E2C");
extern char D_800C5E3C[];
extern char D_800D4798;
extern int gCobjetAnims;
extern int D_800CB2C0; // small
extern int D_800C4938;
extern int gModels;
extern int D_800CBE90;
extern int D_800CBE94;
extern int gGameMode;  // the mode (8 a championship)
extern int gGameSeats; // a Blk28, declared small
extern int D_800D5F70; // a Blk28b, declared small
// The race's settings (func_8004AFBC)
struct Tab28 {
    u8 m_00[0x18];
    int m_18;
    int m_1C, m_20, m_24; // the settings for the modes 3, 2 and 1
    int m_28[4][2];       // by player: two values
};
extern Tab28 gGameSettings;
extern int gGameSettingsSmall __asm__("gGameSettings"); // declared small: its address one la
extern int D_800D48B0[];
extern int D_800D48B0_la __asm__("D_800D48B0"); // declared small: its address one la
extern "C" {}
// A screen's layout (60 bytes, chunk_29's Sc29)
// The memory display's owner
// The display's vtable: the entry at 0x60
extern "C" {}

// The four values of a screen, then a sound set from them

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
int VSync(int mode);
void CModuleKeepDetach(Game28 *g);
void func_80050CA4(void *p);
int func_8004AFBC(void);
void HudFeedDelete(void *p, int f);
void ReplayPathInit(void *p);
void ReplayPathDelete(void *p, int f);
void func_8008A06C(Snd28 *s);
void func_8008A0C0(Snd28 *s, int f);
void func_8004970C(Game28 *g);
void func_800497AC(Game28 *g);
void func_800544A0(Game28 *g);
void ReplayPathFree(void *p);
void CModuleKeepStop(Game28 *g);
void CModuleKeepDestroy(Game28 *g);
void func_800498E4(Game28 *g);
void func_800499B8(Game28 *g);
char *func_800499DC(int i);
void func_80049A24(void);
void func_80049AE8(void);
char *func_80049B9C(int i, int x, int f);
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

/* The file's .data (0x800C5E18), all named (this chunk's strings are in
 * .rodata: no -fwritable-strings): a header's colours, the start of the file,
 * a word and the pointer to it read with $gp, the module's name and its
 * level's file, CModuleMr3's vtable (its entries chunk_28's to chunk_38's;
 * GCC wrote it here, before the rest of the file's data), the scene's
 * files, the class table's names, the screens' layouts and two strings. */
static int sColours[4] = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int D_800C5E28 = 0;
int *D_800C5E2C_def __asm__("D_800C5E2C") = &D_800C5E28;
char D_800C5E30[] = "CModuleMr3";
char D_800C5E3C[] = "Data\\Final\\%s%s.Vrm";
extern "C" {
void Vt28Mr3Delete() __asm__("_._10CModuleMr3");
void Mr3Setup(), Mr3Start(), func_8005215C(), func_800549EC();
void func_8003FF44(), func_8003FF3C(), func_8003FF34(), func_8003FF2C(), func_8003FF24();
void func_8003FF1C(), func_8003FF14(), func_800547F4(), func_8003FF04(), func_8003FEFC();
void CModuleMr3DisplayOn(), CModuleMr3DisplayOff(), CModuleMr3Attach();
void Vt28SetActive() __asm__("SetActive__7CModulei");
void Vt28SetVisible() __asm__("SetVisible__7CModulei");
void func_8003FE78(), Mr3SetupRace();
VtEntry gCModuleMr3Vtable_def[27] __asm__("_vt.10CModuleMr3") = {
    VT_NONE,
    VT_FUNC(Vt28Mr3Delete),
    VT_FUNC(Mr3Setup),
    VT_FUNC(Mr3Start),
    VT_FUNC(func_8005215C),
    VT_FUNC(func_800549EC),
    VT_FUNC(func_800497AC),
    VT_FUNC(func_800498E4),
    VT_FUNC(func_8003FF44),
    VT_FUNC(func_8003FF3C),
    VT_FUNC(func_8003FF34),
    VT_FUNC(func_8003FF2C),
    VT_FUNC(func_8003FF24),
    VT_FUNC(func_8003FF1C),
    VT_FUNC(func_8003FF14),
    VT_FUNC(func_800547F4),
    VT_FUNC(func_8003FF04),
    VT_FUNC(func_8003FEFC),
    VT_FUNC(CModuleMr3DisplayOn),
    VT_FUNC(CModuleMr3DisplayOff),
    VT_FUNC(CModuleMr3Attach),
    VT_FUNC(func_8004970C),
    VT_FUNC(Vt28SetActive),
    VT_FUNC(Vt28SetVisible),
    VT_FUNC(func_8003FE78),
    VT_FUNC(Mr3SetupRace),
    VT_FUNC(func_800499B8),
};
}

/* The .sbss of CModuleMr3's file (0x800CAE90-0x800CB1C0; docs/data_map.md,
 * ".bss"), after func_80049AE8, the file's static initializer: the two replay
 * paths (0x118 bytes each) and the pair of 0x74-byte objects, with their users
 * counts (D_800CB1BC the played path's, D_800CAFAC the recorded one's,
 * D_800CAFA8 the pair's), under names of their own so the order is theirs.
 * Other chunks read words inside them by names of their own (second names).
 * D_800CAFB0 and D_800CB1B8 are words nothing reads. */
extern "C" {
char gReplayPathPlayed_def[0x118] asm("gReplayPathPlayed");
int D_800CAFA8_def asm("D_800CAFA8");
int D_800CAFAC_def asm("D_800CAFAC");
int D_800CAFB0_def[2] asm("D_800CAFB0");
Snd28 D_800CAFB8_def[2] asm("D_800CAFB8");
char gReplayPathRecorded_def[0x118] asm("gReplayPathRecorded");
int D_800CB1B8_def asm("D_800CB1B8");
int D_800CB1BC_def asm("D_800CB1BC");
}
__asm__(".globl D_800CAF80, D_800CB014, D_800CB02C, D_800CB088, D_800CB190, D_800CB194");
SECOND_NAME("D_800CAF80", "gReplayPathPlayed + 0xF0");
SECOND_NAME("D_800CB014", "D_800CAFB8 + 0x5C");
SECOND_NAME("D_800CB02C", "D_800CAFB8 + 0x74");
SECOND_NAME("D_800CB088", "D_800CAFB8 + 0xD0");
SECOND_NAME("D_800CB190", "gReplayPathRecorded + 0xF0");
SECOND_NAME("D_800CB194", "gReplayPathRecorded + 0xF4");
