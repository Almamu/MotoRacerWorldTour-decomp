#include "common.h"

/* A file of the race module's (docs/source_files.md): from Mr3LevelFileName
 * (the old chunk_28's tail) to CNamedDelete, after RaceSlotsStaticInit, its
 * static initializer. Its data is 0x800C5F28-0x800C6518, its vtables last. */
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/frustum.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/mr3.h"
#include "langimg/music.h"
#include "langimg/racepanel.h"
#include "langimg/replay.h"
#include "langimg/rumble.h"
#include "langimg/screen.h"
#include "langimg/sdf.h"
#include "langimg/sfx.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "langimg/vtable.h"
#include "match.h"
#include "psyq.h"

/* Classes on Cobjet and CName, their globals
 * (docs/matching/issue-30-langimg-chunk29.md) */

extern "C" {
// The race's modules' slots owner (module.h's ModuleSlotsOwner, declared as its
// words: small, each address one la), its users count and its vtables
extern int gRaceSlotsUsers; // how many times constructed
extern int gRaceSlots, D_800CB2DC, D_800CB2E0, D_800CB2E4;
extern int gCNamedVtable; // a vtable
// CName's destructor, a plain function on the object
void CNameDtor29(void *o, int f) asm("_._5CName");
// Cobjet2dVFonts' base's destructor (its base has the vtable at 8, not
// modelled: cobjet.h)
void CNamedDelete(Cobjet2dVFonts *o, int f);
extern char *gTrackShortNames; // a table of names
// The race's Mr3RaceArgs, posted to the race module: its first word, then
// the mode, laps and track kind
// A track's memory budget (gTrackMemBudgets, one per track, this file's data):
// a scale's four weights for each of its kinds (the screen's layout, m_38), and
// its sizes. Only this file reads it, so the type stays here.
struct TrackMemBudget {
  u8 m_00[8];
  // By the layout (m_38): how many of each item, costing 0x3C, 0x48, 0x7C and
  // 0x92 bytes (TrackMemScale's sizes), and the fixed part (x 281/256 x 2)
  short m_08[4];
  short m_10[4]; // (m_08's)
  short m_18[4]; // (m_08's)
  short m_20[4]; // (m_08's)
  int m_28[4];   // the fixed part
  int m_38;      // the kind
};
int TrackMemSize(TrackMemBudget *o);
int TrackMemScale(TrackMemBudget *o, int x, int y, int z);
}

extern "C" {
extern Seat gGameSeats[1]; // gamestate.h's 5 seats, declared 8 bytes long (-G8:
                           // the index added first)
extern u8 gGameP1Bike_u8[8] __asm__(
    "gGameP1Bike"); // a colour by seat, 4 bytes each, declared 8 bytes long
extern int gRaceArgsMode, gRaceArgsLaps, gRaceArgsKind;
}

// What the code from Mr3LevelFileName to RaceStart (the old chunk_28's tail)
// declares

extern int gWorldViews; // the two WorldViews (world.h): declared small, so its
                        // address is an la
extern int gBikeSuffix;
extern int
    gBikeSuffixW[] asm("gBikeSuffix"); // the same word, read the other way
// The same word again under a second name: not one of the chunk's small
// globals, so maspsx reads it with lui/lw, as Mr3LevelFileName does
extern int gBikeSuffix_far;
SECOND_NAME("gBikeSuffix_far", "gBikeSuffix");
extern char gLevelFileFormat[];
extern char gLevelSuffix2[];
extern char gEmptySuffix[];
extern char gLevelFileName;
extern int gRaceSlots;
extern int gGameP1BikeSmall asm("gGameP1Bike");
extern int gGameSeatsSmall asm("gGameSeats"); // ReplayDemoSeats, declared small
extern int gGameEntryOrderSmall __asm__(
    "gGameEntryOrder"); // ReplayDemoWords, declared small
extern int gSettingsCurTrack_la __asm__(
    "gSettingsCurTrack"); // declared small: its address one la
extern int gGameP2Bike_arr[] __asm__("gGameP2Bike");
extern int gGameP2Bike_la __asm__("gGameP2Bike");
extern int gGameSeatBike2_la __asm__("gGameSeatBike2");
extern SeriesTable *gSeriesTable; // the data file's root 3 (other chunks
                                  // read it as ints)
extern char gBikeSuffixB[];
extern TrackMemBudget gTrackMemBudgets[];
// The display's vtable: the entry at 0x60
extern int _ramsize;
extern int _stacksize;
extern int gRndSplitLength;
extern char gMemUsedFormat[];
extern "C" {}

// The four values of a screen, then a sound set from them
static inline void Show28(TrackMemBudget *e, int n, CModuleMr3 *g, void *snd,
                          int f) {
  int a = TrackMemScale(e, n, e->m_20[e->m_38], 0x92);
  int b = TrackMemScale(e, n, e->m_08[e->m_38], 0x3C);
  int c = TrackMemScale(e, n, e->m_10[e->m_38], 0x48);
  int d = TrackMemScale(e, n, e->m_18[e->m_38], 0x7C);

  ((WorldView *)snd)
      ->Setup(g->m_world->m_blockCount, a, b, c, d, g->m_world->m_mesh,
              (int)g->m_world->m_blocks, f);
}

