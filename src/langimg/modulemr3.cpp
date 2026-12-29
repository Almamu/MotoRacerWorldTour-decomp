#include "common.h"

/* CModuleMr3's file (docs/source_files.md), GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings: the race module, its constructor,
 * destructor and its displays' handlers (the old chunk_27a), CModuleMr3::Attach
 * (the old chunk_27b) and the old chunk_28's head, to CModuleMr3StaticInit, its
 * static initializer. */

#include "langimg/backdrop.h"
#include "langimg/cobjet.h"
#include "langimg/controls.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/memcard.h"
#include "langimg/menupages.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/picture.h"
#include "langimg/racepanel.h"
#include "langimg/replay.h"
#include "langimg/rumble.h"
#include "langimg/scene.h"
#include "langimg/screen.h"
#include "langimg/sdf.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/vrm.h"
#include "langimg/vtable.h"
#include "langimg/world.h"
#include "match.h"
#include "psyq.h"

// A module's virtual calls (its vtable is m_vtable)
#define VCALL(o, i)                                                            \
  ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))
#define VCALL1(o, i, a)                                                        \
  (((int (*)(void *, int))(o)->m_vtable[i].m_func)(                            \
      (char *)(o) + (o)->m_vtable[i].m_delta, a))

extern "C" {
extern char gCModuleMr3Name[];
extern int gMr3PadHandlers;
}

/* The constructor: chunk_23's, the vtable, its members', then its fields. */
CModuleMr3 *CModuleMr3Init(CModuleMr3 *o) {
  int i;
  int k;

  CModuleKeepInit((CModuleKeep *)o);
  o->m_vtable = gCModuleMr3Vtable;
  RumbleInit(&o->m_rumble);
  {
    Mr3Pair *p = o->m_gaps;
    int n = 1;

    do {
      p->m_behind = p->m_ahead = -1;
      p++;
    } while (--n != -1);
  }
  {
    Frustum *e = o->m_frustums;

    i = 1;
    do {
      FrustumInit(e);
      e++;
    } while (--i != -1);
  }
  {
    Frustum *e = o->m_hudFrustums;

    i = 2;
    do {
      FrustumInit(e);
      e++;
    } while (--i != -1);
  }
  ModelMeshInit(&o->m_mesh);
  {
    Mr3Part *e = o->m_signs;

    i = 1;
    do {
      HudSpriteInit((HudSprite *)e);
      e++;
    } while (--i != -1);
  }
  o->m_kind = 0x10;
  o->m_gameMenu = 0;
  o->m_paused = 0;
  for (k = 0; k < 2; k++) {
    o->m_camPitch[k] = 0;
    o->m_camYaw[k] = 0;
    o->m_410[k] = 0;
    o->m_camDistance[k] = 0x7000;
    o->m_camPointX[k] = 0x15;
    o->m_camPointY[k] = -0x5B;
    o->m_camPointZ[k] = -0xFB;
    o->m_camMode[k] = 4;
    o->m_camCut[k] = 1;
    o->m_bodies[k] = 0;
    o->m_cameras[k] = 0;
    o->m_hudCameras[k] = 0;
    o->m_feeds[k] = 0;
  }
  o->m_354 = 1;
  o->m_34C = 0;
  o->m_padHandlers = (void *)&gMr3PadHandlers;
  o->m_C5C = 0;
  o->m_backdrop = 0;
  memset(o->m_F0, 0, 0x200);
  o->m_trackCam = 0;
  o->m_trackCams = 0;
  o->m_460 = 0;
  o->m_chars = 0;
  o->SetName(gCModuleMr3Name);
  o->m_reset = 0;
  o->m_replayInput = 0;
  o->m_replayInput = ReplayInputInit((ReplayInput *)__builtin_new(0x458));
  o->m_lods = 0;
  o->m_animList = 0;
  o->m_cockpit = 0;
  o->m_traffic = 0;
  o->m_track = 0;
  o->m_textIds = 0;
  o->m_restarts = 0;
  o->m_drawnCount = 0;
  o->m_restart = 0;
  o->m_replaying = 0;
  o->m_viewScale = 1;
  o->m_focal = 0x1000;
  o->m_454 = 0x1000;
  o->m_aiTunings = 0;
  o->m_384 = 0;
  o->m_motors = 0;
  o->m_38C = 0;
  o->m_startAngles = 0;
  o->m_3F0 = 0;
  o->m_buffer = 0;
  o->m_480 = 0;
  o->m_controls = new BikeControls[2];
  o->m_script = 0;
  o->m_map = 0;
  o->m_B0 = 0;
  o->m_replaySizes = 0;
  o->m_demo = 0;
  return o;
}

