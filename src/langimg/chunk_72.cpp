#include "common.h"
#include "match.h"
#include "psyq.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/archive.h"
#include "langimg/vrm.h"
#include "langimg/loading.h"
#include "langimg/gamestate.h"

/* The game state's functions (gamestate.h), the start-up and the loading
 * screens, the CD reader (docs/matching/issue-73-langimg-chunk72.md) */

extern "C" {

extern int D_800C9F34;
extern int gGameCurChamp[];         // not one of the small globals
extern ChampProgress gGameChamps[]; // gGameState's m_settings.m_champ
void func_80015210(void);
void func_800152E4(void);
void func_80014CB8(void);
int _card_chan(void);
extern int D_800C9D60[];
extern int *D_800C9EEC[]; // an array: its address is taken apart (lui, then lw %lo)
extern int D_800BC88C[];  // where m_flagPtrs[0] and [3] point
extern int D_800D4958[];  // gGameState's m_settings.m_flags[4]

int TestEvent(int ev);
int CdInit(void);
void func_800A7660(int a);
void func_80015684(int a);
int func_80015650(void);
extern int *D_800C9F30;
extern char *D_800CC030[];

void func_800A1B54(void);
extern int D_800D4790[];
void qsort(void *base, int n, int size, int (*cmp)(int *, int *));

int DisableEvent(int ev);
int CloseEvent(int ev);
int printf(const char *fmt, ...);
void *malloc(unsigned int n);
// A work buffer (chunk_58's Buf58)
struct Buf72 {
    void *m_00;
    int m_04;
    int m_08;
};
Buf72 *func_80086E68(Buf72 *b);
void func_80086E7C(Buf72 *b, int f);
void func_80086F14(Buf72 *b, void *p, int n);
int func_80087468(Buf72 *b, void *img, int c, int d, int e, int f);
void func_80015678(void (*f)(void));
// A three-point Gouraud line (LINE_G3) as words
struct Line72 {
    u32 m_tag;
    u32 m_c0;
    u32 m_xy0;
    u32 m_c1;
    u32 m_xy1;
    u32 m_c2;
    u32 m_xy2;
};
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void DrawPrim(void *p);
void *func_800B5730(void *p, int size);

void *__builtin_new(unsigned int n);
void func_8009793C(void);
void func_800AEBF0(int a, int b);
void func_800AFB8C(int a);
void func_800B0258(int a);
void ModuleRunnerTick(char *s, int a);
// It ends with func_80087A58's call, whose result it leaves in $v0
int func_80078C78(Display *o, int a, int b, int c, int e, int f, int g, int h, int i, ...);
extern s8 D_800C9D3C;
extern char gModuleRunner[];

void func_800A1B4C(void);
void func_800A2290(void);
void func_800A22B0(void);
int func_800A22D0(void);
void func_800A22D8(void);
void func_800A22F8(int a);
}
void func_800A164C(u32 *p) {
    *p = 0;
}

/* The loading spinner: 32 lines out from (460, 425), their length
 * swinging between 11 and 16. */
void LoadingSpinnerDraw(void) {
    Line72 p;
    Line72 *l = &p;
    int a, r;

    p.m_tag = 0x06000000;
    l->m_c0 = 0x30007F7F;
    l->m_c1 = 0x7F;
    l->m_c2 = 0x7F;
    l->m_xy0 = 0x01A901CC;
    r = 16 - gSpinnerSize;
    for (a = 0; a < 0x1000;) {
        int n;

        l->m_xy1 = (u16)(r * gSinCosTable[a & 0xFFF][0] / 4096 + 0x1CC) |
                   ((r * gSinCosTable[a & 0xFFF][1] / 4096 + 0x1A9) << 16);
        n = a + 0x80;
        l->m_xy2 = (u16)(r * gSinCosTable[n & 0xFFF][0] / 4096 + 0x1CC) |
                   ((r * gSinCosTable[n & 0xFFF][1] / 4096 + 0x1A9) << 16);
        DrawPrim(l);
        a = n;
    }
    gSpinnerSize += gSpinnerStep;
    if (gSpinnerStep > 0) {
        if (gSpinnerSize >= 5) {
            gSpinnerStep = -1;
        }
    } else if (gSpinnerSize <= 0) {
        gSpinnerStep = 1;
    }
}