char *Mr3LevelFileName(int i, int x, int f) {
  char *fmt = gLevelFileFormat;
  char **name = (char **)((u8 *)&gTrackShortNames + (i << 2));
  int w = gBikeSuffix_far;
  char *s = f == 1 ? gLevelSuffix2 : gEmptySuffix;

  sprintf(&gLevelFileName, fmt, *name, w, s, 0x73);
  return &gLevelFileName;
}

// The eleven classes, copied as one (the original's copy of its array: a
// wrapper for the copy only, so it stays here)
struct SdfClassList {
  SdfClass m_e[11];
};
// A string of n bytes, copied as a block (byte-aligned: lwl/lwr)
template <int N> struct Chars {
  char m_c[N];
};
extern char gCanimVertexClassName[], gCanimSideClassName[],
    gCanimMoveClassName[], gCanimMoveCameraClassName[], gCobjetClassName[],
    gCobjetHudClassName[], gCobjetCameraMotionClassName[],
    gCobjetMotoHumainClassName[], gCobjetVFontsClassName[],
    gCobjet2dVFontsClassName[], gCobjetLightMotionClassName[];
extern int D_800C5E0C, gSkidMarks, gSceneSounds, gHudUnits, D_800CBDB8,
    gHudLayouts, gRaceGap, gTrickMsg, gMr3BufferSizes, gTrackVis;
extern "C" {
void func_800200E4(void);
// CobjetMotoHumain's constructor (bike.h's other declarations clash with
// this file's), on its storage, giving the Cobjet it is
Cobjet *MotoHumainInit(void *b) __asm__("__16CobjetMotoHumain");
void memsetVoid(void *p, int c, unsigned int n) asm("memset");
}

// A class's entry, its name copied as n bytes and the rest cleared: a macro,
// as an inline function keeps a temporary (the frame grows by 8, checked);
// memsetVoid, memset declared void, for the tail's clear (the original's
// $v0/$v1, below)
#define SET_CLASS_ENTRY(e, s, n, v)                                            \
  memset(&(e), 0, sizeof(SdfClass));                                           \
  *(Chars<n> *)(e).m_name = *(Chars<n> *)(s);                                  \
  memsetVoid((e).m_name + (n), 0, 0x20 - (n));                                 \
  (e).m_vtable = (int)(v);

/* The class names are byte copies from the strings in .data plus memsets
 * (the original's `char m_name[0x20] = "..."` initializers, whose literals
 * are in the disassembled .data): the element's clear through a memset
 * returning void * and the tail's through one returning void gave the
 * original's $v0 and $v1. o11 is declared first: global alloc ties o1 and
 * o11 (5 references over 214 insns each) and takes the lower pseudo first,
 * and the original has o11 in $s7, o1 in $fp. The export is an array of one
 * (SdfLoad takes a list and its count, as for the variables and the
 * classes): as an array its initializer starts with a clobber, which keeps
 * the element's memset arguments where the original has them (group D105). */
/* The level's loader: each class's vtable taken from a made object (then
 * deleted), the 51 variables it may set, and the level read. */
