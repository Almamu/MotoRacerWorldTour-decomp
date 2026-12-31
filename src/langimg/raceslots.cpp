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
#include <libgpu.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Classes on Cobjet and CName, their globals
 * (docs/matching/issue-30-langimg-chunk29.md) */

// The race's modules' slots owner (module.h's RaceSlots), this file's
extern RaceSlots gMr3ModuleSlots;
// The tracks' short names, by number (database.cpp's, 18 of them), declared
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
  int sectors = Scale(n, m_sectorCounts[m_layout], 0x92);
  int flat = Scale(n, m_flatCounts[m_layout], 0x3C);
  int shaded = Scale(n, m_shadedCounts[m_layout], 0x48);
  int spare = Scale(n, m_spareCounts[m_layout], 0x7C);

  v->Setup(g->m_world->m_blockCount, sectors, flat, shaded, spare,
           g->m_world->m_mesh, g->m_world->m_blocks, f);
}

/* CModuleMr3's, Race's and Track's functions sit among the race's slots here
 * as in the original (their classes' files are other objects). The file's
 * tables and vtables end its .sdata and its first functions read them, so it
 * can't be cut. */
char *CModuleMr3::LevelFileName(int i, int x, int f) {
  char *fmt = gLevelFileFormat;
  char **name = &gTrackShortNames[i];
  char *bike = gBikeSuffix;
  char *two = f == 1 ? gLevelSuffix2 : gEmptySuffix;

  sprintf(gMr3LevelFileName, fmt, *name, bike, two, 's');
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
  CModuleMr3 *race = (CModuleMr3 *)m_modules[0];
  CModuleGameMenu *menu = (CModuleGameMenu *)m_modules[1];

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
        &race->m_objects,       &race->m_models,        &race->m_anims,
        &race->m_levelRoot3,    &race->m_levelRoot4,    &race->m_coll,
        &race->m_world,         &race->m_seqs,          &race->m_animList,
        &race->m_lods,          &race->m_cockpit,       &gLevelRoot11,
        &SkidMarks::s_instance, &SceneSounds::s_sounds, &Vrm::s_tableHashes,
        &race->m_race,          &race->m_trackCams,     &race->m_trackCam,
        &race->m_drawCount,     &RacePanel::s_instance, &HudUnits::s_instance,
        &gLevelRoot21,          &gHudLayouts,           &RaceGap::s_instance,
        &TrickMsg::s_instance,  &race->m_bumps,         &race->m_steps,
        &race->m_backdrop,      &race->m_track,         &race->m_textIds,
        &race->m_traffic,       &race->m_aiTunings,     &race->m_motors,
        &race->m_unusedRoot33,  &race->m_startAngles,   &race->m_stepSeqsOn,
        &race->m_chars,         &race->m_script,        &race->m_map,
        &menu->m_models,        &menu->m_levelRoot3,    &menu->m_scene,
        &menu->m_anims,         &menu->m_bikeSprites,   &race->m_unusedRoot44,
        &race->m_replayWords,   &race->m_demo,          &gMr3BufferSizes,
        &TrackVis::s_instance,  &race->m_pics,          &race->m_restarts,
    };
    void **varList = vars;
    SdfExport exports[1] = {{&race->m_buffer, &race->m_bufferSize}};

    // m_now's m_f, bit 30 (its meaning isn't known): VRAM cleared without it
    if (!(gTimer.m_nowWord & 0x40000000)) {
      RECT area;

      area.x = 0;
      area.y = 0;
      area.w = 0x200; // VRAM's first 512 columns
      area.h = DISPLAY_VRAM_HEIGHT;
      ClearImage(&area, 0, 0, 0);
    }
    if ((m_level = Sdf::Load(gMr3LevelFileName, varList,
                             sizeof(vars) / sizeof(vars[0]), cls,
                             sizeof(cls) / sizeof(cls[0]), exports,
                             sizeof(exports) / sizeof(exports[0]))) != 0) {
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
  TrackMemBudget *budget = &gTrackMemBudgets[gGameState.m_track];
  CModuleMr3 *race = (CModuleMr3 *)m_modules[0];
  int heapFree, blocks;
  int margin = 16;

  budget->m_layout = gDisplayTable.GetDisplay(*m_args[0])->m_screens.m_layout;
  heapFree = HeapLargestFree() - margin;
  // a word per block, by view
  blocks = race->m_world->m_blockCount << 2;
  if (budget->m_layout) {
    blocks = race->m_world->m_blockCount << 3;
  }
  {
    int size = budget->Size();
    size = size * 281 / 256;
    // in KB, rounded up
    printf(gMemUsedFormat, (u32)(_ramsize - margin - heapFree + size + blocks +
                                 _stacksize + 0x3FF) >>
                               10);
  }
  heapFree -= blocks;
  budget->Show(heapFree, race, &gWorldViews[0], 0);
  gRndSplitLength = 80;
  if (budget->m_layout) {
    budget->Show(heapFree, race, &gWorldViews[1], 1);
    gRndSplitLength = 190;
  }
  heapFree = HeapLargestFree() - margin;
  gDisplay->AllocPackets((heapFree / 2) & ~3); // half of it, in words
  return 1;
}

