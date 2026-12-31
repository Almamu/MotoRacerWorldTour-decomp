#include "common.h"

/* CModuleMr3's file (docs/source_files.md), GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings: the race module, its constructor,
 * destructor and its displays' handlers (the old chunk_27a), CModuleMr3::Attach
 * (the old chunk_27b) and the old chunk_28's head, to GCC's static initializer
 * and finalizer (-fconserve-space: the replay paths and the views). */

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
#include "langimg/sfx.h"
#include "langimg/skidmark.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vrm.h"
#include "langimg/world.h"

#include <libetc.h>
#include <memory.h>
#include <stdio.h>

extern char gCModuleMr3Name[];

/* The constructor: chunk_23's, the vtable pointer, its members' (the rumble,
 * the gaps, the frustums, the mesh, the signs), then its fields. */
CModuleMr3::CModuleMr3() {
  int player;

  m_kind = KIND_MR3;
  m_gameMenu = 0;
  m_paused = 0;
  for (player = 0; player < MODULE_MR3_PLAYER_COUNT; player++) {
    m_camPitch[player] = 0;
    m_camYaw[player] = 0;
    m_camRoll[player] = 0;
    m_camDistance[player] = FIXED(7);
    m_camPointX[player] = 0x15; // the point's offset (tuning)
    m_camPointY[player] = -0x5B;
    m_camPointZ[player] = -0xFB;
    m_camMode[player] = CAM_POINT;
    m_camCut[player] = 1;
    m_bodies[player] = 0;
    m_cameras[player] = 0;
    m_hudCameras[player] = 0;
    m_feeds[player] = 0;
  }
  m_unused354 = 1;
  m_fixedFar = 0;
  m_padHandlers = (void *)gMr3PadHandlers;
  m_unusedC5C = 0;
  m_backdrop = 0;
  memset(m_unusedF0, 0, sizeof(m_unusedF0));
  m_trackCam = 0;
  m_trackCams = 0;
  m_stepSeqsOn = 0;
  m_chars = 0;
  SetName(gCModuleMr3Name);
  m_reset = 0;
  m_replayInput = 0;
  m_replayInput = new ReplayInput;
  m_lods = 0;
  m_animList = 0;
  m_cockpit = 0;
  m_traffic = 0;
  m_track = 0;
  m_textIds = 0;
  m_restarts = 0;
  m_drawnCount = 0;
  m_restart = 0;
  m_replaying = 0;
  m_viewScale = 1;
  m_focal = 0x1000; // the settings' scale, not known as fixed point
  m_unused454 = 0x1000;
  m_aiTunings = 0;
  m_unused384 = 0;
  m_motors = 0;
  m_unusedRoot33 = 0;
  m_startAngles = 0;
  m_unused3F0 = 0;
  m_buffer = 0;
  m_bufferSize = 0;
  m_controls = new BikeControls[MODULE_MR3_PLAYER_COUNT];
  m_script = 0;
  m_map = 0;
  m_unusedRoot44 = 0;
  m_replayWords = 0;
  m_demo = 0;
}

void CModuleMr3::SetVar(const char *name, int *var, int value) { *var = value; }

inline int GameState::InChampionship() { return m_mode == MODE_CHAMPIONSHIP; }

