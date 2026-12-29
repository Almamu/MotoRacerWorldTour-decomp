#include "common.h"
#include "langimg/anim.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/controls.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/loading.h"
#include "langimg/motor.h"
#include "langimg/mr3.h"
#include "langimg/picture.h"
#include "langimg/race.h"
#include "langimg/racehud.h"
#include "langimg/racepanel.h"
#include "langimg/replay.h"
#include "langimg/rumble.h"
#include "langimg/scenesound.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"
#include "langimg/skidmark.h"
#include "langimg/timer.h"
#include "langimg/track.h"
#include "langimg/vecmath.h"
#include "langimg/vtable.h"
#include "match.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses: the race
 * module's start-up, chunk_37's tail and chunk_38's head (docs/source_files.md;
 * docs/matching/issue-38-langimg-chunk37.md,
 * docs/matching/issue-39-langimg-chunk38.md). */

/* A header's colours nothing reads, the start of this file's .data (0x800C6AB8)
 */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};

extern "C" {

extern int gMr3MotoXItem[];                // "n_motoX"
extern int gPicAspects;                    // a table of ints, declared small
extern int gRaceFont0[];                   // the fonts
extern int gRaceFont0_s asm("gRaceFont0"); // the same, small to cc1: one la
extern int gDbTexts;

// mr3.h's (chunk_29 defines it as an int)
extern Mr3BufferSizes *gMr3BufferSizes;
// The players' cameras' heights and distances by view kind
// (Camera::m_viewKind), tables picked by the track's kind and the split screen
// (Mr3SetupRace)
// Their tables by discipline (cross: motocross and supercross; speed: speed
// and dragster; free: freestyle), 2P: two players with split mode 0
extern int gCamCrossDist[], gCamCrossHeights[], gCamSpeedDist[],
    gCamSpeedHeights[], gCamFreeDist[], gCamFreeHeights[], gCamTrialDist[],
    gCamTrialHeights[], gCamCross2PDist[], gCamSpeed2PDist[], gCamFree2PDist[],
    gCamFree2PHeights[], gCamTrial2PDist[], gCamTrial2PHeights[];
int Mr3SetupRace(CModuleMr3 *o, Mr3RaceArgs *c);
}

extern "C" {
// An 11-byte name ("n_curmotoX", gMr3CurMotoXItem, copied as a block): only
// this file copies it so
struct Name38 {
  s8 m_00[11]; // only written, never read
};
// An entry's bike, a CobjetMotoHumain (race.h's m_bike is the bikes' common
// base)
#define BIKE38(e) ((CobjetMotoHumain *)(e)->m_bike)
extern Name38 gMr3CurMotoXItem_38 asm("gMr3CurMotoXItem"); // "n_curmotoX"
void SfxBikeSetup(int i, struct RaceEntry *b);
int Mr3Start(CModuleMr3 *o, Mr3RaceArgs *c);
extern int gMr3SetupStaticUsers;
// mr3.h's Mr3Static, declared as a word: in .sbss, reached through $gp
extern int D_800CB3D0;

void Mr3SetupStaticFini(void);
void Mr3SetupStaticInit(void);
}