int RaceSlots::Load() {
  SdfClassList cls;
  int ok = 0;
  u8 *a =
      (u8 *)m_modules[0]; // the modules made: the race's and the game menu's
  u8 *b = (u8 *)m_modules[1];

  VrmLoad(Mr3VrmFileName(gGameTrack, gGameMode, gGameTwoPlayers));
  func_800200E4();
  RaceLoadSounds();
  Mr3LevelFileName(gGameTrack, gGameMode, gGameTwoPlayers);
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
    o4 = CanimMoveCameraInit((CanimMoveCamera *)__builtin_new(0xA0));
    o5 = new Cobjet;
    {
      CobjetHud *p = (CobjetHud *)__builtin_new(0x64);

      CobjetInit(p);
      COBJET_VTABLE(p) = (VtEntry *)gCobjetHudVtable;
      o6 = p;
    }
    o7 = new CobjetCameraMotion;
    o8 = MotoHumainInit(__builtin_new(0x5D4));
    {
      CobjetVFonts *p = (CobjetVFonts *)__builtin_new(0x5C);

      CobjetInit(p);
      COBJET_VTABLE(p) = (VtEntry *)gCobjetVFontsVtable;
      p->m_colour = 0;
      p->m_text = 0;
      o9 = p;
    }
    {
      Cobjet2dVFonts *p = (Cobjet2dVFonts *)__builtin_new(0x14);

      new (p) CName;
      p->m_vtable = gCobjet2dVFontsVtable;
      p->m_colour = 0;
      p->m_text = 0;
      o10 = p;
    }
    o11 = new CobjetLightMotion;
    {
      SdfClassList t;

      SET_CLASS_ENTRY(t.m_e[0], gCanimVertexClassName, 12, CANIM_VTABLE(o1));
      SET_CLASS_ENTRY(t.m_e[1], gCanimSideClassName, 10, CANIM_VTABLE(o3));
      SET_CLASS_ENTRY(t.m_e[2], gCanimMoveClassName, 10, CANIM_VTABLE(o2));
      SET_CLASS_ENTRY(t.m_e[3], gCanimMoveCameraClassName, 16,
                      CANIM_VTABLE(o4));
      SET_CLASS_ENTRY(t.m_e[4], gCobjetClassName, 7, COBJET_VTABLE(o5));
      SET_CLASS_ENTRY(t.m_e[5], gCobjetHudClassName, 10, COBJET_VTABLE(o6));
      SET_CLASS_ENTRY(t.m_e[6], gCobjetCameraMotionClassName, 19,
                      COBJET_VTABLE(o7));
      SET_CLASS_ENTRY(t.m_e[7], gCobjetMotoHumainClassName, 17,
                      COBJET_VTABLE(o8));
      SET_CLASS_ENTRY(t.m_e[8], gCobjetVFontsClassName, 13, COBJET_VTABLE(o9));
      SET_CLASS_ENTRY(t.m_e[9], gCobjet2dVFontsClassName, 15, o10->m_vtable);
      SET_CLASS_ENTRY(t.m_e[10], gCobjetLightMotionClassName, 18,
                      COBJET_VTABLE(o11));
      cls = t;
    }
    delete o1;
    delete o3;
    delete o2;
    delete o4;
    delete o5;
    delete o6;
    delete o7;
    delete o8;
    delete o9;
    // through its own vtable, at 8 (its base's, not modelled: cobjet.h)
    if (o10) {
      VtEntry *vt = (VtEntry *)o10->m_vtable;

      ((void (*)(void *, int))vt[1].m_func)((char *)o10 + vt[1].m_delta, 3);
    }
    delete o11;
  }
  {
    void *vars[51] = {
        a + 0x74,    a + 0x78,      a + 0x70,         a + 0x7C,
        a + 0x80,    a + 0xC6C,     a + 0xC70,        a + 0x6C,
        a + 0x3E0,   a + 0x3E4,     a + 0x3E8,        &D_800C5E0C,
        &gSkidMarks, &gSceneSounds, &gVrmTableHashes, a + 0x378,
        a + 0x458,   a + 0x45C,     a + 0x84,         &gRacePanel,
        &gHudUnits,  &D_800CBDB8,   &gHudLayouts,     &gRaceGap,
        &gTrickMsg,  a + 0xC64,     a + 0x498,        a + 0xC60,
        a + 0x3EC,   a + 0x37C,     a + 0x3F4,        a + 0x390,
        a + 0x388,   a + 0x38C,     a + 0x398,        a + 0x460,
        a + 0x464,   a + 0x494,     a + 0x484,        b + 0x78,
        b + 0x7C,    b + 0xA0,      b + 0x70,         b + 0x144,
        a + 0xB0,    a + 0xB4,      a + 0x2FC,        &gMr3BufferSizes,
        &gTrackVis,  a + 0x3B8,     a + 0xAC,
    };
    void **pv = vars;
    SdfExport p[1] = {{(u8 **)(a + 0x47C), (int *)(a + 0x480)}};

    if (!(gTimerNowWord & 0x40000000)) {
      RECT r;

      r.x = 0;
      r.y = 0;
      r.w = 0x200;
      r.h = 0x200;
      ClearImage(&r, 0, 0, 0);
    }
    if ((m_level = SdfLoad(&gLevelFileName, pv, 0x33, cls.m_e, 0xB, p, 1)) !=
        0) {
      ok = 1;
    }
  }
  VrmTableFill();
  return ok;
}

/* The free memory shown: gTrackMemBudgets through an 8-byte alias (the index
 * scaled before the table's address), the margin 16 in a local, t scaled in a
 * statement of its own (it then takes $v0, and _stacksize loads after it is
 * added) and the vtable's function returning an int. */
extern u8 D_800C5FF4s[8] __asm__("gTrackMemBudgets");
int RaceSlots::Start() {
  TrackMemBudget *e = &((TrackMemBudget *)D_800C5FF4s)[gGameTrack];
  CModuleMr3 *g = (CModuleMr3 *)m_modules[0];
  int n, s;
  int m = 16;

  e->m_38 = gDisplayTable.GetDisplay(*(int *)m_args[0])->m_screens.m_layout;
  n = HeapLargestFree() - m;
  s = g->m_world->m_blockCount << 2;
  if (e->m_38) {
    s = g->m_world->m_blockCount << 3;
  }
  {
    int t = TrackMemSize(e);
    t = t * 281 / 256;
    printf(gMemUsedFormat,
           (u32)(_ramsize - m - n + t + s + _stacksize + 0x3FF) >> 10);
  }
  n -= s;
  Show28(e, n, g, &gWorldViews, 0);
  gRndSplitLength = 80;
  if (e->m_38) {
    Show28(e, n, g, &gWorldView1, 1);
    gRndSplitLength = 190;
  }
  n = HeapLargestFree() - m;
  gDisplay->AllocPackets((n / 2) & ~3);
  return 1;
}

int RaceSlots::Stop() {
  MusicStop(0);
  free((void *)m_level);
  SfxUnloadRace();
  return 1;
}

int RaceSlots::End() {
  Display *d;

  ((WorldView *)&gWorldViews)->WorldView::Free();
  ((WorldView *)&gWorldView1)->WorldView::Free();
  TrackRecordsDraw(0);
  VrmFree();
  d = gDisplay;
  d->FreePackets();
  return 1;
}