void CModuleMr3::SetVar(const char *name, int *var, int value) { *var = value; }

static inline int func_80048CFC_is8(void) { return gGameMode == 8; }

void CModuleMr3::EndRace() {
  if (gGameDemo == 0) {
    if (m_race->m_record) {
      ((RecordTable *)m_race->m_record)->ClearRacers();
    }
    if (func_80048CFC_is8() && gGameBonus == -1) {
      m_race->KeepPoints(0);
      GameStateRank((GameState *)&gGameStateSmall);
    }
    if (GameStateRaceDone((GameState *)&gGameStateSmall)) {
      RaceNext(m_gameMenu);
    } else {
      RaceQuitToMenu(m_gameMenu);
    }
  } else {
    RaceQuitToMenu(m_gameMenu);
  }
  m_ended = 1;
}

/* The destructor: its members' destructors, last first, then chunk_23's. */
/* The destructor: its members' destructors, last first, then chunk_23's. */
void CModuleMr3Delete(CModuleMr3 *o, int f) {
  Frustum *e;

  o->m_vtable = gCModuleMr3Vtable;
  if (o->m_controls) {
    __builtin_vec_delete(o->m_controls);
    o->m_controls = 0;
  }
  if (o->m_replayInput) {
    ReplayInputDelete(o->m_replayInput, 3);
    o->m_replayInput = 0;
  }
  ModelMeshDelete(&o->m_mesh, 2);
  if (o->m_hudFrustums) {
    e = o->m_hudFrustums + 3;
    while (o->m_hudFrustums != e) {
      FrustumDelete(--e, 2);
    }
  }
  if (o->m_frustums) {
    e = o->m_frustums + 2;
    while (o->m_frustums != e) {
      FrustumDelete(--e, 2);
    }
  }
  CModuleDelete(o, f);
}

/* Each frustum given its screen's lens: the players', the race's, then the
 * others'. */
int CModuleMr3::DisplayOn() {
  Display *p = gDisplayTable.GetDisplay(m_display);
  int r = VCALL1(this, 20, 1);

  if (r) {
    int n = 1;
    int i;
    Screen *t;

    if (m_race->m_mode & 0xA8) {
      n = 2;
    }
    i = n - 1;
    do {
      t = (Screen *)p->SelectScreen(m_viewScreen[i]);
      FrustumSetLens(&m_frustums[i], &t->m_lens);
      t->m_focal = m_focal;
      t->m_F4 = m_454;
      t->m_camera = m_cameras[i];
      i--;
    } while (i >= 0);
    FrustumSetLens(&gFrustum, &p->m_screens.Get(m_viewScreen[0])->m_lens);
    for (i = 2; i >= 0; i--) {
      if (i < n || i == 2) {
        if (i == 2) {
          t = (Screen *)p->SelectScreen(2);
        } else {
          t = (Screen *)p->SelectScreen(m_hudScreen[i]);
        }
        FrustumSetLens(&m_hudFrustums[i], &t->m_lens);
        t->m_camera = m_hudCameras[i];
      }
    }
  }
  return r;
}

int CModuleMr3::DisplayOff() {
  int v = VCALL(this, 21);
  int r = 0;

  if (v) {
    r = this->CModule::DisplayOff() != 0;
  }
  return r;
}

/* The old chunk_27b: chunk_27 cut at CModuleMr3::Attach
 * (docs/matching/issue-28-langimg-chunk27.md). */

