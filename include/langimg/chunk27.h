#ifndef LANGIMG_CHUNK27_H
#define LANGIMG_CHUNK27_H

// chunk_27's types and declarations, shared with CModuleMr3's file (chunk_27a).

#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "langimg/vrm.h"
#include "langimg/menupages.h"
#include "langimg/screen.h"
#include "langimg/rumble.h"
#include "langimg/gamestate.h"

extern "C" {
// A GCC 2 vtable entry
struct VtEntry27 {
    short m_delta;
    short m_index;
    int (*m_func)(void *self);
};

// What the scene's m_shared and m_varBuf point at (scene.h)
struct Stage27b {
    u8 m_00[0xFC];
    int m_FC;
    int m_100;
};
struct Stage27c {
    u8 m_00[0x1C];
    int m_1C;
};

// An object on Cobjet: its vtable at 0x50
struct Obj27b {
    u8 m_00[0x50];
    void *m_50;
};

#define VCALL(o, i) ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
// The display's (its vtable is m_vt)
#define VCALLD1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta, a))
#define VCALLD(o, i) (((int (*)(void *))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta))
#define VCALL1(o, i, a) \
    (((int (*)(void *, int))(o)->m_vtable[i].m_func)((char *)(o) + (o)->m_vtable[i].m_delta, a))

// The class table's CobjetVFonts and CobjetEnvMap (CModuleMenuStart makes one of each): their
// vtables, a destructor each. CobjetVFonts' are this file's copies of chunk_28's
// (_vt.12CobjetVFonts, _._12CobjetVFonts; docs/decomp.md, "A chunk's copy of a function")
extern u8 gCobjetVFontsVtable_27[];
extern int D_800D5F6C;
extern int D_800D5FC8;
void CobjetDtor27(void *o, int f) asm("_._6Cobjet");
void __builtin_vec_delete(void *p);
// module.h's gModuleRunner declared small (an int), as chunk_26 does
extern int gModuleRunnerS __asm__("gModuleRunner");
void ReplayInputDelete(void *p, int f);
void func_80050850(Race *r, int a);
int func_8004B900(CModuleMr3 *o, CModuleGameMenu *m);
int func_8004B844(CModuleMr3 *o, CModuleGameMenu *m);
void func_80087900(struct Set27 *s, int a, int b);
int func_800B5A1C(void);
int printf(const char *fmt, ...);
extern char D_800C5BDC[];
int CModuleMenuAttach(CModuleMenu *o);
void CModuleMenuDestroy(CModuleMenu *o);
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
extern int D_800D5FCC[2]; // and D_800D5FD0
extern int D_800C4938, D_800CBE90, D_800CBE94;
extern char D_800C5BB8[], D_800C5BC8[];
void MusicStop(int a);
void SfxUnloadMenu(void);
void WorkBufFree(void *b);
void WorkBufDelete(void *b, int f);
void __builtin_delete(void *p);
void func_8004BA04(int a);
int CModuleMr3DisplayOn(CModuleMr3 *o);
int CModuleMenuDisplayOn(CModuleMenu *o);
int CModuleMenuDisplayOff(CModuleMenu *o);
int CModuleMenuDraw(CModuleMenu *o);
void CModuleMenuQuit(CModuleMenu *o);
void CModuleMenuDetach(CModuleMenu *o);
void CobjetEnvMapDelete(Obj27b *o, int f) __asm__("_._12CobjetEnvMap");
void CobjetVFontsDelete_27(Obj27b *o, int f);
void func_80048CF4(int a, int b, int *p, int v);
void func_80048CFC(CModuleMr3 *o);
int CModuleMr3DisplayOff(CModuleMr3 *o);
extern int D_800D5F64, D_800D5F68, D_800D49EC, gGameFlagIndex;
extern int D_800D496C, D_800D4970, D_800D5F50, D_800D5F54;
extern int D_800C57EC[], D_800C57F8[];
extern int D_800CB2C0;
int func_8004AC78(int a);
void func_8004AEDC(void);
int func_8004B480(void);
int CModuleMenuFrame(CModuleMenu *o);
void *HudFeedInit(void *p);
void HudFeedAlloc(void *o, int n);
void HudFeedSetScreen(void *o, int a);
void FrustumSetup(Frustum *e, int a, int b, int c, int d, int e2, int f, int g, int h, int i,
                  int j);
void BackdropSetView(void *v, int i, Screen *t, int a);
extern s8 D_800C9D74;
extern int D_800D49A0, D_800D49A4;
int CModuleMr3Attach(CModuleMr3 *o, int f);
}

#endif
