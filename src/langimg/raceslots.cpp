#include "common.h"

/* A file of the race module's (docs/source_files.md): from
 * CModuleMr3::LevelFileName (the old chunk_28's tail) to Cobjet2d's destructor,
 * after the file's static initializer (GCC's: gMr3ModuleSlots). Its data is
 * 0x800C5F28-0x800C6518, its vtables last: RaceSlots', ModuleSlotsOwner's, then
 * the class table's copies (cobjettext.h). */
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/particle.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/render.h"
#include "langimg/replay.h"
#include "langimg/rumble.h"
#include "langimg/scenesound.h"
#include "langimg/screen.h"
#include "langimg/sdf.h"
#include "langimg/sfx.h"
#include "langimg/skidmark.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackvis.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include <libgpu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Classes on Cobjet and CName, their globals
 * (docs/matching/issue-30-langimg-chunk29.md) */

// The race's modules' slots owner (module.h's RaceSlots), this file's
extern RaceSlots gMr3ModuleSlots;
// The tracks' short names, by number (cardpages.cpp's, 18 of them), declared
// with 8 bytes: small data to GCC (-G8), so its address is one la (lui and
// addiu together), as the original's
extern char *gTrackShortNames[2];
// A track's memory budget (gTrackMemBudgets, one per track, this file's data):
// by the screen's layout (m_layout), how many of each of a view's pooled items
// to allow and the fixed part, the scale WorldView::Setup's pools are sized on.
// Only this file reads it, so the type stays here.
struct TrackMemBudget {
  // A fifth column by layout (0x26C0 or 0x264C; 0 where the layout is unused);
  // nothing reads it
  short m_unreadCounts[4];
  // By the layout: how many of each item, costing 0x3C, 0x48, 0x7C and 0x92
  // bytes (TrackMemBudget::Scale's z), and the fixed part (x 281/256 x 2)
  short m_flatCounts[4];   // the flat pieces (WorldView::m_flat)
  short m_shadedCounts[4]; // the shaded pieces (WorldView::m_shaded)
  short m_spareCounts[4];  // a fourth pool's, which WorldView::Setup ignores
  short m_sectorCounts[4]; // the sectors (WorldView::m_sectors)
  int m_fixedSizes[4];     // the fixed part
  int m_layout;            // the screen's layout (Start sets it)

  // Its size (the kind's weighted sum and its fixed part), and x placed on its
  // scale in steps of y (z: an item's cost)
  int Size();
  int Scale(int x, int y, int z);
  // The budget's figures and its display (inlines, below)
  int Base();
  int Length();
  int SpareCountScaled(int k);
  void Show(int n, CModuleMr3 *g, WorldView *v, int f);
};

// What the code from CModuleMr3::LevelFileName to Race::Start (the old
// chunk_28's tail) declares

extern char gLevelFileFormat[];
extern char gLevelSuffix2[];
extern char gEmptySuffix[];
extern char gMr3LevelFileName[0x100]; // its buffer
extern SeriesTable *gSeriesTable;     // the data file's root 3 (other chunks
                                      // read it as ints)
extern char gBikeSuffixB[];
extern TrackMemBudget gTrackMemBudgets[18];
// The display's vtable: the entry at 0x60
extern int _ramsize;
extern int _stacksize;
extern char gMemUsedFormat[];

// The four values of a screen, then a sound set from them
inline void TrackMemBudget::Show(int n, CModuleMr3 *g, WorldView *v, int f) {
  int a = Scale(n, m_sectorCounts[m_layout], 0x92);
  int b = Scale(n, m_flatCounts[m_layout], 0x3C);
  int c = Scale(n, m_shadedCounts[m_layout], 0x48);
  int d = Scale(n, m_spareCounts[m_layout], 0x7C);

  v->Setup(g->m_world->m_blockCount, a, b, c, d, g->m_world->m_mesh,
           g->m_world->m_blocks, f);
}

char *CModuleMr3::LevelFileName(int i, int x, int f) {
  char *fmt = gLevelFileFormat;
  char **name = &gTrackShortNames[i];
  char *w = gBikeSuffix;
  char *s = f == 1 ? gLevelSuffix2 : gEmptySuffix;

  sprintf(gMr3LevelFileName, fmt, *name, w, s, 0x73);
  return gMr3LevelFileName;
}

extern int gLevelRoot21, gMr3BufferSizes;

/* The level file's data, then the loader's: its literals (the classes' names)
 * follow it in .data. */