/* A save's settings copied out. */
int RaceSettingsRestore(DemoHeader *s) {
  int r = 0;

  if (s) {
    gGameLaps = s->m_laps;
    gGameTrack = s->m_track;
    gGameBike = s->m_bike;
    gGameMode = s->m_mode;
    gGameTwoPlayers = s->m_twoPlayers;
    r = 1;
    gGameDifficulty = s->m_difficulty;
    gGameAiSkill = s->m_aiSkill;
    gGameP1BikeSmall = (s8)s->m_seats.m_seat[0].m_colour;
    gGameSeatBikes = s->m_seats.m_seat[0].m_bike;
    *(ReplayDemoSeats *)&gGameSeatsSmall = s->m_seats;
    *(ReplayDemoWords *)&gGameEntryOrderSmall = s->m_2C;
  }
  return r;
}

/* A demo set up for k: the settings reset, then three of chunk_24's items. */
int DemoStart(int k) {
  gGameTrack = k;
  gGameDemo = 2;
  gGameLaps = 1;
  gGameBike = 0;
  gGameMode = 7;
  gGameTwoPlayers = 0;
  gGameDifficulty = 0;
  gGameAiSkill = 0;
  gGameP1BikeSmall = 0;
  gGameSeatBikes = 0;
  gRaceArgs = 0;
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 1, -1, 8, &gRaceSlots, 0x10,
                   0x12, 0);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x10, 2, &gRaceArgs,
                   7);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x12, 1, &gRaceArgs,
                   0);
  return 1;
}

extern int gSettingsGameMode_arr[] __asm__(
    "gSettingsGameMode"); // the state by player (GameSettings' m_0C)
extern int gGameChamps[]; // the championships' progress, 20 bytes each

extern int gSettingsGameModes[2] __asm__("gSettingsGameMode");
/* The race's settings taken from the cards' block, then the card set up
 * by the state. The seven stores and the state's load go through volatile:
 * the original's load of the state stays below the stores (as a load that
 * may alias them), while the index's shift and the table's address float
 * among them. Two volatile references never pass each other in the
 * schedulers; GCC's alias analysis gives the plain forms different symbols
 * as bases, so they don't conflict. The index is added first, so its shift
 * is expanded before the table's address: sched2 then keeps the two in that
 * order, the shift after gGameDifficulty's store and the address after
 * gGameP1BikeSmall's (the stores that free their registers). */
int RaceSettingsFromMenu(void) {
  GameSettings *t = (GameSettings *)&gGameSettingsSmall;
  int a = t->m_difficulty;
  int b = t->m_bike[0];
  int c = t->m_bike[1];
  int d = t->m_champTeam;
  int k = t->m_twoPlayers;

  *(volatile int *)&gGameDemo = 0;
  *(volatile int *)&gGameRetries = 0;
  *(volatile int *)&gGameDifficulty = a;
  *(volatile int *)&gGameP1BikeSmall = b;
  *(volatile int *)&gGameP2Bike_la = c;
  *(volatile int *)&gGameSeatBikes = d;
  *(volatile int *)&gGameTwoPlayers = k;
  gGameMode = *(volatile int *)((k << 2) + (char *)gSettingsGameModes);
  gGameAiSkill = 0;
  if (gGameMode == 4) {
    ((GameState *)&gGameStateSmall)->SeriesStart();
  } else if (gGameMode == 8) {
    int n = t->m_curChamp;

    do {
      ((GameState *)&gGameStateSmall)->ChampChoose(n, gGameChamps[n * 5]);
    } while (0);
  } else if (k == 1) {
    ((GameState *)&gGameStateSmall)->ClearPoints();
    ((GameState *)&gGameStateSmall)->ClearWins();
  }
  ((GameState *)&gGameStateSmall)->ClearPlaces();
  return 1;
}

void RaceStartFromMenu(void) {
  if (RaceSettingsFromMenu()) {
    RaceStart();
  }
}

/* The state from a key. */
void GameModeForTrack(int k, int f) {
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
    gGameMode = 7;
    break;
  case 11:
  case 12:
    if (f) {
      gSettingsTrialTrack = k;
    }
    gGameMode = 2;
    break;
  case 13:
    gGameMode = 0;
    break;
  case 14:
  case 15:
    if (f) {
      gSettingsTrafficTrack = k;
    }
    gGameMode = 1;
    break;
  case 16:
  case 17:
    if (f) {
      gSettingsDragsterTrack = k;
    }
    gGameMode = 3;
    break;
  }
}