// a / b, for constants the original divides at run time
static inline int Ratio27(int a, int b) { return a / b; }

/* The race set up on its stage: the tiles' ids, the voices' banks, the
 * racers' lights and the cameras' fog. */
// Matched in group 3ai by the cut: with the address of gFrustum as one `la`
// (unsplit addresses) the rest of group 2o's C was the original's (19 aligned
// with split addresses). With the file's split addresses, gFrustum through its
// small alias (frustum.h) is that la. Written in full, the calls and their
// arguments as the original's. Group 2o (116 to 56 aligned): `&o->m_BC` in a
// local (`bc`, the original's $fp) read in both loops, and the tiles' loop
// counted by a variable of its own (`n`), give the original's frame and spills
// (p, r and s); each id's base and constant summed in a local first (`b = m_04
// + 2`, then `i * m_08 + b`), the five stored in the original's order; the
// fog's stage index read before the table, and its scaling as `fog <<= 13; fog
// /= 360;`. The ids' loop takes the grid as `&p->m_30` in its body: loop.c
// hoists it and CSE makes it a copy of g ($a1), so g itself is allocated late
// ($s7), as the original (19 aligned). Left: the first light's block has run
// and c in each other's registers ($a3/$t0; local-alloc ties them at the same
// priority), and its argument stores scheduled otherwise.
int CModuleMr3::Attach(int f) {
  int r = 0;
  Display *p = gDisplayTable.GetDisplay(m_display);
  int k;

  if (f) {
    k = 0;
    if (m_race->m_mode & 0xA8) {
      k = 3;
      if (!gSettingsSplitMode) {
        k = 2;
      }
    }
  } else {
    k = p->m_screens.m_layout;
  }
  if (this->SetLayout(1, k, 0, 1, 0x16, 0x10)) {
    ScreenList *g = &p->m_screens;
    int s = g->m_layout;
    int *bc = m_viewScreen;
    int i, n;

    for (i = 0; i < 2; i++) {
      ScreenList *h = &p->m_screens;

      m_panelScreen[i] = i * h->m_rowLen + h->m_leadCount;
      {
        int b = h->m_leadCount + 2;

        m_feedScreen[i] = i * h->m_rowLen + b;
      }
      {
        int b = h->m_leadCount + 3;

        m_hudScreen[i] = i * h->m_rowLen + b;
      }
      {
        int b = h->m_leadCount + 6;

        m_DC[i] = i * h->m_rowLen + b;
      }
      {
        int b = h->m_leadCount + 7;

        bc[i] = i * h->m_rowLen + b;
      }
    }
    m_feeds[0] = HudFeedInit((HudFeed *)__builtin_new(0x20));
    HudFeedAlloc(m_feeds[0], 0x20);
    HudFeedSetScreen(m_feeds[0], m_feedScreen[0]);
    if (m_race->m_mode & 0xA8) {
      m_feeds[1] = HudFeedInit((HudFeed *)__builtin_new(0x20));
      HudFeedAlloc(m_feeds[1], 0x20);
      HudFeedSetScreen(m_feeds[1], m_feedScreen[1]);
    }
    gWidescreen = !gSettingsIs4_3;
    for (n = 0; n < g->m_rows; n++) {
      CameraLens *t = &g->Get(bc[n])->m_lens;

      if (gWidescreen) {
        t->m_aspectScale = Ratio27(0x30000, 36);
      } else {
        t->m_aspectScale = Ratio27(0xC000, 12);
      }
    }
    {
      Race *run = m_race;
      World *c = m_world;

      FrustumSetup(
          (Frustum *)&gFrustumSmall, c->m_mesh->m_pointCount,
          c->m_width * c->m_height, run->m_settings->m_viewFar[s],
          run->m_settings->m_viewNear[s], run->m_settings->m_viewClose[s],
          run->m_settings->m_viewFov[s], run->m_settings->m_eyeHalfWidth,
          (int)c->m_rows, c->m_width, c->m_height);
    }
    for (i = 1; i >= 0; i--) {
      Race *run = m_race;

      FrustumSetup(
          &m_frustums[i], 0, 0, run->m_settings->m_viewFar[s],
          run->m_settings->m_viewNear[s], run->m_settings->m_viewClose[s],
          run->m_settings->m_viewFov[s], run->m_settings->m_eyeHalfWidth,
          (int)m_world->m_rows, m_world->m_width, m_world->m_height);
    }
    for (i = 2; i >= 0; i--) {
      FrustumSetup(&m_hudFrustums[i], 0, 0, 400, 400, 0, 80, 0, 0, 0, 0);
    }
    ModelTableSetZScales(m_models, m_race->m_settings->m_viewFar[s],
                         m_race->m_settings->m_modelFarFlagged);
    if (p->m_kind == 6) {
      (gDisplayTable.GetDisplay(m_display))
          ->SetVSyncHook((VSyncHook)RumbleVSync, 0);
      r = 1;
      RumbleReset(&m_rumble);
    }
    {
      int k = gDisplayTable.GetDisplay(m_display)->m_screens.m_layout;
      int fog = m_race->m_settings->m_viewFov[k];
      Screen *t = gDisplay->m_screens.Get(m_viewScreen[0]);

      fog <<= 13;
      fog /= 360;
      BackdropSetView(m_backdrop, 0, t, fog);
      if (m_race->m_mode & 0xA8) {
        BackdropSetView(m_backdrop, 1, gDisplay->m_screens.Get(m_viewScreen[1]),
                        fog);
      }
    }
    RaceFontsInit();
  }
  if (!r) {
    VCALL(this, 21);
  }
  return r;
}