int gMr3BufferSizes = 0;
char gLevelFileFormat[] = "Data\\Final\\%s%s%s_P%c.sdf";
char gLevelSuffix2[] = "2";
char gEmptySuffix[4] = "";

/* The level's loader: each class's vtable taken from a made object (then
 * deleted), the 51 variables it may set, and the level read. The classes are
 * an array initialised in place, each element cleared, its name copied and the
 * rest of the name cleared. o11 is declared first: global alloc ties o1 and o11
 * (5 references over 214 insns each) and takes the lower pseudo first, and the
 * original has o11 in $s7, o1 in $fp. The export is an array of one (Sdf::Load
 * takes a list and its count, as for the variables and the classes). */
int RaceSlots::Load() {
  int ok = 0;
  // the modules made: the race's and the game menu's
  CModuleMr3 *a = (CModuleMr3 *)m_modules[0];
  CModuleGameMenu *b = (CModuleGameMenu *)m_modules[1];

  Vrm::Load(CModuleMr3::VrmFileName(gGameState.m_track, gGameState.m_mode,
                                    gGameState.m_twoPlayers));
  Particles::OnTexturesLoaded();
  Race::LoadSounds();
  CModuleMr3::LevelFileName(gGameState.m_track, gGameState.m_mode,
                            gGameState.m_twoPlayers);
  {
    CobjetLightMotion *o11; // first: its pseudo before o1's (above)
    CanimVertex *o1 = new CanimVertex;
    CanimMove *o2;
    CanimSide *o3;
    CanimMoveCamera *o4;
    Cobjet *o5;
    CobjetHud *o6;
    CobjetCameraMotion *o7;
    Cobjet *o8;
    CobjetVFonts *o9;
    Cobjet2dVFonts *o10;

    o2 = new CanimMove;
    o3 = new CanimSide;
    o4 = new CanimMoveCamera;
    o5 = new Cobjet;
    o6 = new CobjetHud;
    o7 = new CobjetCameraMotion;
    o8 = new CobjetMotoHumain;
    o9 = new CobjetVFonts;
    o10 = new Cobjet2dVFonts;
    o11 = new CobjetLightMotion;
    SdfClass cls[11] = {
        {"CanimVertex", (int)VtableOf(o1)},
        {"CanimSide", (int)VtableOf(o3)},
        {"CanimMove", (int)VtableOf(o2)},
        {"CanimMoveCamera", (int)VtableOf(o4)},
        {"Cobjet", (int)VtableOf(o5)},
        {"CobjetHud", (int)VtableOf(o6)},
        {"CobjetCameraMotion", (int)VtableOf(o7)},
        {"CobjetMotoHumain", (int)VtableOf(o8)},
        {"CobjetVFonts", (int)VtableOf(o9)},
        {"Cobjet2dVFonts", (int)VtableOf(o10)},
        {"CobjetLightMotion", (int)VtableOf(o11)},
    };

    delete o1;
    delete o3;
    delete o2;
    delete o4;
    delete o5;
    delete o6;
    delete o7;
    delete o8;
    delete o9;
    delete o10;
    delete o11;
    void *vars[51] = {
        &a->m_objects,
        &a->m_models,
        &a->m_anims,
        &a->m_levelRoot3,
        &a->m_levelRoot4,
        &a->m_coll,
        &a->m_world,
        &a->m_seqs,
        &a->m_animList,
        &a->m_lods,
        &a->m_cockpit,
        &gLevelRoot11,
        &SkidMarks::s_instance,
        &SceneSounds::s_sounds,
        &Vrm::s_tableHashes,
        &a->m_race,
        &a->m_trackCams,
        &a->m_trackCam,
        &a->m_drawCount,
        &RacePanel::s_instance,
        &HudUnits::s_instance,
        &gLevelRoot21,
        &gHudLayouts,
        &RaceGap::s_instance,
        &TrickMsg::s_instance,
        &a->m_bumps,
        &a->m_steps,
        &a->m_backdrop,
        &a->m_track,
        &a->m_textIds,
        &a->m_traffic,
        &a->m_aiTunings,
        &a->m_motors,
        &a->m_unusedRoot33,
        &a->m_startAngles,
        &a->m_stepSeqsOn,
        &a->m_chars,
        &a->m_script,
        &a->m_map,
        &b->m_models,
        &b->m_levelRoot3,
        &b->m_scene,
        &b->m_anims,
        &b->m_bikeSprites,
        &a->m_unusedRoot44,
        &a->m_replayWords,
        &a->m_demo,
        &gMr3BufferSizes,
        &TrackVis::s_instance,
        &a->m_pics,
        &a->m_restarts,
    };
    void **pv = vars;
    SdfExport p[1] = {{&a->m_buffer, &a->m_bufferSize}};

    if (!(gTimer.m_nowWord & 0x40000000)) {
      RECT r;

      r.x = 0;
      r.y = 0;
      r.w = 0x200;
      r.h = 0x200;
      ClearImage(&r, 0, 0, 0);
    }
    if ((m_level = Sdf::Load(gMr3LevelFileName, pv, 0x33, cls, 0xB, p, 1)) !=
        0) {
      ok = 1;
    }
  }
  Vrm::FillTable();
  return ok;
}