int RaceSlots::Stop() {
  Music::Stop(0);
  free((void *)m_level);
  Sfx::UnloadRace();
  return 1;
}

int RaceSlots::End() {
  Display *display;

  gWorldViews[0].Free();
  gWorldViews[1].Free();
  Track::DrawRecords(0);
  Vrm::Free();
  display = gDisplay;
  display->FreePackets();
  return 1;
}

/* A guest: Race's (race.cpp, another object), where the original has it. */

/* A save's settings copied out. */
int Race::SettingsRestore(DemoHeader *s) {
  int restored = 0;

  if (s) {
    gGameState.m_laps = s->m_laps;
    gGameState.m_track = s->m_track;
    gGameState.m_bike = s->m_bike;
    gGameState.m_mode = s->m_mode;
    gGameState.m_twoPlayers = s->m_twoPlayers;
    restored = 1;
    gGameState.m_difficulty = s->m_difficulty;
    gGameState.m_aiSkill = s->m_aiSkill;
    gGameState.m_p1Bike = (s8)s->m_seats.m_seat[0].m_colour;
    gGameState.m_seatBikes[0] = s->m_seats.m_seat[0].m_bike;
    *(ReplayDemoSeats *)gGameState.m_seats = s->m_seats;
    *(ReplayDemoWords *)gGameState.m_entryOrder = s->m_entryOrder;
  }
  return restored;
}