/* Three words between CModuleMenu's data and this file's colours (0x800C5E0C):
 * a word the old chunk_28 reads, the skid marks and the race module (gRace,
 * mr3.h), which most of the game reads. This file's: its first data, before the
 * colours. */
int D_800C5E0C_def __asm__("D_800C5E0C") = 0;
int gSkidMarks_def __asm__("gSkidMarks") = 0;
int gRace_def __asm__("gRace") = 0;

/* The old chunk_28's head: from CModuleMr3::Detach to CModuleMr3StaticInit, the
 * file's static initializer. Its data follows the three words above
 * (0x800C5E18-0x800C5F28: the colours, then CModuleMr3's vtable). */

extern int gReplayPathPlayedUsers; // how many times each was constructed
extern int gReplayPathRecordedUsers;
extern int gWorldViewsUsers;
extern int gWorldViews; // the two WorldViews (world.h): declared small, so its
                        // address is an la
extern int gWorldView1; // the second
extern char *gTrackShortNames; // names, by number
extern int gBikeSuffix;
extern char gVrmFileFormat[];

void CModuleMr3::Detach() {
  int i;

  (gDisplayTable.GetDisplay(m_display))->SetVSyncHook(0, 0);
  VSync(0);
  RumbleStop(&m_rumble);
  VSync(0);
  for (i = 1; i >= 0; i--) {
    if (m_feeds[i]) {
      HudFeedDelete(m_feeds[i], 3);
      m_feeds[i] = 0;
    }
  }
  this->CModuleKeep::Detach();
}

/* The game ended: its race and sounds released, its tables freed, the
 * virtual function at 0xD0, then the globals it had saved put back. */
void CModuleMr3::Stop() {
  QuitHook();
  FrustumFree((Frustum *)&gFrustumSmall);
  ReplayPathFree((ReplayPath *)&gReplayPathPlayedSmall);
  ReplayPathFree((ReplayPath *)&gReplayPathRecordedSmall);
  if (m_world->m_visA) {
    delete[] (u8 *)m_world->m_visA;
    m_world->m_visA = 0;
  }
  if (m_world->m_visB) {
    delete[] (u8 *)m_world->m_visB;
    m_world->m_visB = 0;
  }
  if (m_world->m_visC) {
    delete[] (u8 *)m_world->m_visC;
    m_world->m_visC = 0;
  }
  // Entry 26 (CModuleMr3::FreeBikes), called as void: as int, its function and
  // table swap registers
  ((void (*)(void *))m_vtable[26].m_func)((u8 *)this + m_vtable[26].m_delta);
  this->CModuleKeep::Stop();
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  D_800CBE90 = m_7C;
  D_800CBE94 = m_80;
}