/* The free memory shown: gTrackMemBudgets (declared with its size, small data
 * to cc1's -G5956: the index scaled before the table's address), the margin 16
 * in a local, t scaled in a statement of its own (it then takes $v0, and
 * _stacksize loads after it is added) and the vtable's function returning an
 * int. */
int RaceSlots::Start() {
  TrackMemBudget *e = &gTrackMemBudgets[gGameState.m_track];
  CModuleMr3 *g = (CModuleMr3 *)m_modules[0];
  int n, s;
  int m = 16;

  e->m_layout = gDisplayTable.GetDisplay(*m_args[0])->m_screens.m_layout;
  n = HeapLargestFree() - m;
  s = g->m_world->m_blockCount << 2;
  if (e->m_layout) {
    s = g->m_world->m_blockCount << 3;
  }
  {
    int t = e->Size();
    t = t * 281 / 256;
    printf(gMemUsedFormat,
           (u32)(_ramsize - m - n + t + s + _stacksize + 0x3FF) >> 10);
  }
  n -= s;
  e->Show(n, g, &gWorldViews[0], 0);
  gRndSplitLength = 80;
  if (e->m_layout) {
    e->Show(n, g, &gWorldViews[1], 1);
    gRndSplitLength = 190;
  }
  n = HeapLargestFree() - m;
  gDisplay->AllocPackets((n / 2) & ~3);
  return 1;
}

int RaceSlots::Stop() {
  Music::Stop(0);
  free((void *)m_level);
  Sfx::UnloadRace();
  return 1;
}

int RaceSlots::End() {
  Display *d;

  gWorldViews[0].Free();
  gWorldViews[1].Free();
  Track::DrawRecords(0);
  Vrm::Free();
  d = gDisplay;
  d->FreePackets();
  return 1;
}

/* A save's settings copied out. */
int Race::SettingsRestore(DemoHeader *s) {
  int r = 0;

  if (s) {
    gGameState.m_laps = s->m_laps;
    gGameState.m_track = s->m_track;
    gGameState.m_bike = s->m_bike;
    gGameState.m_mode = s->m_mode;
    gGameState.m_twoPlayers = s->m_twoPlayers;
    r = 1;
    gGameState.m_difficulty = s->m_difficulty;
    gGameState.m_aiSkill = s->m_aiSkill;
    gGameState.m_p1Bike = (s8)s->m_seats.m_seat[0].m_colour;
    gGameState.m_seatBikes[0] = s->m_seats.m_seat[0].m_bike;
    *(ReplayDemoSeats *)gGameState.m_seats = s->m_seats;
    *(ReplayDemoWords *)gGameState.m_entryOrder = s->m_entryOrder;
  }
  return r;
}

/* A demo set up for k: the settings reset, then three of chunk_24's items. */
int Race::StartDemo(int k) {
  gGameState.m_track = k;
  gGameState.m_demo = 2;
  gGameState.m_laps = 1;
  gGameState.m_bike = 0;
  gGameState.m_mode = GameState::MODE_SINGLE_RACE;
  gGameState.m_twoPlayers = 0;
  gGameState.m_difficulty = 0;
  gGameState.m_aiSkill = 0;
  gGameState.m_p1Bike = 0;
  gGameState.m_seatBikes[0] = 0;
  gMr3RaceArgs = 0;
  gMr3ModuleRunner.Post(1, -1, ModuleMsg::WHAT_SET_SLOTS, &gMr3ModuleSlots,
                        CModule::KIND_MR3, CModule::KIND_GAME_MENU, 0);
  gMr3ModuleRunner.Post(
      2, -1, ModuleMsg::WHAT_CREATE, CModule::KIND_MR3, 2, &gMr3RaceArgs,
      CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE | CModule::FLAG_INPUT);
  gMr3ModuleRunner.Post(2, -1, ModuleMsg::WHAT_CREATE, CModule::KIND_GAME_MENU,
                        1, &gMr3RaceArgs, 0);
  return 1;
}