void CModuleMr3::EndRace() {
  if (gGameState.m_demo == 0) {
    if (m_race->m_record) {
      ((RecordTable *)m_race->m_record)->ClearRacers();
    }
    if (gGameState.InChampionship() && gGameState.m_bonus == -1) {
      m_race->KeepPoints(0);
      gGameState.Rank();
    }
    if (gGameState.RaceDone()) {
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
CModuleMr3::~CModuleMr3() {
  if (m_controls) {
    delete[] m_controls;
    m_controls = 0;
  }
  if (m_replayInput) {
    delete m_replayInput;
    m_replayInput = 0;
  }
}

/* Each frustum given its screen's lens: the players', the race's, then the
 * others'. */
int CModuleMr3::DisplayOn() {
  Display *display = gDisplayTable.GetDisplay(m_display);
  int attached = Attach(1);

  if (attached) {
    int players = 1;
    int i;
    Screen *screen;

    if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
      players = MODULE_MR3_PLAYER_COUNT;
    }
    i = players - 1;
    do {
      screen = (Screen *)display->SelectScreen(m_viewScreen[i]);
      m_frustums[i].SetLens(&screen->m_lens);
      screen->m_focal = m_focal;
      screen->m_unusedF4 = m_unused454;
      screen->m_camera = m_cameras[i];
      i--;
    } while (i >= 0);
    gFrustum.SetLens(&display->m_screens.Get(m_viewScreen[0])->m_lens);
    // the players' HUD screens, then the race's own (after the players',
    // the display's screen 2)
    for (i = MODULE_MR3_PLAYER_COUNT; i >= 0; i--) {
      if (i < players || i == MODULE_MR3_PLAYER_COUNT) {
        if (i == MODULE_MR3_PLAYER_COUNT) {
          screen = (Screen *)display->SelectScreen(2);
        } else {
          screen = (Screen *)display->SelectScreen(m_hudScreen[i]);
        }
        m_hudFrustums[i].SetLens(&screen->m_lens);
        screen->m_camera = m_hudCameras[i];
      }
    }
  }
  return attached;
}

int CModuleMr3::DisplayOff() {
  int detached = Detach();
  int attached = 0;

  if (detached) {
    attached = CModule::DisplayOff() != 0;
  }
  return attached;
}

/* The old chunk_27b: chunk_27 cut at CModuleMr3::Attach
 * (docs/matching/issue-28-langimg-chunk27.md). */

// num / den, for constants the original divides at run time
static inline int Ratio(int num, int den) { return num / den; }

/* The race set up on its stage: the tiles' ids, the voices' banks, the
 * racers' lights and the cameras' fog. */
// Matched in group 3ai by the cut: with the address of gFrustum as one `la`
// (unsplit addresses) the rest of group 2o's C was the original's (19 aligned
// with split addresses). With the file's split addresses, gFrustum through its
// small alias (frustum.h) is that la. Written in full, the calls and their
// arguments as the original's. Group 2o (116 to 56 aligned): `&o->m_BC` in a
// local (`viewScreens`, the original's $fp) read in both loops, and the tiles'
// loop counted by a variable of its own (`row`), give the original's frame and
// spills (display, attached and layoutIndex); each id's base and constant
// summed in a local first (`first = m_04 + 2`, then `i * m_08 + first`), the
// five stored in the original's order; the fog's stage index read before the
// table, and its scaling as `fog <<= 13; fog /= 360;`. The ids' loop takes the
// grid as `&display->m_30` in its body: loop.c hoists it and CSE makes it a
// copy of screens ($a1), so screens itself is allocated late ($s7), as the
// original (19 aligned). Left: the first light's block has run and world in
// each other's registers ($a3/$t0; local-alloc ties them at the same
// priority), and its argument stores scheduled otherwise.
int CModuleMr3::Attach(int chooseLayout) {
  int attached = 0;
  Display *display = gDisplayTable.GetDisplay(m_display);
  int layout;

  if (chooseLayout) {
    layout = ScreenList::LAYOUT_ONE_ROW;
    if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
      layout = ScreenList::LAYOUT_SIDE_BY_SIDE;
      if (!gGameState.m_settings.m_splitMode) {
        layout = ScreenList::LAYOUT_ABOVE_BELOW;
      }
    }
  } else {
    layout = display->m_screens.m_layout;
  }
  if (SetLayout(1, layout, 0, 1, 0x16, 0x10)) {
    ScreenList *screens = &display->m_screens;
    int layoutIndex = screens->m_layout;
    int *viewScreens = m_viewScreen;
    int i, row;

    for (i = 0; i < MODULE_MR3_PLAYER_COUNT; i++) {
      ScreenList *list = &display->m_screens;

      m_panelScreen[i] = i * list->m_rowLen + list->m_leadCount;
      {
        int first = list->m_leadCount + ROW_FEED;

        m_feedScreen[i] = i * list->m_rowLen + first;
      }
      {
        int first = list->m_leadCount + ROW_HUD;

        m_hudScreen[i] = i * list->m_rowLen + first;
      }
      {
        int first = list->m_leadCount + ROW_UNUSED;

        m_unusedDC[i] = i * list->m_rowLen + first;
      }
      {
        int first = list->m_leadCount + ROW_VIEW;

        viewScreens[i] = i * list->m_rowLen + first;
      }
    }
    m_feeds[0] = new HudFeed;
    m_feeds[0]->Alloc(0x20);
    m_feeds[0]->SetScreen(m_feedScreen[0]);
    if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
      m_feeds[1] = new HudFeed;
      m_feeds[1]->Alloc(0x20);
      m_feeds[1]->SetScreen(m_feedScreen[1]);
    }
    gWidescreen = !gGameState.m_settings.m_is4_3;
    for (row = 0; row < screens->m_rows; row++) {
      CameraLens *lens = &screens->Get(viewScreens[row])->m_lens;

      // the screen's 16:9 or 4:3 over the 4:3 the views are made for
      if (gWidescreen) {
        lens->m_aspectScale = Ratio(16 * 3 * ONE, 9 * 4);
      } else {
        lens->m_aspectScale = Ratio(4 * 3 * ONE, 3 * 4);
      }
    }
    {
      Race *run = m_race;
      World *world = m_world;

      gFrustum.Setup(world->m_mesh->m_pointCount,
                     world->m_width * world->m_height,
                     run->m_settings->m_viewFar[layoutIndex],
                     run->m_settings->m_viewNear[layoutIndex],
                     run->m_settings->m_viewClose[layoutIndex],
                     run->m_settings->m_viewFov[layoutIndex],
                     run->m_settings->m_eyeHalfWidth, world->m_rows,
                     world->m_width, world->m_height);
    }
    for (i = MODULE_MR3_PLAYER_COUNT - 1; i >= 0; i--) {
      Race *run = m_race;

      m_frustums[i].Setup(0, 0, run->m_settings->m_viewFar[layoutIndex],
                          run->m_settings->m_viewNear[layoutIndex],
                          run->m_settings->m_viewClose[layoutIndex],
                          run->m_settings->m_viewFov[layoutIndex],
                          run->m_settings->m_eyeHalfWidth, m_world->m_rows,
                          m_world->m_width, m_world->m_height);
    }
    for (i = MODULE_MR3_PLAYER_COUNT; i >= 0;
         i--) { // the players' HUDs and the race's
      m_hudFrustums[i].Setup(0, 0, 400, 400, 0, 80, 0, 0, 0, 0); // tuning
    }
    m_models->SetZScales(m_race->m_settings->m_viewFar[layoutIndex],
                         m_race->m_settings->m_modelFarFlagged);
    if (display->m_kind == DisplayBase::KIND_PLAYSTATION) {
      (gDisplayTable.GetDisplay(m_display))
          ->SetVSyncHook((VSyncHook)Rumble::OnVSync, 0);
      attached = 1;
      m_rumble.Reset();
    }
    {
      int curLayout = gDisplayTable.GetDisplay(m_display)->m_screens.m_layout;
      int fog = m_race->m_settings->m_viewFov[curLayout];
      Screen *screen = gDisplay->m_screens.Get(m_viewScreen[0]);

      fog <<= 13;
      fog /= 360;
      m_backdrop->SetView(0, screen, fog);
      if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
        m_backdrop->SetView(1, gDisplay->m_screens.Get(m_viewScreen[1]), fog);
      }
    }
    RacePanel::InitFonts();
  }
  if (!attached) {
    Detach();
  }
  return attached;
}