/* A demo set up for k: the settings reset, then three of chunk_24's items. */
int Race::StartDemo(int k) {
  gGameState.m_track = k;
  gGameState.m_demo = 2; // a demo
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
  GameSettings *settings = &gGameState.m_settings;
  int difficulty = settings->m_difficulty;
  int p1Bike = settings->m_bike[0];
  int p2Bike = settings->m_bike[1];
  int team = settings->m_champTeam;
  int twoPlayers = settings->m_twoPlayers;

  gGameState.m_demo = 0;
  gGameState.m_retries = 0;
  gGameState.m_difficulty = difficulty;
  gGameState.m_p1Bike = p1Bike;
  gGameState.m_p2Bike = p2Bike;
  gGameState.m_seatBikes[0] = team;
  gGameState.m_twoPlayers = twoPlayers;
  gGameState.m_mode = gGameState.m_settings.m_gameMode[twoPlayers];
  gGameState.m_aiSkill = 0;
  if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
    gGameState.SeriesStart();
  } else if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
    int champ = settings->m_curChamp;

    // pointer arithmetic: the table's address is set up apart (an index
    // of the small gGameState folds it into the load)
    gGameState.ChampChoose(champ,
                           (gGameState.m_settings.m_champ + champ)->m_stage);
  } else if (twoPlayers == 1) {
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

/* The game mode from a track (0-10 the races', 11-12 the trials', 13 the
 * freestyle's, 14-15 the traffic's, 16-17 the dragster's), and with keep the
 * track kept as the mode's own (m_curTrack: 2 DragsterTrack, 3 TrialTrack, 4
 * TrafficTrack). */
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
  GameSettings *settings = &gGameState.m_settings;
  int ok =
      1; // 1: also compared as m_twoPlayers (two) and GameState::MODE_TRAFFIC

  if (gGameState.m_mode == GameState::MODE_CHAMPIONSHIP) {
    Championship *champ = Championship::Current();
    ChampProgress *progress = ChampProgress::Current();
    ChampStage *stage = &champ->m_stages[progress->m_stage];

    if (gGameState.m_bonus == -1) {
      gGameState.m_track = stage->m_tracks[progress->m_race];
      gGameState.m_bike = champ->m_stages[progress->m_stage].m_bike;
      gGameState.m_p1Bike = gGameState.m_seatBikes[0];
      gGameState.m_aiSkill =
          stage->m_settings[gGameState.m_difficulty][progress->m_race];
    } else {
      // the bonus race (its flag, m_flagPtrs' index) and its track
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
    gGameState.m_laps =
        Singleton<TrackList>::Get()->m_tracks[gGameState.m_track].m_laps;
  } else if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
    SeriesRace *seriesRace = &gSeriesTable->m_races[gGameState.m_seriesEntry];

    gGameState.m_track = seriesRace->m_track;
    gGameState.m_bike = seriesRace->m_bike;
    gGameState.m_seatBikes[0] = gGameState.m_p1Bike = seriesRace->m_p1Bike;
    gGameState.m_laps = seriesRace->m_laps;
    gGameState.m_aiCount = seriesRace->m_aiCount;
    gGameState.m_aiSkill = seriesRace->m_aiSkill[gGameState.m_difficulty];
  } else {
    int n, dirt;
    int *seatBike, *playerBike;

    gGameState.ClearPlaces();
    if (gGameState.m_twoPlayers == ok) {
      Race::GameModeForTrack(settings->m_curTrack[1], 1);
    }
    // the modes' own tracks (GameModeForTrack's), 13 the freestyle's
    if (gGameState.m_mode == GameState::MODE_FREESTYLE) {
      gGameState.m_track = 13;
      gGameState.m_p1Bike = 0;
    } else if (gGameState.m_mode == GameState::MODE_TRIAL) {
      gGameState.m_p1Bike = 0;
      gGameState.m_track = settings->m_curTrack[3];
    } else if (gGameState.m_mode == ok) {
      gGameState.m_p1Bike = 0;
      gGameState.m_track = settings->m_curTrack[4];
    } else if (gGameState.m_mode == GameState::MODE_DRAGSTER) {
      gGameState.m_p1Bike = 0;
      gGameState.m_track = settings->m_curTrack[2];
    } else {
      gGameState.m_track =
          gGameState.m_settings.m_curTrack[gGameState.m_twoPlayers];
    }
    // the dirt tracks take the CategoryDirt bike (m_category's second)
    dirt = 0;
    if (gGameState.m_track == 0 || gGameState.m_track == 2 ||
        gGameState.m_track == 3 || gGameState.m_track == 4 ||
        gGameState.m_track == 5 || gGameState.m_track == 11 ||
        gGameState.m_track == 12 || gGameState.m_track == 13) {
      dirt = 1;
    }
    gGameState.m_bike = settings->m_category[gGameState.m_twoPlayers][dirt];
    if (gGameState.m_mode == GameState::MODE_TRAINING_SHADOW) {
      gGameState.m_laps = 1;
    } else {
      gGameState.m_laps =
          Singleton<TrackList>::Get()->m_tracks[gGameState.m_track].m_laps;
    }
    // the two players' bikes into the seats
    n = 1;
    seatBike = &gGameState.m_seatBikes[1];
    playerBike = &gGameState.m_p2Bike;
    do {
      *seatBike-- = *playerBike--;
    } while (--n >= 0);
  }
  {
    int laps = gGameState.m_laps;
    int clamped;

    if (laps > 0) {
      clamped = RACE_MAX_LAPS;
      if (laps <= RACE_MAX_LAPS) {
        clamped = laps;
      }
    } else {
      clamped = 1;
    }
    gGameState.m_laps = clamped;
  }
  // the second bike (b) not on the tracks from 11 on (trial to dragster)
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
  int started = Race::ChooseTrack();

  if (started) {
    started = Race::PostModules();
  }
  return started;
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
  int players, ghosts, ais; // the seats of each kind
  int i, coloursPerBike;
  int one;

  one = 1;
  gGameState.Nop();
  gRaceArgsCourseKind = Race::TrackKind(gGameState.m_track);
  players = 0;
  ais = 0;
  gRaceArgsLaps = gGameState.m_laps;
  ghosts = 0;
  switch (gGameState.m_twoPlayers) {
  case 0:
    players = one;
    break;
  case 1:
    players = 2;
    break;
  }
  switch (gGameState.m_mode) {
  case GameState::MODE_TRAINING:
    gRaceArgsLaps = 1;
    players = 1;
    if (gGameState.m_twoPlayers == players) {
      gRaceArgsMode = Race::MODE_TRAINING_SHADOW;
      ghosts = 1;
    } else {
      gRaceArgsMode = players; // 1, Race::MODE_TRAINING
    }
    break;
  case GameState::MODE_TIME_ATTACK:
    gRaceArgsMode = Race::MODE_TIME_ATTACK;
    players = 1;
    ghosts = 1;
    break;
  case GameState::MODE_TRAINING_SHADOW:
    gRaceArgsMode = Race::MODE_TRAINING_SHADOW;
    players = 1;
    ghosts = 1;
    break;
  case GameState::MODE_TRAFFIC:
    if (gGameState.m_twoPlayers == 1) {
      gRaceArgsMode = Race::MODE_RACE_2P;
    } else {
      gRaceArgsMode = Race::MODE_RACE;
      ais = 1;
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
    ais = RACE_MAX_ENTRIES - 1;
    break;
  case GameState::MODE_QUICK_ARCADE:
    if (gGameState.m_twoPlayers == 1) {
      gRaceArgsMode = Race::MODE_RACE_2P;
    } else {
      ais = gGameState.m_aiCount;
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
  gGameState.m_aiCount = ais;
  i = 0;
  {
    int playersLeft = players - 1, aisLeft = ais - 1, ghostsLeft = ghosts - 1;

    for (; playersLeft >= 0; playersLeft--) {
      gGameState.m_seats[i++].m_kind = RaceEntry::KIND_PLAYER;
    }
    for (; ghostsLeft >= 0; ghostsLeft--) {
      gGameState.m_seats[i++].m_kind = RaceEntry::KIND_GHOST;
    }
    for (; aisLeft >= 0; aisLeft--) {
      gGameState.m_seats[i++].m_kind = RaceEntry::KIND_AI;
    }
  }
  for (; i < RACE_MAX_ENTRIES; i++) {
    gGameState.m_seats[i].m_kind = RaceEntry::KIND_NONE;
  }
  // a player's colour: its bike's within the bike's eight, one each for the
  // trial, freestyle and dragster
  coloursPerBike = 8;
  if ((u32)(gRaceArgsCourseKind - Race::TRACK_TRIAL) < 2 ||
      gRaceArgsCourseKind == Race::TRACK_DRAGSTER) {
    coloursPerBike = 1;
  }

  {
    int j = 0;

    do {
      gGameState.m_seats[j].m_colour = *(u8 *)(&gGameState.m_p1Bike + j) +
                                       coloursPerBike * gGameState.m_bike;
      j++;
    } while (j < players);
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
  int started;

  gMr3ModuleRunner.Post(0, -1, ModuleMsg::WHAT_DELETE, this);
  gMr3ModuleRunner.Post(0, -1, ModuleMsg::WHAT_DELETE, b);
  started = Race::Start();
  gGameState.m_showRecords = 1;
  return started;
}

/* Guests: Track's (track.cpp, another object), where the original has them. */

/* "Data\\Final\\", a name from the table, ".bs". */
char *Track::PictureFileName(int k) {
  char *buf = gTextWork;
  char *name = gTrackShortNames[k];

  memcpy(gTextWork, "Data\\Final\\", sizeof("Data\\Final\\"));
  strcat(buf, name);
  strcat(buf, ".bs");
  return buf;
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
inline void Font::UseColour(int colour) {
  if (s_colour != colour) {
    s_colour = colour;
    SetColour();
  }
}

/* The course's records shown: the five best times with their names, and
 * the best lap's unless the course has none; or, with a, nothing. */
void Track::DrawRecords(int a) {
  if (gGameState.m_showRecords && !a) {
    char *name = Track::PictureFileName(gGameState.m_track);
    Font *font = (Font *)Vrm::s_table[49];
    Display *display = gDisplay;
    TrackRecords *records;
    int i;
    char buf[0x38];

    if (!font) {
      font = (Font *)Vrm::s_table[19];
    }
    display->Flip();
    Loading::ShowPicture(0, name);
    display->BeginFrame();
    if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
      records = &((TrackRecords *)&gGameState.m_records[0])[gGameState.m_track];
    } else {
      records =
          &((TrackRecords *)&gGameState.m_records[0].m_b)[gGameState.m_track];
    }
    Font::s_flags = Font::ALIGN_LEFT;
    if (Font::s_mode != Font::MODE_COLOUR || Font::s_grey) {
      Font::s_mode = Font::MODE_COLOUR;
      Font::s_grey = 0;
      Font::SetColour();
    }
    gDisplay->SelectScreen(0);
    // the names yellow, the times white, the best red (BGR); the freestyle's
    // track (13) has points, the trials' (11, 12) and its no best lap
    for (i = 0; i < 5; i++) { // m_best's
      int value;
      Record *record = &records->m_a.m_best[i];

      Font::UseColour(RGB(0xFF, 0xFF, 0));
      font->DrawText(record->m_name, 0x1E, i * 10 + 0x5B);
      Font::UseColour(RGB(0xFF, 0xFF, 0xFF));
      value = record->m_value;
      if (value != -1) {
        if (gGameState.m_track != 13) {
          int minutes, seconds, hundredths;

          TimeSplit(value, &minutes, &seconds, &hundredths);
          sprintf(buf, gRecordTimeFormat, minutes, seconds, hundredths);
        } else {
          sprintf(buf, gRecordShortFormat, value);
        }
        if (!i) {
          Font::UseColour(RGB(0xFF, 0, 0));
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
      Font::UseColour(RGB(0xFF, 0xFF, 0));
      font->DrawText(records->m_a.m_one.m_name, 0x1E, 0xAA);
      if (records->m_a.m_one.m_value != -1) {
        int minutes, seconds, hundredths;

        TimeSplit(records->m_a.m_one.m_value, &minutes, &seconds, &hundredths);
        sprintf(buf, gRecordTimeFormat, minutes, seconds, hundredths);
      } else {
        sprintf(buf, gRecordNoTimeText);
      }
      Font::UseColour(RGB(0xFF, 0xFF, 0xFF));
      font->DrawText(buf, 0x46, 0xAA);
    }
    display->EndFrame();
    display->Render();
    display->Flip();
    display->BeginFrame();
    display->EndFrame();
    display->Render();
    display->Flip();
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
  // the items' costs (0x3C, 0x7C, 0x48, 0x92 bytes) by their counts
  int items = (m_flatCounts[k] * 15 + SpareCountScaled(k)) * 4 +
              m_shadedCounts[k] * 72 + m_sectorCounts[k] * 146;
  int base = Base();

  return (k ? items * 2 : items) + base;
}

/* Inline, after their callers: GCC writes them at the file's end, newest
 * first, before the slots owner's methods and the class table's destructors
 * (docs/decomp.md, "The order at the end of a file"). */
inline int TrackMemBudget::Size() { return Length(); }

/* x placed on the scale, in steps of y. */
inline int TrackMemBudget::Scale(int x, int y, int z) {
  int base = Base();

  x -= base;
  return x / z * y / ((Length() - base) / z + 1);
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