/* The race's settings taken from the cards' block, then the card set up
 * by the state. */
int Race::SettingsFromMenu() {
  GameSettings *t = &gGameState.m_settings;
  int a = t->m_difficulty;
  int b = t->m_bike[0];
  int c = t->m_bike[1];
  int d = t->m_champTeam;
  int k = t->m_twoPlayers;

  gGameState.m_demo = 0;
  gGameState.m_retries = 0;
  gGameState.m_difficulty = a;
  gGameState.m_p1Bike = b;
  gGameState.m_p2Bike = c;
  gGameState.m_seatBikes[0] = d;
  gGameState.m_twoPlayers = k;
  gGameState.m_mode = gGameState.m_settings.m_gameMode[k];
  gGameState.m_aiSkill = 0;
  if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
    gGameState.SeriesStart();
  } else if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
    int n = t->m_curChamp;

    // pointer arithmetic: the table's address is set up apart (an index
    // of the small gGameState folds it into the load)
    gGameState.ChampChoose(n, (gGameState.m_settings.m_champ + n)->m_stage);
  } else if (k == 1) {
    gGameState.ClearPoints();
    gGameState.ClearWins();
  }
  gGameState.ClearPlaces();
  return 1;
}

void Race::StartFromMenu() {
  if (Race::SettingsFromMenu()) {
    Race::Start();
  }
}

/* The state from a key. */
void Race::GameModeForTrack(int k, int f) {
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
    gGameState.m_mode = GameState::MODE_SINGLE_RACE;
    break;
  case 11:
  case 12:
    if (f) {
      gGameState.m_settings.m_curTrack[3] = k;
    }
    gGameState.m_mode = GameState::MODE_TRIAL;
    break;
  case 13:
    gGameState.m_mode = GameState::MODE_FREESTYLE;
    break;
  case 14:
  case 15:
    if (f) {
      gGameState.m_settings.m_curTrack[4] = k;
    }
    gGameState.m_mode = GameState::MODE_TRAFFIC;
    break;
  case 16:
  case 17:
    if (f) {
      gGameState.m_settings.m_curTrack[2] = k;
    }
    gGameState.m_mode = GameState::MODE_DRAGSTER;
    break;
  }
}