void CModuleMr3::Destroy() {
  int i;

  for (i = 1; i >= 0; i--) {
    if (m_cameras[i]) {
      operator delete(m_cameras[i]);
      m_cameras[i] = 0;
    }
  }
  for (i = 2; i >= 0; i--) {
    if (m_hudCameras[i]) {
      operator delete(m_hudCameras[i]);
      m_hudCameras[i] = 0;
    }
  }
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  D_800CBE90 = m_7C;
  D_800CBE94 = m_80;
  this->CModuleKeep::Destroy();
}

void CModuleMr3::FreeBikes() { m_race->FreeBikes(); }

char *Mr3VrmFileName(int i) {
  sprintf(&gTextBuf, gVrmFileFormat,
          *(char **)((u8 *)&gTrackShortNames + (i << 2)), gBikeSuffix);
  return &gTextBuf;
}

/* The static objects destroyed, the last time. */
void CModuleMr3StaticFini(void) {
  if (--gWorldViewsUsers == 0) {
    WorldView *b = (WorldView *)&gWorldViews;

    if (b) {
      WorldView *p = (WorldView *)&gReplayPathRecordedSmall;

      while (p != b) {
        p--;
        WorldViewDelete(p, 2);
      }
    }
  }
  if (--gReplayPathRecordedUsers == 0) {
    ReplayPathDelete((ReplayPath *)&gReplayPathRecordedSmall, 2);
  }
  if (--gReplayPathPlayedUsers == 0) {
    ReplayPathDelete((ReplayPath *)&gReplayPathPlayedSmall, 2);
  }
}