int RaceChooseTrack(void) {
  GameSettings *t = (GameSettings *)&gGameSettingsSmall;
  int ok = 1;

  if (gGameMode == 8) {
    Championship *l = ChampionshipCurrent();
    ChampProgress *c = ChampProgressCurrent();
    ChampStage *e = &l->m_stages[c->m_stage];

    if (gGameBonus == -1) {
      gGameTrack = e->m_tracks[c->m_race];
      gGameBike = l->m_stages[c->m_stage].m_bike;
      gGameP1BikeSmall = gGameSeatBikes;
      gGameAiSkill = e->m_settings[gGameDifficulty][c->m_race];
    } else {
      switch (gGameBonus) {
      case 2:
        gGameTrack = 16;
        break;
      case 5:
        gGameTrack = 13;
        break;
      case 6:
        gGameTrack = 14;
        break;
      case 7:
        gGameTrack = 11;
        break;
      case 8:
        gGameTrack = 17;
        break;
      case 9:
        gGameTrack = 15;
        break;
      case 10:
        gGameTrack = 12;
        break;
      }
      GameModeForTrack(gGameTrack, 0);
      gGameP1BikeSmall = 0;
      gGameSeatBikes = 0;
      gGameBike = 0;
      gGameAiSkill = 0;
    }
    gGameLaps = gTrackList->m_tracks[gGameTrack].m_laps;
  } else if (gGameMode == 4) {
    SeriesRace *k = &gSeriesTable->m_races[gGameSeriesEntry];

    gGameTrack = k->m_track;
    gGameBike = k->m_bike;
    gGameSeatBikes = gGameP1BikeSmall = k->m_p1Bike;
    gGameLaps = k->m_laps;
    gGameAiCount = k->m_aiCount;
    gGameAiSkill = k->m_aiSkill[gGameDifficulty];
  } else {
    int n, i;
    int *p, *q;

    ((GameState *)&gGameStateSmall)->ClearPlaces();
    if (gGameTwoPlayers == ok) {
      GameModeForTrack(t->m_curTrack[1], 1);
    }
    if (!gGameMode) {
      gGameTrack = 13;
      gGameP1BikeSmall = 0;
    } else if (gGameMode == 2) {
      gGameP1BikeSmall = 0;
      gGameTrack = t->m_curTrack[3];
    } else if (gGameMode == ok) {
      gGameP1BikeSmall = 0;
      gGameTrack = t->m_curTrack[4];
    } else if (gGameMode == 3) {
      gGameP1BikeSmall = 0;
      gGameTrack = t->m_curTrack[2];
    } else {
      gGameTrack =
          *(int *)((u8 *)&gSettingsCurTrack_la + (gGameTwoPlayers << 2));
    }
    i = 0;
    if (gGameTrack == 0 || gGameTrack == 2 || gGameTrack == 3 ||
        gGameTrack == 4 || gGameTrack == 5 || gGameTrack == 11 ||
        gGameTrack == 12 || gGameTrack == 13) {
      i = 1;
    }
    gGameBike = t->m_category[gGameTwoPlayers][i];
    if (gGameMode == 9) {
      gGameLaps = 1;
    } else {
      gGameLaps = gTrackList->m_tracks[gGameTrack].m_laps;
    }
    n = 1;
    p = &gGameSeatBike2_la;
    q = &gGameP2Bike_la;
    do {
      *p-- = *q--;
    } while (--n >= 0);
  }
  {
    int c = gGameLaps;
    int r;

    if (c > 0) {
      r = 8;
      if (c < 9) {
        r = c;
      }
    } else {
      r = 1;
    }
    gGameLaps = r;
  }
  if ((u32)(gGameTrack - 11) < 7 && gGameBike == 1) {
    gGameBike = 0;
  }
  if (ok) {
    gBikeSuffix_far = (int)(gGameBike == 1 ? gBikeSuffixB : gEmptySuffix);
  }
  return 1;
}

// The word after its jump table
extern "C" const int D_800B7544 __attribute__((section(".rodata"))) = 0;

int RaceStart(void) {
  int r = RaceChooseTrack();

  if (r) {
    r = RacePostModules();
  }
  return r;
}

int gMr3BufferSizes = 0;
char gLevelFileFormat[] = "Data\\Final\\%s%s%s_P%c.sdf";
char gLevelSuffix2[] = "2";
char gEmptySuffix[4] = "";
char gCanimVertexClassName[] = "CanimVertex";
char gCanimSideClassName[] = "CanimSide";
char gCanimMoveClassName[] = "CanimMove";
char gCanimMoveCameraClassName[] = "CanimMoveCamera";
char gCobjetClassName[] = "Cobjet";
char gCobjetHudClassName[] = "CobjetHud";
char gCobjetCameraMotionClassName[] = "CobjetCameraMotion";
char gCobjetMotoHumainClassName[] = "CobjetMotoHumain";
char gCobjetVFontsClassName[] = "CobjetVFonts";
char gCobjet2dVFontsClassName[] = "Cobjet2dVFonts";
char gCobjetLightMotionClassName[] = "CobjetLightMotion";
// clang-format off
TrackMemBudget gTrackMemBudgets[18] = {
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {424, 1, 800, 800}, {186, 1, 400, 400}, {0, 0, 0, 0}, {23, 1, 70, 70}, {104312, 1, 90036, 99984}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1462, 1, 462, 480}, {268, 1, 145, 122}, {0, 0, 0, 0}, {238, 1, 63, 70}, {70744, 1, 85096, 64096}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1400, 1, 800, 800}, {1200, 1, 400, 400}, {0, 0, 0, 0}, {186, 1, 80, 80}, {85000, 1, 95000, 95000}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1164, 1, 800, 800}, {364, 1, 400, 400}, {0, 0, 0, 0}, {46, 1, 80, 80}, {84940, 1, 95000, 95000}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1544, 1, 1141, 1234}, {274, 1, 183, 438}, {0, 0, 0, 0}, {256, 1, 63, 92}, {67808, 1, 71276, 78328}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {996, 1, 292, 669}, {876, 1, 282, 461}, {0, 0, 0, 0}, {293, 1, 84, 143}, {71800, 1, 90036, 90036}, 1},
    {{0xC0, 0x26, 0x00, 0x00, 0xC0, 0x26, 0xC0, 0x26}, {1754, 0, 1141, 447}, {274, 0, 183, 84}, {0, 0, 0, 0}, {331, 0, 63, 54}, {67808, 0, 71276, 47320}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1500, 1, 654, 584}, {850, 1, 26, 25}, {0, 0, 0, 0}, {262, 1, 61, 33}, {95000, 1, 81872, 79028}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1473, 1, 812, 1026}, {359, 1, 150, 178}, {0, 0, 0, 0}, {136, 1, 57, 61}, {61428, 1, 94228, 94328}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1462, 1, 1141, 1234}, {242, 1, 183, 178}, {0, 0, 0, 0}, {126, 1, 63, 70}, {55796, 1, 71276, 66436}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1756, 1, 1253, 1234}, {505, 1, 183, 142}, {0, 0, 0, 0}, {100, 1, 63, 70}, {77164, 1, 71276, 59320}, 1},
    {{0xC0, 0x26, 0x00, 0x00, 0xC0, 0x26, 0xC0, 0x26}, {594, 0, 340, 378}, {1262, 0, 827, 916}, {0, 0, 0, 0}, {200, 1, 110, 100}, {94800, 1, 129368, 100000}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1000, 1, 861, 820}, {863, 1, 827, 650}, {0, 0, 0, 0}, {200, 1, 120, 120}, {90500, 1, 129368, 100000}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {3746, 1, 750, 750}, {770, 1, 568, 462}, {0, 0, 0, 0}, {601, 1, 156, 111}, {74196, 1, 85000, 85000}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {976, 1, 354, 354}, {110, 1, 52, 52}, {0, 0, 0, 0}, {117, 1, 32, 32}, {62060, 1, 73536, 73536}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1800, 1, 800, 800}, {244, 1, 400, 400}, {0, 0, 0, 0}, {262, 1, 70, 70}, {70000, 1, 85000, 85000}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1650, 1, 736, 1000}, {0, 1, 133, 168}, {0, 0, 0, 0}, {441, 1, 130, 248}, {53000, 1, 51308, 41608}, 1},
    {{0xC0, 0x26, 0x4C, 0x26, 0xC0, 0x26, 0xC0, 0x26}, {1650, 1, 736, 983}, {180, 1, 133, 166}, {0, 0, 0, 0}, {290, 1, 130, 167}, {60000, 1, 51308, 41608}, 1},
};
// clang-format on
char gMemUsedFormat[] = "Mem. Used: %d ko\n";
char gBikeSuffixB[] = "b";