int Race::ChooseTrack() {
  GameSettings *t = &gGameState.m_settings;
  int ok = 1;

  if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
    Championship *l = Championship::Current();
    ChampProgress *c = ChampProgress::Current();
    ChampStage *e = &l->m_stages[c->m_stage];

    if (gGameState.m_bonus == -1) {
      gGameState.m_track = e->m_tracks[c->m_race];
      gGameState.m_bike = l->m_stages[c->m_stage].m_bike;
      gGameState.m_p1Bike = gGameState.m_seatBikes[0];
      gGameState.m_aiSkill = e->m_settings[gGameState.m_difficulty][c->m_race];
    } else {
      switch (gGameState.m_bonus) {
      case 2:
        gGameState.m_track = 16;
        break;
      case 5:
        gGameState.m_track = 13;
        break;
      case 6:
        gGameState.m_track = 14;
        break;
      case 7:
        gGameState.m_track = 11;
        break;
      case 8:
        gGameState.m_track = 17;
        break;
      case 9:
        gGameState.m_track = 15;
        break;
      case 10:
        gGameState.m_track = 12;
        break;
      }
      Race::GameModeForTrack(gGameState.m_track, 0);
      gGameState.m_p1Bike = 0;
      gGameState.m_seatBikes[0] = 0;
      gGameState.m_bike = 0;
      gGameState.m_aiSkill = 0;
    }
    gGameState.m_laps = TrackList::Get()->m_tracks[gGameState.m_track].m_laps;
  } else if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
    SeriesRace *k = &gSeriesTable->m_races[gGameState.m_seriesEntry];

    gGameState.m_track = k->m_track;
    gGameState.m_bike = k->m_bike;
    gGameState.m_seatBikes[0] = gGameState.m_p1Bike = k->m_p1Bike;
    gGameState.m_laps = k->m_laps;
    gGameState.m_aiCount = k->m_aiCount;
    gGameState.m_aiSkill = k->m_aiSkill[gGameState.m_difficulty];
  } else {
    int n, i;
    int *p, *q;

    gGameState.ClearPlaces();
    if (gGameState.m_twoPlayers == ok) {
      Race::GameModeForTrack(t->m_curTrack[1], 1);
    }
    if (gGameState.m_mode == GameState::MODE_FREESTYLE) {
      gGameState.m_track = 13;
      gGameState.m_p1Bike = 0;
    } else if (gGameState.m_mode == GameState::MODE_TRIAL) {
      gGameState.m_p1Bike = 0;
      gGameState.m_track = t->m_curTrack[3];
    } else if (gGameState.m_mode == ok) {
      gGameState.m_p1Bike = 0;
      gGameState.m_track = t->m_curTrack[4];
    } else if (gGameState.m_mode == GameState::MODE_DRAGSTER) {
      gGameState.m_p1Bike = 0;
      gGameState.m_track = t->m_curTrack[2];
    } else {
      gGameState.m_track =
          gGameState.m_settings.m_curTrack[gGameState.m_twoPlayers];
    }
    i = 0;
    if (gGameState.m_track == 0 || gGameState.m_track == 2 ||
        gGameState.m_track == 3 || gGameState.m_track == 4 ||
        gGameState.m_track == 5 || gGameState.m_track == 11 ||
        gGameState.m_track == 12 || gGameState.m_track == 13) {
      i = 1;
    }
    gGameState.m_bike = t->m_category[gGameState.m_twoPlayers][i];
    if (gGameState.m_mode == GameState::MODE_TRAINING_SHADOW) {
      gGameState.m_laps = 1;
    } else {
      gGameState.m_laps = TrackList::Get()->m_tracks[gGameState.m_track].m_laps;
    }
    n = 1;
    p = &gGameState.m_seatBikes[1];
    q = &gGameState.m_p2Bike;
    do {
      *p-- = *q--;
    } while (--n >= 0);
  }
  {
    int c = gGameState.m_laps;
    int r;

    if (c > 0) {
      r = 8;
      if (c < 9) {
        r = c;
      }
    } else {
      r = 1;
    }
    gGameState.m_laps = r;
  }
  if ((u32)(gGameState.m_track - 11) < 7 && gGameState.m_bike == 1) {
    gGameState.m_bike = 0;
  }
  if (ok) {
    gBikeSuffix = gGameState.m_bike == 1 ? gBikeSuffixB : gEmptySuffix;
  }
  return 1;
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gRaceSlotsRodataPad __attribute__((section(".rodata"))) = 0;

int Race::Start() {
  int r = Race::ChooseTrack();

  if (r) {
    r = Race::PostModules();
  }
  return r;
}

// clang-format off
TrackMemBudget gTrackMemBudgets[18] = {
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {424, 1, 800, 800}, {186, 1, 400, 400}, {0, 0, 0, 0}, {23, 1, 70, 70}, {104312, 1, 90036, 99984}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1462, 1, 462, 480}, {268, 1, 145, 122}, {0, 0, 0, 0}, {238, 1, 63, 70}, {70744, 1, 85096, 64096}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1400, 1, 800, 800}, {1200, 1, 400, 400}, {0, 0, 0, 0}, {186, 1, 80, 80}, {85000, 1, 95000, 95000}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1164, 1, 800, 800}, {364, 1, 400, 400}, {0, 0, 0, 0}, {46, 1, 80, 80}, {84940, 1, 95000, 95000}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1544, 1, 1141, 1234}, {274, 1, 183, 438}, {0, 0, 0, 0}, {256, 1, 63, 92}, {67808, 1, 71276, 78328}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {996, 1, 292, 669}, {876, 1, 282, 461}, {0, 0, 0, 0}, {293, 1, 84, 143}, {71800, 1, 90036, 90036}, 1},
    {{0x26C0, 0x0, 0x26C0, 0x26C0}, {1754, 0, 1141, 447}, {274, 0, 183, 84}, {0, 0, 0, 0}, {331, 0, 63, 54}, {67808, 0, 71276, 47320}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1500, 1, 654, 584}, {850, 1, 26, 25}, {0, 0, 0, 0}, {262, 1, 61, 33}, {95000, 1, 81872, 79028}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1473, 1, 812, 1026}, {359, 1, 150, 178}, {0, 0, 0, 0}, {136, 1, 57, 61}, {61428, 1, 94228, 94328}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1462, 1, 1141, 1234}, {242, 1, 183, 178}, {0, 0, 0, 0}, {126, 1, 63, 70}, {55796, 1, 71276, 66436}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1756, 1, 1253, 1234}, {505, 1, 183, 142}, {0, 0, 0, 0}, {100, 1, 63, 70}, {77164, 1, 71276, 59320}, 1},
    {{0x26C0, 0x0, 0x26C0, 0x26C0}, {594, 0, 340, 378}, {1262, 0, 827, 916}, {0, 0, 0, 0}, {200, 1, 110, 100}, {94800, 1, 129368, 100000}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1000, 1, 861, 820}, {863, 1, 827, 650}, {0, 0, 0, 0}, {200, 1, 120, 120}, {90500, 1, 129368, 100000}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {3746, 1, 750, 750}, {770, 1, 568, 462}, {0, 0, 0, 0}, {601, 1, 156, 111}, {74196, 1, 85000, 85000}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {976, 1, 354, 354}, {110, 1, 52, 52}, {0, 0, 0, 0}, {117, 1, 32, 32}, {62060, 1, 73536, 73536}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1800, 1, 800, 800}, {244, 1, 400, 400}, {0, 0, 0, 0}, {262, 1, 70, 70}, {70000, 1, 85000, 85000}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1650, 1, 736, 1000}, {0, 1, 133, 168}, {0, 0, 0, 0}, {441, 1, 130, 248}, {53000, 1, 51308, 41608}, 1},
    {{0x26C0, 0x264C, 0x26C0, 0x26C0}, {1650, 1, 736, 983}, {180, 1, 133, 166}, {0, 0, 0, 0}, {290, 1, 130, 167}, {60000, 1, 51308, 41608}, 1},
};
// clang-format on
char gMemUsedFormat[] = "Mem. Used: %d ko\n";
char gBikeSuffixB[] = "b";

