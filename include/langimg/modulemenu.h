#ifndef LANGIMG_MODULEMENU_H
#define LANGIMG_MODULEMENU_H

// CModuleMenu's file's types and declarations (modulemenu.cpp, the old
// chunk_27), shared with CModuleMr3's file (modulemr3.cpp).

#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/menupages.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/picture.h"
#include "langimg/rumble.h"
#include "langimg/scene.h"
#include "langimg/screen.h"
#include "langimg/sfx.h"
#include "langimg/vrm.h"
#include "psyq.h"

extern "C" {

// What the scene's m_varBuf points at (scene.h)
struct Stage27c {
  u8 m_00[0x1C];
  int m_1C;
};

// An object on Cobjet: its vtable at 0x50
struct Obj27b {
  u8 m_00[0x50];
  void *m_50;
};

#define VCALL(o, i)                                                            \
  ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
// The display's (its vtable is m_vt)
#define VCALLD1(o, i, a)                                                       \
  (((int (*)(void *, int))(o)->m_vt[i].m_func)(                                \
      (char *)(o) + (o)->m_vt[i].m_delta, a))
#define VCALLD(o, i)                                                           \
  (((int (*)(void *))(o)->m_vt[i].m_func)((char *)(o) + (o)->m_vt[i].m_delta))
#define VCALL1(o, i, a)                                                        \
  (((int (*)(void *, int))(o)->m_vtable[i].m_func)(                            \
      (char *)(o) + (o)->m_vtable[i].m_delta, a))

// The class table's CobjetVFonts and CobjetEnvMap (CModuleMenuStart makes one
// of each): their vtables, a destructor each. CobjetVFonts' are this file's
// copies of chunk_28's
// (_vt.12CobjetVFonts, _._12CobjetVFonts; docs/decomp.md, "A chunk's copy of a
// function")
extern u8 gCobjetVFontsVtable_27[];
void CobjetDtor27(void *o, int f) asm("_._6Cobjet");
extern char gAvailableMemFormat[];
struct Buf27; // chunk_58's buffer
// The main menus' named data (gMenuBindings' m_data): CModuleMenuStart sets
// their values. chunk_69 defines it; not in menupages.h, as a declaration there
// comes before chunk_69's own and moves gMenuData before gMenuDataRefs in its
// .sbss
extern SceneNamed gMenuData[15];
// What D_800C9CEC points at (0x144 bytes, given to the track pages WORLD,
// SRCHAMP, SRSINGLE, DRAGSTER, TRIAL and TRAFFIC): four tables of 18 VRM
// textures, a picture's work buffer and two VRAM places
struct Snd27 {
  void *m_00[18];
  void *m_48[18];
  void *m_90[18];
  void *m_D8[18];
  WorkBuf m_120; // 0x2400 bytes
  int m_12C, m_130, m_134, m_138;
  int m_13C;
  int m_140;
};
extern Snd27 *D_800C9CEC;
extern void *D_800C5868;
extern char gEndCineMessage[], gEndCinePath[];
void CobjetEnvMapDelete(Obj27b *o, int f) __asm__("_._12CobjetEnvMap");
void CobjetVFontsDelete_27(Obj27b *o, int f);
extern int D_800C57EC[], D_800C57F8[];
extern int D_800CB2C0;
void BackdropSetView(void *v, int i, Screen *t, int a);
extern s8 D_800C9D74;
// gamestate.h's D_800D5FCC and D_800D5FD0 as the two-word array chunk_27 stores
// through (one symbol for both stores)
extern int D_800D5FCC_arr[2] __asm__("D_800D5FCC");
}

#endif