// The race's seats from the mode. The 1 is a local (one) set before
// RaceTrackKind and stored by the first switch's case 0, so the compare with 1
// takes its saved register. The colours' loop has a counter of its own (j):
// with i's pseudo the three pointers' registers were the other way round. The
// original loads gGameBike again in each pass of that loop, as if the byte
// store could alias it; read through a volatile (a workaround, the source's
// form not found: GCC hoists the product otherwise).
int RacePostModules(void) {
  int n1, n2, n3;
  int i, m;
  int one;

  one = 1;
  ((GameState *)&gGameStateSmall)->Nop();
  gRaceArgsKind = RaceTrackKind(gGameTrack);
  n1 = 0;
  n3 = 0;
  gRaceArgsLaps = gGameLaps;
  n2 = 0;
  switch (gGameTwoPlayers) {
  case 0:
    n1 = one;
    break;
  case 1:
    n1 = 2;
    break;
  }
  switch (gGameMode) {
  case 5:
    gRaceArgsLaps = 1;
    n1 = 1;
    if (gGameTwoPlayers == n1) {
      gRaceArgsMode = 2;
      n2 = 1;
    } else {
      gRaceArgsMode = n1;
    }
    break;
  case 6:
    gRaceArgsMode = 0x100;
    n1 = 1;
    n2 = 1;
    break;
  case 9:
    gRaceArgsMode = 2;
    n1 = 1;
    n2 = 1;
    break;
  case 1:
    if (gGameTwoPlayers == 1) {
      gRaceArgsMode = 0x80;
    } else {
      gRaceArgsMode = 0x40;
      n3 = 1;
    }
    break;
  case 3:
  case 7:
    if (gGameTwoPlayers == 1) {
      gRaceArgsMode = 0x80;
      break;
    }
  case 8:
    gRaceArgsMode = 0x40;
    n3 = 4;
    break;
  case 4:
    if (gGameTwoPlayers == 1) {
      gRaceArgsMode = 0x80;
    } else {
      n3 = gGameAiCount;
      gRaceArgsMode = 0x40;
    }
    break;
  case 2:
    if (gGameTwoPlayers == 1) {
      gRaceArgsMode = 8;
    } else {
      gRaceArgsMode = 4;
    }
    break;
  case 0:
    if (gGameTwoPlayers == 1) {
      gRaceArgsMode = 0x20;
    } else {
      gRaceArgsMode = 0x10;
    }
    break;
  default:
    gRaceArgsMode = 0;
    break;
  }
  gGameAiCount = n3;
  i = 0;
  {
    int k1 = n1 - 1, k3 = n3 - 1, k2 = n2 - 1;

    for (; k1 >= 0; k1--) {
      do {
        gGameSeats[i++].m_kind = 1;
      } while (0);
    }
    for (; k2 >= 0; k2--) {
      gGameSeats[i++].m_kind = 3;
    }
    for (; k3 >= 0; k3--) {
      gGameSeats[i++].m_kind = 2;
    }
  }
  for (; i < 5; i++) {
    gGameSeats[i].m_kind = 0;
  }
  m = 8;
  if ((u32)(gRaceArgsKind - 3) < 2 || gRaceArgsKind == 6) {
    m = 1;
  }

  {
    int j = 0;

    do {
      gGameSeats[j].m_colour =
          ((u8(*)[4])gGameP1Bike_u8)[j][0] + m * *(volatile int *)&gGameBike;
      j++;
    } while (j < n1);
  }
  gRaceArgs = 0;
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 1, -1, 8, &gRaceSlots, 16, 18,
                   0);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 16, 2, &gRaceArgs,
                   7);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 18, 1, &gRaceArgs,
                   0);
  return 1;
}