// The race's seats from the mode. The 1 is a local (one) set before
// Race::TrackKind and stored by the first switch's case 0, so the compare with
// 1 takes its saved register. The colours' loop has a counter of its own (j):
// with i's pseudo the three pointers' registers were the other way round. The
// bike is loaded again in each pass of that loop: the byte store into the
// seats may alias it, the same object.
int Race::PostModules() {
  int n1, n2, n3;
  int i, m;
  int one;

  one = 1;
  gGameState.Nop();
  gRaceArgsCourseKind = Race::TrackKind(gGameState.m_track);
  n1 = 0;
  n3 = 0;
  gRaceArgsLaps = gGameState.m_laps;
  n2 = 0;
  switch (gGameState.m_twoPlayers) {
  case 0:
    n1 = one;
    break;
  case 1:
    n1 = 2;
    break;
  }
  switch (gGameState.m_mode) {
  case GameState::MODE_TRAINING:
    gRaceArgsLaps = 1;
    n1 = 1;
    if (gGameState.m_twoPlayers == n1) {
      gRaceArgsMode = Race::MODE_TRAINING_SHADOW;
      n2 = 1;
    } else {
      gRaceArgsMode = n1;
    }
    break;
  case GameState::MODE_TIME_ATTACK:
    gRaceArgsMode = Race::MODE_TIME_ATTACK;
    n1 = 1;
    n2 = 1;
    break;
  case GameState::MODE_TRAINING_SHADOW:
    gRaceArgsMode = Race::MODE_TRAINING_SHADOW;
    n1 = 1;
    n2 = 1;
    break;
  case GameState::MODE_TRAFFIC:
    if (gGameState.m_twoPlayers == 1) {
      gRaceArgsMode = Race::MODE_RACE_2P;
    } else {
      gRaceArgsMode = Race::MODE_RACE;
      n3 = 1;
    }
    break;
  case GameState::MODE_DRAGSTER:
  case GameState::MODE_SINGLE_RACE:
    if (gGameState.m_twoPlayers == 1) {
      gRaceArgsMode = Race::MODE_RACE_2P;
      break;
    }
  case GameState::MODE_CHAMPIONSHIP:
    gRaceArgsMode = Race::MODE_RACE;
    n3 = 4;
    break;
  case GameState::MODE_QUICK_ARCADE:
    if (gGameState.m_twoPlayers == 1) {
      gRaceArgsMode = Race::MODE_RACE_2P;
    } else {
      n3 = gGameState.m_aiCount;
      gRaceArgsMode = Race::MODE_RACE;
    }
    break;
  case GameState::MODE_TRIAL:
    if (gGameState.m_twoPlayers == 1) {
      gRaceArgsMode = Race::MODE_TRIAL_2P;
    } else {
      gRaceArgsMode = Race::MODE_TRIAL;
    }
    break;
  case GameState::MODE_FREESTYLE:
    if (gGameState.m_twoPlayers == 1) {
      gRaceArgsMode = Race::MODE_FREESTYLE_2P;
    } else {
      gRaceArgsMode = Race::MODE_FREESTYLE;
    }
    break;
  default:
    gRaceArgsMode = 0;
    break;
  }
  gGameState.m_aiCount = n3;
  i = 0;
  {
    int k1 = n1 - 1, k3 = n3 - 1, k2 = n2 - 1;

    for (; k1 >= 0; k1--) {
      gGameState.m_seats[i++].m_kind = RaceEntry::KIND_PLAYER;
    }
    for (; k2 >= 0; k2--) {
      gGameState.m_seats[i++].m_kind = RaceEntry::KIND_GHOST;
    }
    for (; k3 >= 0; k3--) {
      gGameState.m_seats[i++].m_kind = RaceEntry::KIND_AI;
    }
  }
  for (; i < 5; i++) {
    gGameState.m_seats[i].m_kind = RaceEntry::KIND_NONE;
  }
  m = 8;
  if ((u32)(gRaceArgsCourseKind - 3) < 2 || gRaceArgsCourseKind == 6) {
    m = 1;
  }

  {
    int j = 0;

    do {
      gGameState.m_seats[j].m_colour =
          *(u8 *)(&gGameState.m_p1Bike + j) + m * gGameState.m_bike;
      j++;
    } while (j < n1);
  }
  gMr3RaceArgs = 0;
  gMr3ModuleRunner.Post(1, -1, ModuleMsg::WHAT_SET_SLOTS, &gMr3ModuleSlots,
                        CModule::KIND_MR3, CModule::KIND_GAME_MENU, 0);
  gMr3ModuleRunner.Post(
      2, -1, ModuleMsg::WHAT_CREATE, CModule::KIND_MR3, 2, &gMr3RaceArgs,
      CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE | CModule::FLAG_INPUT);
  gMr3ModuleRunner.Post(2, -1, ModuleMsg::WHAT_CREATE, CModule::KIND_GAME_MENU,
                        1, &gMr3RaceArgs, 0);
  return 1;
}