/* The static objects constructed, the first time. */
void CModuleMr3StaticInit(void) {
  if (++gReplayPathPlayedUsers == 1) {
    ReplayPathInit((ReplayPath *)&gReplayPathPlayedSmall);
  }
  if (++gReplayPathRecordedUsers == 1) {
    ReplayPathInit((ReplayPath *)&gReplayPathRecordedSmall);
  }
  if (++gWorldViewsUsers == 1) {
    WorldView *p = (WorldView *)&gWorldViews;
    int i;

    for (i = 1; i != -1; i--) {
      WorldViewInit(p);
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
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int gBikeSuffixNone = 0;
int *gBikeSuffix_def __asm__("gBikeSuffix") = &gBikeSuffixNone;
char gCModuleMr3Name[] = "CModuleMr3";
char gVrmFileFormat[] = "Data\\Final\\%s%s.Vrm";
// The entries, the methods by their symbols (a table can't take a method's
// address as a function)
void Vt28Setup() __asm__("Setup__10CModuleMr3");
void Vt28Start() __asm__("Start__10CModuleMr3P11Mr3RaceArgs");
void Vt28Draw() __asm__("Draw__10CModuleMr3");
void Vt28Frame() __asm__("Frame__10CModuleMr3");
void Vt28Stop() __asm__("Stop__10CModuleMr3");
void Vt28Destroy() __asm__("Destroy__10CModuleMr3");
void Vt28DisplayOn() __asm__("DisplayOn__10CModuleMr3");
void Vt28DisplayOff() __asm__("DisplayOff__10CModuleMr3");
void Vt28Attach() __asm__("Attach__10CModuleMr3i");
void Vt28Detach() __asm__("Detach__10CModuleMr3");
void Vt28SetupRace() __asm__("SetupRace__10CModuleMr3P11Mr3RaceArgs");
void Vt28FreeBikes() __asm__("FreeBikes__10CModuleMr3");
extern "C" {
void Vt28Mr3Delete() __asm__("_._10CModuleMr3");
void Vt28SetActive() __asm__("SetActive__7CModulei");
void Vt28SetVisible() __asm__("SetVisible__7CModulei");
void CModuleTakeInput() __asm__("TakeInput__7CModulei");

// The entries, the methods by their symbols (a table can't take a method's
// address as a function)
void CModuleEntry8Vt() asm("Entry8__7CModule");
void CModuleEntry9Vt() asm("Entry9__7CModule");
void CModuleEntry10Vt() asm("Entry10__7CModule");
void CModuleEntry11Vt() asm("Entry11__7CModule");
void CModuleEntry12Vt() asm("Entry12__7CModule");
void CModuleEntry13Vt() asm("Entry13__7CModule");
void CModuleEntry14Vt() asm("Entry14__7CModule");
void CModuleEntry16Vt() asm("Entry16__7CModule");
void CModuleEntry17Vt() asm("Entry17__7CModule");
void CModuleTakeInputVt() asm("TakeInput__7CModulei");
VtEntry gCModuleMr3Vtable_def[27] __asm__("_vt.10CModuleMr3") = {
    VT_NONE,
    VT_FUNC(Vt28Mr3Delete),
    VT_FUNC(Vt28Setup),
    VT_FUNC(Vt28Start),
    VT_FUNC(Vt28Draw),
    VT_FUNC(Vt28Frame),
    VT_FUNC(Vt28Stop),
    VT_FUNC(Vt28Destroy),
    VT_FUNC(CModuleEntry8Vt),
    VT_FUNC(CModuleEntry9Vt),
    VT_FUNC(CModuleEntry10Vt),
    VT_FUNC(CModuleEntry11Vt),
    VT_FUNC(CModuleEntry12Vt),
    VT_FUNC(CModuleEntry13Vt),
    VT_FUNC(CModuleEntry14Vt),
    VT_FUNC(Mr3Entry15),
    VT_FUNC(CModuleEntry16Vt),
    VT_FUNC(CModuleEntry17Vt),
    VT_FUNC(Vt28DisplayOn),
    VT_FUNC(Vt28DisplayOff),
    VT_FUNC(Vt28Attach),
    VT_FUNC(Vt28Detach),
    VT_FUNC(Vt28SetActive),
    VT_FUNC(Vt28SetVisible),
    VT_FUNC(CModuleTakeInputVt),
    VT_FUNC(Vt28SetupRace),
    VT_FUNC(Vt28FreeBikes),
};
}

/* The .sbss of CModuleMr3's file (0x800CAE90-0x800CB1C0; docs/data_map.md,
 * ".bss"), after CModuleMr3StaticInit, the file's static initializer: the two
 * replay paths (0x118 bytes each) and the pair of 0x74-byte objects, with their
 * users counts (gReplayPathPlayedUsers the played path's,
 * gReplayPathRecordedUsers the recorded one's, gWorldViewsUsers the pair's),
 * under names of their own so the order is theirs. Other chunks read words
 * inside them by names of their own (second names). D_800CAFB0 and D_800CB1B8
 * are words nothing reads. */
extern "C" {
char gReplayPathPlayed_def[0x118] asm("gReplayPathPlayed");
int gWorldViewsUsers_def asm("gWorldViewsUsers");
int gReplayPathRecordedUsers_def asm("gReplayPathRecordedUsers");
int D_800CAFB0_def[2] asm("D_800CAFB0");
WorldView gWorldViews_def[2] asm("gWorldViews");
char gReplayPathRecorded_def[0x118] asm("gReplayPathRecorded");
int D_800CB1B8_def asm("D_800CB1B8");
int gReplayPathPlayedUsers_def asm("gReplayPathPlayedUsers");
}
__asm__(".globl gReplayPathPlayedTime, gWorldView0Load, gWorldView1, "
        "gWorldView1Load, "
        "D_800CB190, D_800CB194");
SECOND_NAME("gReplayPathPlayedTime", "gReplayPathPlayed + 0xF0");
SECOND_NAME("gWorldView0Load", "gWorldViews + 0x5C");
SECOND_NAME("gWorldView1", "gWorldViews + 0x74");
SECOND_NAME("gWorldView1Load", "gWorldViews + 0xD0");
SECOND_NAME("D_800CB190", "gReplayPathRecorded + 0xF0");
SECOND_NAME("D_800CB194", "gReplayPathRecorded + 0xF4");