static inline void VecCopyL38(Vector3 *d, Vector3 *s) {
  int x = s->vx;
  int y = s->vy;
  int z = s->vz;

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// The run's bike k, or 0
static inline RaceEntry *Bike38At(Race *r, int k) {
  RaceEntry *b = 0;

  if (k >= 0) {
    b = &r->m_entries[k];
  }
  return b;
}

int func_80044D0C__ret(CModuleMr3 *o,
                       Mr3RaceArgs *c) __asm__("CModuleKeepStart");

// Starts a race: the module's tables, the replay, the bikes and their places,
// the ghost, the background colour. What matched it: the background colour
// stored into both drawing environments as direct fields, a loop counter of its
// own in every loop, the loops over the bikes through a pointer set once before
// each, the tables declared small so each address is one `la`, the bikes'
// loop's first bike read before `n = 0; i = 0;`, the off loop's offset written
// `n * 0x330`, two do-whiles that weigh registers in global alloc (around the
// m_1E39 block and the ghost's CobjetListSet), and the name loop's `m = 0` set
// inside `if (x)`. Set before the test, the beqz's delay slot is filled from
// before it (fill_simple_delay_slots), which leaves a (use) marker for `m`'s
// $a1; reorg's liveness then counts $a1 live after the TrackHasGates loop,

void RaceLoadSounds(void) {
  SfxLoadRace(RaceTrackKind(gGameTrack), gGameBike, gGameTrack);
}

// The race's length: the lap's points times the laps (one fewer when the run
// from the grid is lap 0)
static inline void Laps37(Race *r) {
  int n = r->m_laps;

  if (r->m_mode != 2 && r->m_settings->m_gridLap) {
    n--;
  }
  r->m_length *= n;
}

// The race started: the sprites' flags by mode, the laps to run, the bikes
// numbered
int Mr3RaceInit(CModuleMr3 *o) {
  int r0 = 0;
  int i;
  Race *run; // the run once more: the original's copy of it for the laps
  int j, k;
  Race *r;

  o->m_race->m_kind = 1;
  o->m_steps->m_idx = 0;
  if (o->m_race->m_mode & 0xA8) {
    o->m_steps->m_idx = 7;
  }
  RecordTableClear((RecordTable *)&D_800D5E70);
  Mr3SetVar(o, "BonusTrack", &gRaceVarBonusTrack, -1);
  if (gGameDemo == 2) {
    o->m_replaying = 1;
  } else {
    if (gGameMode != 8 || !ChampProgressCurrent()->m_race) {
      GameStateClearPlaces((GameState *)&gGameStateSmall);
    }
    Mr3StoreEntryOrder(o);
    r0 = 1;
  }
  o->m_race->m_settings->m_trackName = Mr3TrackName(o, gGameTrack);
  for (i = 1; i >= 0; i--) {
    for (j = 0; j < 9; j++) {
      HudLayout *e = HudLayoutFind(gHudLayouts, o->m_race->m_mode, j, i);

      if (e) {
        if (gSettingsSplitMode == 1 && o->m_race->m_mode == 8) {
          int f = e->m_shownU;

          f &= ~4;
          f &= ~8;
          f &= ~0x10;
          f &= ~1;
          f &= ~2;
          e->m_shown = f;
          e->m_shown0Word = (short)f;
        }
        if (o->m_race->m_laps == 1 || (o->m_race->m_mode & 2)) {
          int f = e->m_shownU;

          f &= ~0x80;
          f &= ~0x100;
          e->m_shown = f;
          e->m_shown0Word = (short)f;
        }
        if (gGameMode == 2) {
          int f = e->m_shownU;

          f &= ~1;
          f &= ~2;
          e->m_shown = f;
          e->m_shown0Word = (short)f;
        }
        HudLayoutInherit(e);
      }
    }
  }
  if (gGameTrack == 2 && o->m_race->m_mode == 2) {
    o->m_race->m_settings->m_gridLap = 0;
  }
  o->m_race->m_length = 0;
  r = o->m_race;
  if (r->m_sections.m_count > 0) {
    TrackSection *h =
        TrackSectionAt(&r->m_sections, r->m_sections.m_gates[0].m_sec);
    TrackSection *e = h;

    do {
      o->m_race->m_length += e->m_pointCountH;
      e = e->m_next;
    } while (e != h);
    r = run = o->m_race;
    Laps37(r);
    r = o->m_race;
  }
  {
    RaceEntry *b;

    k = 4;
    b = &r->m_entries[4];
    for (; k >= 0; k--, b--) {
      b->m_playerIndex = k;
    }
  }
  return r0;
}

// The race display's layout (groups D3b, D10). The two non-split arms' z and x
// stores (vz = 0, vx = innerW / 2) after their if/else, once, so the 0x54 arm
// keeps its m_3B0 store last and jumps to the shared z, and the 0x64 arm and
// the plain one end in the same y store, which jump2 cross-jumps; the plain arm
// stores its text height before its y and pad. gVrmTable[22] read as a table's
// first entry: its address is computed, split into %hi and %lo, and the %hi
// gets a register of its own as in the original. The fonts through their small
// alias: cc1 doesn't split a small symbol's address, so it stays one la, which
// sched2 places after the m_3DC reload (split, the %hi and the load tied and
// the load went later). The first font's entry through a pointer to it (int *f
// = ...), so the table's address is the one the loops reuse. Each title id's
// arm makes its own call (cross-jumped into one jal). One counter for both
// loops, set to 2 for the second just after the m_3CC.vx call (the original's
// in its delay slot).
void Mr3PlacesLayout(CModuleMr3 *o) {
  int i, s;
  Screen *t = ScreenListGet(
      &DisplayTableGetDisplay(&gDisplayTable, o->m_display)->m_screens,
      o->m_hudScreen[0]);
  u8 *g = (u8 *)gVrmTable[22];

  o->m_signX = 0x800000;
  if (gGameMode == 4 || gGameMode == 2 || !gGameMode) {
    o->m_signY = 0x30;
  } else {
    o->m_signY = 0x20;
  }
  for (i = 2; i >= 0; i--) {
    (&gPicAspects)[i] = (o->m_pics[i].m_w << 12) / -o->m_pics[i].m_h;
  }
  if (o->m_race->m_mode == 2) {
    o->m_picTo.pad = t->m_innerH >> 1;
    o->m_picTo.vy = t->m_innerH >> 2;
    o->m_picFrom.pad = 4;
    o->m_picFrom.vy = t->m_innerH >> 1;
    o->m_picTo.vx = 0;
    o->m_picFrom.vz = 0;
    o->m_picFrom.vx = 0;
    o->m_picTo.vz = (o->m_picTo.pad << 13) / 3 >> 12;
  } else {
    if (o->m_race->m_mode & 0xA8) {
      if (gSettingsSplitMode == 1) {
        if (!gGameMode) {
          o->m_crouchY = 0x64;
        } else {
          o->m_crouchY = 0x54;
        }
        o->m_picTo.pad = t->m_innerH >> 1;
        o->m_picTo.vy = t->m_innerH >> 2;
        o->m_picFrom.pad = 4;
        o->m_picFrom.vy = t->m_innerH >> 1;
      } else {
        o->m_crouchY = 0x54;
        o->m_picTo.pad = ((t->m_innerH * 3) << 12 >> 14) - 8;
        o->m_picTo.vy = 8;
        o->m_picFrom.pad = 2;
        o->m_picFrom.vy = t->m_innerH >> 1;
        o->m_signY = 0x800000;
        o->m_signX = (g[4] - g[0]) >> 1;
      }
    } else {
      o->m_crouchY = 0x49;
      o->m_picTo.pad = t->m_innerH >> 1;
      o->m_picTo.vy = 0;
      o->m_picFrom.pad = 4;
      o->m_picFrom.vy = t->m_innerH >> 1;
    }
    o->m_picFrom.vz = 0;
    o->m_picFrom.vx = t->m_innerW >> 1;
  }
  o->m_picFont1 = 2;
  o->m_picFont2 = 2;
  s = (int)Mr3Text(o, 0x37);
  {
    int *f = &(&gRaceFont0_s)[o->m_picFont1];

    o->m_picLinesFrom.vx = -FontTextWidth((Font *)*f, (char *)s);
  }
  i = 2;
  o->m_picLinesFrom.vy = o->m_picLinesTo.vy =
      o->m_picTo.vy + o->m_picTo.pad + 2;
  o->m_picLinesTo.pad = o->m_picTo.vy;
  o->m_picLinesFrom.pad = -(*(u8 *)(&gRaceFont0_s)[o->m_picFont2] * 2);
  for (; i >= 0; i--) {
    o->m_pics[i].m_font1 = (void *)(&gRaceFont0_s)[o->m_picFont1];
    o->m_pics[i].m_font2 = (void *)(&gRaceFont0_s)[o->m_picFont2];
    o->m_pics[i].m_line1 = (char *)s;
    o->m_pics[i].m_line2Dx = 0;
    if (i >= 3) {
      o->m_pics[i].m_line2 = Mr3Text(o, 0x36);
    } else if (i >= 2) {
      o->m_pics[i].m_line2 = Mr3Text(o, 0x35);
    } else if (i > 0) {
      o->m_pics[i].m_line2 = Mr3Text(o, 0x34);
    } else {
      o->m_pics[i].m_line2 = Mr3Text(o, 0x33);
    }
  }
}

void Mr3SetupRaceEnd(CModuleMr3 *o) {}

// The first of the race's two sizes, read through an inline so that the call's
// stack arguments are loaded after it
static inline int Width37(CModuleMr3 *o) {
  return ((int *)o->m_replaySizes)[0];
}

// The race set up. The chunk's -fmove-all-movables keeps the loop's 4 in $s7 as
// the original; the tables stored in every arm, the last too, so that
// cross-jumping merges the stores alone.
int Mr3SetupRace(CModuleMr3 *o, Mr3RaceArgs *c) {
  int i, f;

  o->m_race->m_mode = c->m_mode;
  o->m_race->m_trackKind = c->m_kind;
  o->m_race->m_laps = c->m_laps;
  for (i = 0; i < 2; i++) {
    o->m_cameras[i] = CameraInit((Camera *)operator new(0x194));
  }
  for (i = 0; i < 3; i++) {
    o->m_hudCameras[i] = CameraInit((Camera *)operator new(0x194));
  }
  f = 0;
  if (o->m_race->m_mode & 0xA8) {
    f = !gSettingsSplitMode;
  }
  if (o->m_race->m_settings->m_discipline == 5) {
    if (f) {
      gCamViewDistances = gCamTrial2PDist;
      gCamViewHeights = gCamTrial2PHeights;
    } else {
      gCamViewDistances = gCamTrialDist;
      gCamViewHeights = gCamTrialHeights;
    }
  } else if (o->m_race->m_settings->m_discipline == 6) {
    if (f) {
      gCamViewDistances = gCamFree2PDist;
      gCamViewHeights = gCamFree2PHeights;
    } else {
      gCamViewDistances = gCamFreeDist;
      gCamViewHeights = gCamFreeHeights;
    }
  } else if ((u32)(o->m_race->m_trackKind - 5) < 2) {
    if (f) {
      gCamViewDistances = gCamSpeed2PDist;
      gCamViewHeights = gCamSpeedHeights;
    } else {
      gCamViewDistances = gCamSpeedDist;
      gCamViewHeights = gCamSpeedHeights;
    }
  } else {
    if (f) {
      gCamViewDistances = gCamCross2PDist;
      gCamViewHeights = gCamCrossHeights;
    } else {
      gCamViewDistances = gCamCrossDist;
      gCamViewHeights = gCamCrossHeights;
    }
  }
  for (i = 0; i < 2; i++) {
    Camera *p = o->m_cameras[i];

    CameraSetMotion(p, o->m_race->m_settings->m_camMotion, gCamViewHeights,
                    gCamViewDistances, 4);
    o->m_focal = o->m_race->m_settings->m_focal;
    o->m_454 = o->m_race->m_settings->m_558;
    o->m_camPitch[i] = p->m_pitch;
    o->m_camYaw[i] = p->m_yaw;
    o->m_camDistance[i] = -p->m_offset.vz;
  }
  Mr3SetupRaceEnd(o);
  o->m_world->m_visA = (WorldCell **)new u8[0x12C];
  o->m_world->m_visB = (WorldCell **)new u8[0xAF0];
  o->m_world->m_visC = (WorldCell **)new u8[0x14];
  if (!(o->m_race->m_mode & 0xA8)) {
    SkidMarksAlloc(gSkidMarks, (SkidNode *)o->m_buffer,
                   gMr3BufferSizes->m_skidMarks << 3);
  }
  if (o->m_race->m_mode & 0x54) {
    ReplayInputAlloc(
        o->m_replayInput, 0x3000, Width37(o), ((int *)o->m_replaySizes)[1] << 1,
        (int)((u8 *)o->m_buffer + (gMr3BufferSizes->m_skidMarks << 3)),
        gMr3BufferSizes->m_replay << 3);
  }
  SfxSetTwoPlayers((o->m_race->m_mode & 0xA8) != 0);
  return 1;
}

int Mr3Setup(CModuleMr3 *o) {
  CModuleKeepCreate(o);
  gTexts = (Texts *)gDbTexts;
  return 1;
}
int Mr3Start(CModuleMr3 *o, Mr3RaceArgs *c) {
  int r = 1;
  int n;
  Race *run;

  gRace = (CModuleMr3 *)gModuleAdding;
  if (gGameDemo == 2) {
    if (o->m_demo && RaceSettingsRestore(o->m_demo) &&
        Mr3ReplayRestore(o, o->m_demo)) {
      o->m_replayInput->m_recorded = o->m_demo->m_frames;
      o->m_replaying = r;
    }
    c->m_mode = o->m_demo->m_raceMode;
    c->m_kind = RaceTrackKind(gGameTrack);
    c->m_laps = gGameLaps;
  }
  gGameRaceFlags = 0;
  gGameRaceFinished = 0;
  gCobjetAnims = o->m_anims;
  gFarScaledObjects = o->m_objects;
  gModels = o->m_models;
  D_800CBE90 = o->m_7C;
  o->m_startCount = 0;
  D_800CBE94 = o->m_80;
  func_80044D0C__ret(o, c);
  o->m_race->m_laps = c->m_laps;
  {
    VtEntry *v = (VtEntry *)&o->m_vtable[25];

    r = ((int (*)(void *, Mr3RaceArgs *))v->m_func)((char *)o + v->m_delta, c);
  }
  o->m_keptView = -1;
  if (((Cobjet **)o->m_chars)[2]) {
    MATRIX *src = ((Cobjet **)o->m_chars)[2]->m_matp;
    int k;

    for (k = 2; k >= 0; k--) {
      Vector3 v;
      int x, y, z;

      o->m_hudCameras[k]->m_matrix = *src;
      o->m_hudCameras[k]->m_matrix.t[0] = o->m_hudCameras[k]->m_matrix.t[1] =
          o->m_hudCameras[k]->m_matrix.t[2] = 0;
      x = src->t[0];
      y = src->t[1];
      z = src->t[2];
      v.vx = x;
      v.vy = y;
      v.vz = z;
      VecCopyL38(&o->m_hudCameras[k]->m_pos, &v);
    }
  }
  o->m_race->m_1E39 = 0;
  o->m_race->m_record = 0;
  run = o->m_race;
  if (!(run->m_mode & 0xA8)) {
    do {
      if (run->m_mode & 0x103) {
        run->m_record = (RecordTable *)&D_800D5E70; // gGameState.m_15D8
      } else {
        if (gGameMode == 4) {
          run->m_record = &((TrackRecords *)&gGameRecords)[gGameTrack].m_a;
        } else {
          run->m_record = &((TrackRecords *)&gGameRecordsB)[gGameTrack].m_a;
        }
        o->m_race->m_1E39 = 2;
      }
      run = o->m_race;
    } while (0);
  }
  if (!run->m_record || gGameDemo) {
    run->m_1E39 = 0;
  }
  o->m_replaying = 0;
  if (o->m_race->m_mode & 0x102) {
    ReplayPathAlloc((ReplayPath *)&gReplayPathPlayedSmall);
    ReplayPathClearWritten(&gReplayPathPlayedSmall);
    ReplayPathAlloc((ReplayPath *)&gReplayPathRecordedSmall);
    ReplayPathClear((ReplayPath *)&gReplayPathRecordedSmall);
  }
  RaceSetupSeats(o->m_race, c);
  if (!TrackHasGates(o->m_track)) {
    int k = 0;
    RaceEntry *b = o->m_race->m_entries;

    for (; k < 5; k++, b++) {
      if ((b->m_flags & 0x7E) == 0x44) {
        b->m_flags &= ~0x40;
      }
    }
  }
  RaceMakeBikes(o->m_race);
  for (int i = 0; i < 5; i++) {
    Name38 name;
    void *x;
    CobjetMotoHumain *m;

    name = gMr3CurMotoXItem_38;
    name.m_00[9] = '1' + i;
    x = CobjetListFind((CobjetList *)o->m_objects, (const char *)&name, 10);
    if (x) {
      RaceEntry *b;

      // m's 0 set here, not before the test: see the comment above
      m = 0;
      b = Bike38At(o->m_race, i);

      if (b && (((u32)b->m_flags >> 6) & 1)) {
        m = BIKE38(b);
      }
      if (m) {
        CobjetSetMatrix((Cobjet *)x, m->m_matp, 0);
      }
    }
  }
  run = o->m_race;
  {
    RaceEntry *b = run->m_entries;

    for (int i = 0; i < 5; i++, b++) {
      if (((u32)b->m_flags >> 6) & 1) {
        Mr3ResetBike(o, i);
      }
    }
  }
  {
    int i = 0;

    run = o->m_race;
    for (; i < 2; i++) {
      RaceEntry *b = Bike38At(run, run->m_humanEntries[i]);

      if (b) {
        CobjetMotoHumain *m = BIKE38(b);

        if ((u32)(run->m_settings->m_discipline - 1) < 3 && gGameTrack != 16 &&
            gGameTrack != 17 && gGameMode != 4) {
          m->m_automatic = (&gSettingsP1Gear)[i] == 0;
        } else {
          m->m_automatic = 1;
        }
        run = o->m_race;
      }
    }
  }
  if (run->m_ghostBike) {
    RaceEntry *b = Bike38At(run, run->m_humanEntries[0]);

    ((CobjetMotoHumain *)run->m_ghostBike)->m_entry = b;
    Mr3SetupBike(o, (CobjetMotoHumain *)o->m_race->m_ghostBike, 2, b->m_grid);
    run = o->m_race;
  }
  {
    int i;
    Motor *motor;
    RaceEntry *b;

    RaceEntry *e = Bike38At(run, run->m_humanEntries[0]);

    n = 0;
    i = 0;
    motor = BIKE38(e)->m_motor;
    b = run->m_entries;
    for (; i < 5; b++, i++) {
      if ((b->m_flags & 0x7E) == 0x44) {
        ((MotoAi *)b->m_bike)->Setup(o, b, n);
        n++;
        BIKE38(b)->m_topSpeed = motor->m_topSpeed;
      }
    }
  }
  if (o->m_race->m_ghostBike) {
    ((MotoAi *)o->m_race->m_ghostBike)
        ->Setup(
            o,
            (RaceEntry *)((CobjetMotoHumain *)o->m_race->m_ghostBike)->m_entry,
            0);
  }
  TrackGroupAi(o->m_track, o);
  o->m_freeSlot = CobjetListFreeSlot((CobjetList *)o->m_objects);
  {
    RaceEntry *b = o->m_race->m_entries;

    for (int i = 0; i < 5; i++, b++) {
      if (b->m_bike) {
        CobjetListSet((CobjetList *)o->m_objects, o->m_freeSlot,
                      (Cobjet *)b->m_bike);
        o->m_freeSlot = CobjetListFreeSlot((CobjetList *)o->m_objects);
      }
    }
  }
  if (o->m_race->m_ghostBike) {
    do {
      CobjetListSet((CobjetList *)o->m_objects, o->m_freeSlot,
                    (Cobjet *)o->m_race->m_ghostBike);
      o->m_freeSlot = CobjetListFreeSlot((CobjetList *)o->m_objects);
    } while (0);
  }
  {
    int i = 0;
    RaceEntry *b = o->m_race->m_entries;

    for (; i < 5; i++, b++) {
      if (((u32)b->m_flags >> 6) & 1) {
        Mr3SetBikeLods(o, i);
      }
    }
  }
  if (o->m_race->m_ghostBike) {
    Mr3SetObjectLods(o, (Cobjet *)o->m_race->m_ghostBike);
  }
  {
    int i = 0;
    RaceEntry *b = o->m_race->m_entries;

    for (; i < 5; i++, b++) {
      SfxBikeSetup(i, b);
    }
  }
  Mr3InitShadows(o);
  {
    int i = 0;
    int n = 0;
    RaceEntry *b = o->m_race->m_entries;

    for (; i < 5; i++, b++) {
      if ((b->m_flags & 0x7E) == 0x42) {
        b->m_controls = (BikeControls *)((u8 *)o->m_controls + n * 0x330);
        n++;
      }
    }
  }
  for (int i = 1; i >= 0; i--) {
    o->m_playerEntry[i] = -1;
  }
  Mr3RaceInit(o);
  o->m_restart = 1;
  {
    Display *h = gDisplay;
    u8 *col = h->m_bg;

    col[0] = o->m_race->m_settings->m_bgColour[0];
    col[1] = o->m_race->m_settings->m_bgColour[1];
    col[2] = o->m_race->m_settings->m_bgColour[2];
    h->m_draw[0].r0 = col[0];
    h->m_draw[0].g0 = col[1];
    h->m_draw[0].b0 = col[2];
    h->m_draw[1].r0 = col[0];
    h->m_draw[1].g0 = col[1];
    h->m_draw[1].b0 = col[2];
  }
  {
    RaceEntry *b = o->m_race->m_entries;

    for (int i = 0; i < 5; i++, b++) {
      RaceEntrySetCockpit(b, o);
    }
  }
  Mr3CountEntries(o);
  if (o->m_map) {
    TrackMapInit(o->m_map, 20, 150);
  }
  gRace = 0;
  ((void (*)(CModuleMr3 *))RaceApplyOptions)(o);
  SceneSoundResolve();
  return r;
}

void Mr3SetupStaticFini(void) {
  if (--gMr3SetupStaticUsers == 0) {
    func_8008788C((Mr3Static *)&D_800CB3D0, 2);
  }
}

void Mr3SetupStaticInit(void) {
  if (++gMr3SetupStaticUsers == 1) {
    func_8008784C((Mr3Static *)&D_800CB3D0);
  }
}

/* chunk_38's name, the last of this file's .data (0x800C6AD4): its 11 bytes
 * copied as a block */
char gMr3CurMotoXItem[11] = "n_curmotoX";

/* The file's .sbss (0x800CB3C8-0x800CB410; docs/data_map.md, ".bss"), under
 * names of their own so the order is theirs: Mr3SetupStaticInit's users count,
 * the object it constructs (0x30 bytes, on 8), the two scales Mr3PlacesLayout
 * writes (Mr3ShowPlace, the file before's, reads them), then 8 bytes nothing
 * reads. */
extern "C" {
int gMr3SetupStaticUsers_def asm("gMr3SetupStaticUsers");
int D_800CB3D0_def[0xC] asm(
    "D_800CB3D0"); // Mr3Static's one instance (#162): nothing reads it
int D_800CB400_def[2] asm("gPicAspects");
int D_800CB408_def[2] asm("D_800CB408");
}