int CModuleMr3::RaceQuitToMenu(CModuleGameMenu *b) {
  gMr3ModuleRunner.Post(0, -1, ModuleMsg::WHAT_DELETE, this);
  gMr3ModuleRunner.Post(0, -1, ModuleMsg::WHAT_DELETE, b);
  gMr3ModuleRunner.Post(1, -1, ModuleMsg::WHAT_SET_SLOTS, 0);
  gMr3ModuleRunner.Post(
      2, -1, ModuleMsg::WHAT_CREATE, CModule::KIND_MENU, 2, &gMr3RaceArgs,
      CModule::FLAG_ACTIVE | CModule::FLAG_VISIBLE | CModule::FLAG_INPUT);
  gGameState.m_showRecords = 0;
  return 1;
}

int CModuleMr3::RaceNext(CModuleGameMenu *b) {
  int r;

  gMr3ModuleRunner.Post(0, -1, ModuleMsg::WHAT_DELETE, this);
  gMr3ModuleRunner.Post(0, -1, ModuleMsg::WHAT_DELETE, b);
  r = Race::Start();
  gGameState.m_showRecords = 1;
  return r;
}

/* "Data\\Final\\", a name from the table, ".bs". */
char *Track::PictureFileName(int k) {
  char *b = gTextWork;
  char *n = gTrackShortNames[k];

  memcpy(gTextWork, "Data\\Final\\", 12);
  strcat(b, n);
  strcat(b, ".bs");
  return b;
}

extern char gRecordTimeFormat[], gRecordShortFormat[], gRecordNoTimeText[],
    gRecordNoShortText[];

// The records' formats, named: Track::DrawRecords reads two of them twice, and
// the data has each once (the file's literals aren't merged)
char gRecordTimeFormat[] = "%02d:%02d:%02d";
char gRecordShortFormat[] = "       %02d";
char gRecordNoTimeText[] = "--:--:--";
char gRecordNoShortText[] = "       --";

// The text's colour, set if it changed
static inline void SetTextColour(int c) {
  if (Font::s_colour != c) {
    Font::s_colour = c;
    Font::SetColour();
  }
}

/* The course's records shown: the five best times with their names, and
 * the best lap's unless the course has none; or, with a, nothing. */