/* A picture shown full screen: the named one, or the default one. */
void ShowPicture(int x, char *name) {
    Buf72 b;
    RECT r;
    void *work;

    func_80086E68(&b);
    DrawSync(0);
    VSync(0);
    work = malloc(0x7000);
    if (work) {
        u8 *img;

        if (name) {
            img = (u8 *)LoadFile(name, 0, 0);
        } else {
            img = 0;
        }
        if (!img) {
            img = (u8 *)LoadFile(gDefaultPicture, 0, 0);
        }
        r.w = 512;
        r.h = 512;
        r.x = 0;
        r.y = 0;
        ClearImage(&r, 0, 0, 0);
        DrawSync(0);
        SetDispMask(0);
        func_80086F14(&b, work, 0x7000);
        func_80087468(&b, img + 4, 1, 0, 0, 0);
        DrawSync(0);
        func_80087468(&b, img + 4, 1, 0, 0x100, 0);
        DrawSync(0);
        SetDispMask(1);
        if (img) {
            free(img);
        }
        func_80015678(LoadingSpinnerDraw);
        if (work) {
            free(work);
        }
    }
    func_80086E7C(&b, 2);
}

/* The game started: its state, the GTE, the sound, the loading spinner, the
 * display and its primitives' layout. */
// The state's address is one `la` (gGameStateSmall, declared small), which
// can't go into GameStateReset's delay slot: the 1 kept in $s0 goes there.
int GameInit(void) {
    DisplayHolder *g;
    int on = 1;

    func_8009793C();
    GameStateReset((GameState *)&gGameStateSmall);
    ResetCallback();
    InitGeom();
    func_800AEBF0(0, 2);
    func_800AFB8C(0x16);
    func_800B0258(1);
    CdStart(0);
    func_80015678(LoadingSpinnerDraw);
    D_800C9D3C = on;
    ModuleRunnerTick(gModuleRunner, 1);
    g = DisplayHolderInit((DisplayHolder *)__builtin_new(0x20), -1, -1, 0x200, 0x100, 6);
    DisplayTableAdd(&gDisplayTable, g);
    func_80078C78(g->m_display, 0xE, 2, 8, 4, g->m_display->m_0C, g->m_display->m_10, on, 0x44, 2,
                  0, 2, 0, 7, on, 2, on, 2, on, 2, on, 2, on, 2, on, 2, on, 7, on, 2, 0, 2, 0, 2, 0,
                  2, 0, 2, 0, 2, 0, 2, 0, 7, on, 2, 0, 2, 0, 2, 0, 0x800, 0xC0);
    gDisplay = g->m_display;
    SetGeomScreen(0x100);
    OpenMainArchive();
    return 1;
}

void func_800A1B4C(void) {
}

void func_800A1B54(void) {
    int i = 0;
    char **out = D_800CC030;
    int *ids = D_800C9F30;

    for (; i < 163; i++) {
        VrmChunk *e = VrmFindChunk(*ids);
        char *p = 0;

        if (e) {
            p = gVrmData + e->m_offset;
        }
        *out++ = p;
        ids++;
    }
}

/* The loading screen's .data (0x800C9F14): the spinner's state, the default
 * picture, then two words chunk_72b and chunk_72c read too */
int gSpinnerSize = 0;
int gSpinnerStep = 1;
char gDefaultPicture[] = "data\\Final\\fl256.bs";
int *D_800C9F30 = 0;
int D_800C9F34 = 1;

/* This file's .sbss (0x800CC030; docs/data_map.md, ".bss"): the VRAM bank's
 * chunks by id (func_800A1B54 fills the first 163), 0x490 bytes, all that's
 * left before the libraries'. Other chunks read entries by names of their
 * own. */
/* Before it on 8 (the word at 0x800CBF24 is the alignment of this file's .sbss,
 * as at chunk_07c's start): 0x108 bytes nothing reads (docs/data_map.md, ".bss") */
extern "C" {
int D_800CBF28[66];
char *D_800CC030_def[292] asm("D_800CC030");
}
__asm__(".globl D_800CC078, D_800CC07C, D_800CC084, D_800CC088, D_800CC0A4, D_800CC0C4, "
        "D_800CC0E8, D_800CC1F0, D_800CC28C, D_800CC2A8");
SECOND_NAME("D_800CC078", "D_800CC030 + 0x48");
SECOND_NAME("D_800CC07C", "D_800CC030 + 0x4C");
SECOND_NAME("D_800CC084", "D_800CC030 + 0x54");
SECOND_NAME("D_800CC088", "D_800CC030 + 0x58");
SECOND_NAME("D_800CC0A4", "D_800CC030 + 0x74");
SECOND_NAME("D_800CC0C4", "D_800CC030 + 0x94");
SECOND_NAME("D_800CC0E8", "D_800CC030 + 0xB8");
SECOND_NAME("D_800CC1F0", "D_800CC030 + 0x1C0");
SECOND_NAME("D_800CC28C", "D_800CC030 + 0x25C");
SECOND_NAME("D_800CC2A8", "D_800CC030 + 0x278");
