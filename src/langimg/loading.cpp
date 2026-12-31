#include "langimg/loading.h"
#include "cdaudio.h"
#include "common.h"
#include "input.h"
#include "langimg/archive.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/module.h"
#include "langimg/picture.h"
#include "langimg/strutil.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include <libetc.h>
#include <libgpu.h>
#include <libgte.h>
#include <stdlib.h>

/* The loading screen's file (loading.h): the spinner, a picture shown full
 * screen, GameInit and the VRAM bank's table (docs/source_files.md;
 * docs/matching/issue-73-langimg-chunk72.md) */

// A three-point Gouraud line (LINE_G3) as words
struct LineG3Words {
  u32 m_tag;
  u32 m_colour0;
  u32 m_xy0;
  u32 m_colour1;
  u32 m_xy1;
  u32 m_colour2;
  u32 m_xy2;
};
void GameInitHook(void);
extern s8 gGameInitDone;
void RaceFlagsClear(u32 *p) { *p = 0; }

/* The loading spinner: 32 lines out from (460, 425), their length
 * swinging between 11 and 16. */
void Loading::DrawSpinner(void) {
  LineG3Words p;
  LineG3Words *l = &p;
  int a, r;

  p.m_tag = 0x06000000;
  l->m_colour0 = 0x30007F7F;
  l->m_colour1 = 0x7F;
  l->m_colour2 = 0x7F;
  l->m_xy0 = 0x01A901CC;
  r = 16 - s_spinnerSize;
  for (a = 0; a < 0x1000;) {
    int n;

    l->m_xy1 = (u16)(r * rcossin_tbl[a & 0xFFF][0] / 4096 + 0x1CC) |
               ((r * rcossin_tbl[a & 0xFFF][1] / 4096 + 0x1A9) << 16);
    n = a + 0x80;
    l->m_xy2 = (u16)(r * rcossin_tbl[n & 0xFFF][0] / 4096 + 0x1CC) |
               ((r * rcossin_tbl[n & 0xFFF][1] / 4096 + 0x1A9) << 16);
    DrawPrim(l);
    a = n;
  }
  s_spinnerSize += s_spinnerStep;
  if (s_spinnerStep > 0) {
    if (s_spinnerSize >= 5) {
      s_spinnerStep = -1;
    }
  } else if (s_spinnerSize <= 0) {
    s_spinnerStep = 1;
  }
}

/* A picture shown full screen: the named one, or the default one. */
void Loading::ShowPicture(int x, const char *name) {
  WorkBuf b;
  RECT r;
  void *work;

  DrawSync(0);
  VSync(0);
  work = malloc(0x7000);
  if (work) {
    u8 *img;

    if (name) {
      img = (u8 *)Archive::LoadFile(name, 0, 0);
    } else {
      img = 0;
    }
    if (!img) {
      img = (u8 *)Archive::LoadFile(s_defaultPicture, 0, 0);
    }
    r.w = 512;
    r.h = 512;
    r.x = 0;
    r.y = 0;
    ClearImage(&r, 0, 0, 0);
    DrawSync(0);
    SetDispMask(0);
    b.Set(work, 0x7000);
    b.DecodePicture((BsPicture *)(img + 4), 1, 0, 0, 0);
    DrawSync(0);
    b.DecodePicture((BsPicture *)(img + 4), 1, 0, 0x100, 0);
    DrawSync(0);
    SetDispMask(1);
    if (img) {
      free(img);
    }
    CdDaSetWaitCallback((void (*)(int))DrawSpinner);
    if (work) {
      free(work);
    }
  }
}

/* The game started: its state, the GTE, the sound, the loading spinner, the
 * display and its primitives' layout. */
// The state's address is one `la` (small data to cc1 at -G5956), which can't
// go into GameState::Reset's delay slot: the 1 kept in $s0 goes there.
int GameInit(void) {
  DisplayHolder *g;
  int on = 1;

  GameInitHook();
  gGameState.Reset();
  ResetCallback();
  InitGeom();
  InputInit(0, 2);
  InputSetModes(0x16);
  InputSetRumbleModes(1);
  Cd::Start(0);
  CdDaSetWaitCallback((void (*)(int))Loading::DrawSpinner);
  gGameInitDone = on;
  gMr3ModuleRunner.Tick(1);
  g = new DisplayHolder(-1, -1, 0x200, 0x100, DisplayBase::KIND_PLAYSTATION);
  gDisplayTable.Add(g);
  g->m_display->MakeScreens(
      0xE, 2, 8, 4, g->m_display->m_width, g->m_display->m_height, on,
      ScreenList::MAKE_OT | ScreenList::MAKE_OT_SECOND, 2, 0, 2, 0, 7, on, 2,
      on, 2, on, 2, on, 2, on, 2, on, 2, on, 7, on, 2, 0, 2, 0, 2, 0, 2, 0, 2,
      0, 2, 0, 2, 0, 7, on, 2, 0, 2, 0, 2, 0, 0x800, 0xC0);
  gDisplay = g->m_display;
  SetGeomScreen(0x100);
  Archive::OpenMain();
  return 1;
}

void GameStartHook(void) {}

void Vrm::FillTable(void) {
  int i = 0;
  void **out = s_table;
  int *ids = s_tableHashes;

  for (; i < 163; i++) {
    VrmChunk *e = Vrm::FindChunk(*ids);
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
int Loading::s_spinnerSize = 0;
int Loading::s_spinnerStep = 1;
char Loading::s_defaultPicture[] = "data\\Final\\fl256.bs";
int *Vrm::s_tableHashes = 0;
int Loading::s_startPhase = 1;

/* This file's .sbss (0x800CC030; docs/data_map.md, ".bss"): the VRAM bank's
 * chunks by id (Vrm::FillTable fills the first 163), 0x490 bytes, all that's
 * left before the libraries'. */
/* Before it on 8 (the word at 0x800CBF24 is the alignment of this file's .sbss,
 * as at chunk_07c's start): 0x108 bytes nothing reads (docs/data_map.md,
 * ".bss") */
int Loading::s_unreadWords[66];
void *Vrm::s_table[292];