void Track::DrawRecords(int a) {
  if (gGameState.m_showRecords && !a) {
    char *name = Track::PictureFileName(gGameState.m_track);
    Font *font = (Font *)Vrm::s_table[49];
    Display *d = gDisplay;
    TrackRecords *b;
    int i;
    char buf[0x38];

    if (!font) {
      font = (Font *)Vrm::s_table[19];
    }
    d->Flip();
    Loading::ShowPicture(0, name);
    d->BeginFrame();
    if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
      b = &((TrackRecords *)&gGameState.m_records[0])[gGameState.m_track];
    } else {
      b = &((TrackRecords *)&gGameState.m_records[0].m_b)[gGameState.m_track];
    }
    Font::s_flags = 0;
    if (Font::s_mode != 8 || Font::s_grey) {
      Font::s_mode = 8;
      Font::s_grey = 0;
      Font::SetColour();
    }
    gDisplay->SelectScreen(0);
    for (i = 0; i < 5; i++) {
      int t;
      Record *e = &b->m_a.m_best[i];

      SetTextColour(0xFFFF);
      font->DrawText(e->m_name, 0x1E, i * 10 + 0x5B);
      SetTextColour(0xFFFFFF);
      t = e->m_value;
      if (t != -1) {
        if (gGameState.m_track != 13) {
          int m, s, c;

          TimeSplit(t, &m, &s, &c);
          sprintf(buf, gRecordTimeFormat, m, s, c);
        } else {
          sprintf(buf, gRecordShortFormat, t);
        }
        if (!i) {
          SetTextColour(0xFF);
        }
      } else if (gGameState.m_track != 13) {
        sprintf(buf, gRecordNoTimeText);
      } else {
        sprintf(buf, gRecordNoShortText);
      }
      font->DrawText(buf, 0x46, i * 10 + 0x5B);
    }
    if (gGameState.m_track != 13 && gGameState.m_track != 11 &&
        gGameState.m_track != 12) {
      SetTextColour(0xFFFF);
      font->DrawText(b->m_a.m_one.m_name, 0x1E, 0xAA);
      if (b->m_a.m_one.m_value != -1) {
        int m, s, c;

        TimeSplit(b->m_a.m_one.m_value, &m, &s, &c);
        sprintf(buf, gRecordTimeFormat, m, s, c);
      } else {
        sprintf(buf, gRecordNoTimeText);
      }
      SetTextColour(0xFFFFFF);
      font->DrawText(buf, 0x46, 0xAA);
    }
    d->EndFrame();
    d->Render();
    d->Flip();
    d->BeginFrame();
    d->EndFrame();
    d->Render();
    d->Flip();
  } else {
    Loading::ShowPicture(1, 0);
  }
}

// The scale's start: its size times 281/256, doubled
inline int TrackMemBudget::Base() {
  return m_fixedSizes[m_layout] * 281 / 256 * 2;
}

// A layout's spare count times 31 (an inline of its own: the original reads it
// through a copy of the column's address)
inline int TrackMemBudget::SpareCountScaled(int k) {
  return m_spareCounts[k] * 31;
}

// Its length: the kind's weighted sum (doubled past the first kind), plus the
// start
inline int TrackMemBudget::Length() {
  int k = m_layout;
  int t = (m_flatCounts[k] * 15 + SpareCountScaled(k)) * 4 +
          m_shadedCounts[k] * 72 + m_sectorCounts[k] * 146;
  int b = Base();

  return (k ? t * 2 : t) + b;
}

/* Inline, after their callers: GCC writes them at the file's end, newest
 * first, before the slots owner's methods and the class table's destructors
 * (docs/decomp.md, "The order at the end of a file"). */
inline int TrackMemBudget::Size() { return Length(); }

/* x placed on the scale, in steps of y. */
inline int TrackMemBudget::Scale(int x, int y, int z) {
  int b = Base();

  x -= b;
  return x / z * y / ((Length() - b) / z + 1);
}

/* The file's .sbss (0x800CB1C0-0x800CB2F0; docs/data_map.md, ".bss"):
 * CModuleMr3::LevelFileName's buffer, the race's four argument words, then the
 * race's slots owner, which the file's static initializer builds under its
 * sentry (on 8). The file is built with -fconserve-space (the Makefile), so
 * each is a common symbol, which psylink allocated in the order of their names
 * (maspsx_plus.py, "Commons"). */
char gMr3LevelFileName[0x100];
int gMr3RaceArgs;
int gRaceArgsMode;
int gRaceArgsLaps;
int gRaceArgsCourseKind;
RaceSlots gMr3ModuleSlots;