/* The file's first data (0x800C5CD8), before the colours. The menu's pad
 * handlers (CModuleMenu::CModuleMenu's m_padHandlers) and two bytes: GCC writes
 * CModuleMenu's file's vtables at the end of its data, and these follow them,
 * so they're this file's (as the game menu's pad handlers begin
 * modulekeep.cpp's data). The second byte, when set, makes the player's bike
 * crash on the next race frame (racestep.cpp clears it); nothing sets either.
 * Then a word the old chunk_28 reads, the skid marks and the race module
 * (gRace, mr3.h), which most of the game reads. */
int gMenuPadHandlers[76] = {0};
s8 gMr3SpareFlag = 0;     // nothing reads or writes it by name
s8 gForcePlayerCrash = 0; // the player's bike crashes next frame (a debug flag)
int gLevelRoot11 = 0;     // the level's root 11, exported into, never read
SkidMarks *SkidMarks::s_instance = 0;
CModuleMr3 *gRace = 0;

/* The old chunk_28's head: from CModuleMr3::Detach to the file's static
 * initializer and finalizer (GCC's). Its data follows the three words above
 * (0x800C5E18-0x800C5F28: the colours, then CModuleMr3's vtable). */

// The tracks' short names, by number (cardpages.cpp's, 18 of them), declared
// with 8 bytes: small data to GCC (-G8), so its address is one la (lui and
// addiu together), as the original's
extern char *gTrackShortNames[2];
extern char gVrmFileFormat[];