int CModuleMr3::RaceQuitToMenu(CModuleGameMenu *b) {
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, this);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, b);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 1, -1, 8, 0);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 2, -1, 2, 0x11, 2, &gRaceArgs,
                   7);
  gGameShowRecords = 0;
  return 1;
}

int CModuleMr3::RaceNext(CModuleGameMenu *b) {
  int r;

  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, this);
  ModuleRunnerPost((ModuleMsg *)&gModuleRunnerS, 0, -1, 1, b);
  r = ::RaceStart();
  gGameShowRecords = 1;
  return r;
}

/* "Data\\Final\\", a name from the table, ".bs". */
char *TrackPictureFileName(int k) {
  char *b = &gTextBuf;
  char *n = (&gTrackShortNames)[k];

  memcpy(&gTextBuf, "Data\\Final\\", 12);
  strcat(b, n);
  strcat(b, ".bs");
  return b;
}

extern "C" {
extern char gRecordTimeFormat[], gRecordShortFormat[], gRecordNoTimeText[],
    gRecordNoShortText[];
}

// The records' formats, named: TrackRecordsDraw reads two of them twice, and
// the data has each once (the file's literals aren't merged)
char gRecordTimeFormat[] = "%02d:%02d:%02d";
char gRecordShortFormat[] = "       %02d";
char gRecordNoTimeText[] = "--:--:--";
char gRecordNoShortText[] = "       --";

// The text's colour, set if it changed
static inline void Colour29(int c) {
  if (gFontColour != c) {
    gFontColour = c;
    FontSetColour();
  }
}

/* The course's records shown: the five best times with their names, and
 * the best lap's unless the course has none; or, with a, nothing. */
void TrackRecordsDraw(int a) {
  if (gGameShowRecords && !a) {
    char *name = TrackPictureFileName(gGameTrack);
    Font *font = (Font *)gVrmTable[49];
    Display *d = gDisplay;
    TrackRecords *b;
    int i;
    char buf[0x38];

    if (!font) {
      font = (Font *)gVrmTable[19];
    }
    d->Flip();
    ShowPicture(0, name);
    d->BeginFrame();
    if (gGameMode == 4) {
      b = &((TrackRecords *)&gGameRecords)[gGameTrack];
    } else {
      b = &((TrackRecords *)&gGameRecordsB)[gGameTrack];
    }
    gFontFlags = 0;
    if (gFontMode != 8 || gFontGrey) {
      gFontMode = 8;
      gFontGrey = 0;
      FontSetColour();
    }
    gDisplay->SelectScreen(0);
    for (i = 0; i < 5; i++) {
      int t;

      Colour29(0xFFFF);
      char *n;

      // The do keeps CSE from sharing i * 12 with the time's address, so each
      // gets a pointer of its own, and puts the name's pointer below i in
      // allocation order
      do {
        n = b->m_a.m_best[i].m_name;
      } while (0);
      font->DrawText(n, 0x1E, i * 10 + 0x5B);
      Colour29(0xFFFFFF);
      t = b->m_a.m_best[i].m_value;
      if (t != -1) {
        if (gGameTrack != 13) {
          int m, s, c;

          TimeSplit(t, &m, &s, &c);
          sprintf(buf, gRecordTimeFormat, m, s, c);
        } else {
          sprintf(buf, gRecordShortFormat, t);
        }
        if (!i) {
          Colour29(0xFF);
        }
      } else if (gGameTrack != 13) {
        sprintf(buf, gRecordNoTimeText);
      } else {
        sprintf(buf, gRecordNoShortText);
      }
      font->DrawText(buf, 0x46, i * 10 + 0x5B);
    }
    if (gGameTrack != 13 && gGameTrack != 11 && gGameTrack != 12) {
      Colour29(0xFFFF);
      font->DrawText(b->m_a.m_one.m_name, 0x1E, 0xAA);
      if (b->m_a.m_one.m_value != -1) {
        int m, s, c;

        TimeSplit(b->m_a.m_one.m_value, &m, &s, &c);
        sprintf(buf, gRecordTimeFormat, m, s, c);
      } else {
        sprintf(buf, gRecordNoTimeText);
      }
      Colour29(0xFFFFFF);
      font->DrawText(buf, 0x46, 0xAA);
    }
    d->EndFrame();
    d->Entry7();
    d->Flip();
    d->BeginFrame();
    d->EndFrame();
    d->Entry7();
    d->Flip();
  } else {
    ShowPicture(1, 0);
  }
}

/* The race's slots owner constructed once (the file's static initializer): its
 * base's vtable, its fields, its own vtable. */
void RaceSlotsStaticInit(void) {
  if (++gRaceSlotsUsers == 1) {
    ModuleSlotsOwner *g = (ModuleSlotsOwner *)&gRaceSlots;

    g->m_vtable = (VtEntry *)&gModuleSlotsOwnerVtable;
    gRaceSlots = 0;
    D_800CB2DC = 0;
    D_800CB2E0 = 0;
    D_800CB2E4 = 0;
    g->m_vtable = (VtEntry *)&gRaceSlotsVtable;
  }
}

