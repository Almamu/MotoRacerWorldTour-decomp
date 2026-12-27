#include "common.h"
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
void func_800A22F8(int a) {
    D_800C9F34 = a;
}

/* n bytes of d set to c, by words where it can. */
void MemFill(void *dst, u32 c, int n) {
    u8 *d = (u8 *)dst;
    int k;

    if (n >= 7) {
        c |= c << 8;
        c |= c << 16;
        k = 4 - ((u32)d & 3);
        n -= k;
        while (k) {
            *d++ = c;
            k--;
        }
        k = n >> 2;
        n &= 3;
        while (k) {
            *(u32 *)d = c;
            d += 4;
            k--;
        }
    }
    while (n) {
        *d++ = c;
        n--;
    }
}