int CModuleMr3::Detach() {
  int i;

  (gDisplayTable.GetDisplay(m_display))->SetVSyncHook(0, 0);
  VSync(0);
  m_rumble.Stop();
  VSync(0);
  for (i = MODULE_MR3_PLAYER_COUNT - 1; i >= 0; i--) {
    if (m_feeds[i]) {
      delete m_feeds[i];
      m_feeds[i] = 0;
    }
  }
  return CModuleKeep::Detach();
}

/* The game ended: its race and sounds released, its tables freed, the
 * virtual function at 0xD0, then the globals it had saved put back. */
void CModuleMr3::Stop() {
  QuitHook();
  gFrustum.Free();
  s_ghostReplay.Free();
  s_recordingPath.Free();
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
  FreeBikes();
  CModuleKeep::Stop();
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  gLevelRoot3 = m_levelRoot3;
  gLevelRoot4 = m_levelRoot4;
}

void CModuleMr3::Destroy() {
  int i;

  for (i = MODULE_MR3_PLAYER_COUNT - 1; i >= 0; i--) {
    if (m_cameras[i]) {
      operator delete(m_cameras[i]);
      m_cameras[i] = 0;
    }
  }
  for (i = MODULE_MR3_PLAYER_COUNT; i >= 0; i--) { // and the race's HUD camera
    if (m_hudCameras[i]) {
      operator delete(m_hudCameras[i]);
      m_hudCameras[i] = 0;
    }
  }
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  gLevelRoot3 = m_levelRoot3;
  gLevelRoot4 = m_levelRoot4;
  CModuleKeep::Destroy();
}

void CModuleMr3::FreeBikes() { m_race->FreeBikes(); }

char *CModuleMr3::VrmFileName(int track, int, int) {
  sprintf(gTextWork, gVrmFileFormat, gTrackShortNames[track], gBikeSuffix);
  return gTextWork;
}

/* The file's .data (0x800C5E18), all named (this chunk's strings are in
 * .rodata: no -fwritable-strings): a header's colours, the start of the file,
 * a word and the pointer to it read with $gp, the module's name and its
 * level's file; GCC writes CModuleMr3's vtable after them, the end of the
 * file's data. */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int gBikeSuffixNone = 0;
char *gBikeSuffix = (char *)&gBikeSuffixNone;
char gCModuleMr3Name[] = "CModuleMr3";
char gVrmFileFormat[] = "Data\\Final\\%s%s.Vrm";

/* The .sbss of CModuleMr3's file (0x800CAE90-0x800CB1C0; docs/data_map.md,
 * ".bss"): the two replay paths (0x118 bytes each) and the pair of views,
 * commons built by GCC's static initializer under their sentries (__sn<name>),
 * in psylink's order of their names (maspsx_plus.py, "Commons").
 * gReplayPathUnusedPair and gReplayPathUnused are words nothing reads. */
ReplayPath CModuleMr3::s_ghostReplay;
ReplayPath CModuleMr3::s_recordingPath;
WorldView gWorldViews[2];
int gReplayPathUnusedPair[2];
int gReplayPathUnused;