// The scale's start: its size times 281/256, doubled
static inline int Base29(TrackMemBudget *o) {
  return o->m_28[o->m_38] * 281 / 256 * 2;
}

// A kind's third weight times 31 (an inline of its own: the original reads it
// through a copy of the column's address)
static inline int W18_29(TrackMemBudget *o, int k) { return o->m_18[k] * 31; }

// Its length: the kind's weighted sum (doubled past the first kind), plus the
// start
static inline int Len29(TrackMemBudget *o) {
  int k = o->m_38;
  int t =
      (o->m_08[k] * 15 + W18_29(o, k)) * 4 + o->m_10[k] * 72 + o->m_20[k] * 146;
  int b = Base29(o);

  return (k ? t * 2 : t) + b;
}

/* x placed on the scale, in steps of y. */
int TrackMemScale(TrackMemBudget *o, int x, int y, int z) {
  int b = Base29(o);

  x -= b;
  return x / z * y / ((Len29(o) - b) / z + 1);
}

int TrackMemSize(TrackMemBudget *o) { return Len29(o); }

int ModuleSlotsOwner::End() { return 1; }

int ModuleSlotsOwner::Stop() { return 1; }

int ModuleSlotsOwner::Start() { return 1; }

int ModuleSlotsOwner::Load() { return 1; }

void CobjetVFontsDelete(CobjetVFonts *o, int f) {
  COBJET_VTABLE(o) = (VtEntry *)gCobjetVFontsVtable;
  CobjetDelete(o, f);
}

void CobjetHudDelete(CobjetHud *o, int f) { CobjetDelete(o, f); }

void Cobjet2dVFontsDelete(Cobjet2dVFonts *o, int f) {
  o->m_vtable = &gCNamedVtable;
  o->m_flags &= ~0x7FF;
  CNameDtor29(o, f);
}

void CNamedDelete(Cobjet2dVFonts *o, int f) {
  o->m_vtable = &gCNamedVtable;
  o->m_flags &= ~0x7FF;
  CNameDtor29(o, f);
}

/* The file's vtables, its last data (0x800C6488): the race's slots owner's
 * (gRaceSlots: the modules runner calls entry 1 before it adds the race's
 * modules, the level loaded; 2 once they're added; 3 before they're removed; 4
 * after) and its base's (each returns 1), the class table's texts' and HUD
 * objects' (chunk_28 makes them) and the base of Cobjet2dVFonts'. chunk_28's
 * classes' vtables end this file: 28 and 29 are one file. */
extern "C" {
// clang-format off
VtEntry gRaceSlotsVtable_def[5] __asm__("_vt.9RaceSlots") = {
    VT_NONE, VT_FUNC(&RaceSlots::Load), VT_FUNC(&RaceSlots::Start), VT_FUNC(&RaceSlots::Stop), VT_FUNC(&RaceSlots::End),
};
VtEntry gModuleSlotsOwnerVtable_def[5] __asm__("_vt.16ModuleSlotsOwner") = {
    VT_NONE, VT_FUNC(&ModuleSlotsOwner::Load), VT_FUNC(&ModuleSlotsOwner::Start), VT_FUNC(&ModuleSlotsOwner::Stop), VT_FUNC(&ModuleSlotsOwner::End),
};
VtEntry gCobjetVFontsVtable_def[2] __asm__("_vt.12CobjetVFonts") = {VT_NONE, VT_FUNC(CobjetVFontsDelete)};
VtEntry gCobjetHudVtable_def[2] __asm__("_vt.9CobjetHud") = {VT_NONE, VT_FUNC(CobjetHudDelete)};
VtEntry gCobjet2dVFontsVtable_def[2] __asm__("_vt.14Cobjet2dVFonts") = {VT_NONE, VT_FUNC(Cobjet2dVFontsDelete)};
VtEntry gCNamedVtable_def[2] __asm__("gCNamedVtable") = {VT_NONE, VT_FUNC(CNamedDelete)};
// clang-format on
}

/* The file's .sbss (0x800CB1C0-0x800CB2F0; docs/data_map.md, ".bss"), under
 * names of their own so the order is theirs: Mr3LevelFileName's buffer, four
 * words, then RaceSlotsStaticInit's (the file's static initializer) users count
 * and the 0x18-byte object it builds, on 8 (the names of its other words are
 * second names). */
extern "C" {
char gLevelFileName_def[0x100] asm("gLevelFileName");
int gRaceArgs_def asm("gRaceArgs");
int gRaceArgsMode_def asm("gRaceArgsMode");
int gRaceArgsLaps_def asm("gRaceArgsLaps");
int gRaceArgsKind_def asm("gRaceArgsKind");
int gRaceSlotsUsers_def asm("gRaceSlotsUsers");
int gRaceSlots_def[6] asm("gRaceSlots");
}
__asm__(".globl D_800CB2DC, D_800CB2E0, D_800CB2E4");
SECOND_NAME("D_800CB2DC", "gRaceSlots + 4");
SECOND_NAME("D_800CB2E0", "gRaceSlots + 8");
SECOND_NAME("D_800CB2E4", "gRaceSlots + 0xC");
