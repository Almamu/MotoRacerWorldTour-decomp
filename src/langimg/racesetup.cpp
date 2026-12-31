#include "common.h"
#include "langimg/anim.h"
#include "langimg/bike.h"
#include "langimg/bikesound.h"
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
#include "langimg/vecmath.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses: the race
 * module's start-up, chunk_37's tail and chunk_38's head (docs/source_files.md;
 * docs/matching/issue-38-langimg-chunk37.md,
 * docs/matching/issue-39-langimg-chunk38.md). */

/* A header's colours nothing reads, the start of this file's .data (0x800C6AB8)
 */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};

extern int gDbTexts;

// mr3.h's (chunk_29 defines it as an int)
extern Mr3BufferSizes *gMr3BufferSizes;
// The players' cameras' heights and distances by view kind
// (Camera::m_viewKind), tables picked by the track's kind and the split screen
// (CModuleMr3::SetupRace)
// Their tables by discipline (cross: motocross and supercross; speed: speed
// and dragster; free: freestyle), 2P: two players with split mode 0
extern int gCamCrossDist[], gCamCrossHeights[], gCamSpeedDist[],
    gCamSpeedHeights[], gCamFreeDist[], gCamFreeHeights[], gCamTrialDist[],
    gCamTrialHeights[], gCamCross2PDist[], gCamSpeed2PDist[], gCamFree2PDist[],
    gCamFree2PHeights[], gCamTrial2PDist[], gCamTrial2PHeights[];

// Starts a race: the module's tables, the replay, the bikes and their places,
// the ghost, the background colour. What matched it: the background colour
// stored into both drawing environments as direct fields, a loop counter of its
// own in every loop, the loops over the bikes through a pointer set once before
// each, the tables declared small so each address is one `la`, the bikes'
// loop's first bike read before `n = 0; i = 0;`, the off loop's offset written
// `n * 0x330`, two do-whiles that weigh registers in global alloc (around the
// m_1E39 block and the ghost's CobjetList::Set), and the name loop's `m = 0`
// set inside `if (x)`. Set before the test, the beqz's delay slot is filled
// from before it (fill_simple_delay_slots), which leaves a (use) marker for
// `m`'s $a1; reorg's liveness then counts $a1 live after the Track::HasGates
// loop,

/* A guest: Race's (race.cpp, another object), the head of the race's
 * set-up object, where the original has it. */
void Race::LoadSounds() {
  Sfx::LoadRace(Race::TrackKind(gGameState.m_track), gGameState.m_bike,
                gGameState.m_track);
}

// The race's length: the lap's points times the laps (one fewer when the run
// from the grid is lap 0)
inline void Race::LengthFromLaps() {
  int laps = m_laps;

  if (m_mode != Race::MODE_TRAINING_SHADOW && m_settings->m_gridLap) {
    laps--;
  }
  m_length *= laps;
}

// The race started: the sprites' flags by mode, the laps to run, the bikes
// numbered
int CModuleMr3::RaceInit() {
  int recorded = 0; // not a demo: the entries' order kept
  int i;
  Race *run; // the run once more: the original's copy of it for the laps
  int j, k;
  Race *race;

  m_race->m_kind = Race::STATE_INTRO;
  m_steps->m_idx = 0;
  if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
    m_steps->m_idx = 7; // the intro's last sequence alone
  }
  gGameState.m_soloRecords.Clear();
  SetVar("BonusTrack", &gGameState.m_raceVarBonusTrack, -1);
  if (gGameState.m_demo == 2) { // StartDemo's
    m_replaying = 1;
  } else {
    if (gGameState.m_mode != GameState::MODE_CHAMPIONSHIP ||
        !ChampProgress::Current()->m_race) {
      gGameState.ClearPlaces();
    }
    StoreEntryOrder();
    recorded = 1;
  }
  m_race->m_settings->m_trackName = TrackName(gGameState.m_track);
  // each player's layouts' labels (a bit each) hidden by the mode: 0-4 for
  // the two trial players on split screens, 7 and 8 with a lap alone or a
  // shadow, 0 and 1 (the best lap's) in the trial
  for (i = RACE_MAX_PLAYERS - 1; i >= 0; i--) {
    for (j = 0; j < RACE_STATE_COUNT; j++) {
      HudLayout *layout = gHudLayouts->Find(m_race->m_mode, j, i);

      if (layout) {
        if (gGameState.m_settings.m_splitMode == 1 &&
            m_race->m_mode == Race::MODE_TRIAL_2P) {
          int f = layout->m_shownU;

          f &= ~4;
          f &= ~8;
          f &= ~0x10;
          f &= ~1;
          f &= ~2;
          layout->m_shown = f;
          layout->m_shown0Word = (short)f;
        }
        if (m_race->m_laps == 1 ||
            (m_race->m_mode & Race::MODE_TRAINING_SHADOW)) {
          int f = layout->m_shownU;

          f &= ~0x80;
          f &= ~0x100;
          layout->m_shown = f;
          layout->m_shown0Word = (short)f;
        }
        if (gGameState.m_mode == GameState::MODE_TRIAL) {
          int f = layout->m_shownU;

          f &= ~1;
          f &= ~2;
          layout->m_shown = f;
          layout->m_shown0Word = (short)f;
        }
        layout->Inherit();
      }
    }
  }
  // track 2's shadow training starts behind the line
  if (gGameState.m_track == 2 && m_race->m_mode == Race::MODE_TRAINING_SHADOW) {
    m_race->m_settings->m_gridLap = 0;
  }
  m_race->m_length = 0;
  race = m_race;
  if (race->m_sections.m_count > 0) {
    TrackSection *first =
        race->m_sections.SectionAt(race->m_sections.m_gates[0].m_sec);
    TrackSection *section = first;

    do {
      m_race->m_length += section->m_pointCountH;
      section = section->m_next;
    } while (section != first);
    race = run = m_race;
    race->LengthFromLaps();
    race = m_race;
  }
  {
    RaceEntry *b;

    k = RACE_MAX_ENTRIES - 1;
    b = &race->m_entries[RACE_MAX_ENTRIES - 1];
    for (; k >= 0; k--, b--) {
      b->m_playerIndex = k;
    }
  }
  return recorded;
}

// The race display's layout (groups D3b, D10). The two non-split arms' z and x
// stores (vz = 0, vx = innerW / 2) after their if/else, once, so the 0x54 arm
// keeps its m_3B0 store last and jumps to the shared z, and the 0x64 arm and
// the plain one end in the same y store, which jump2 cross-jumps; the plain arm
// stores its text height before its y and pad. Vrm::s_table[22] read as a
// table's first entry: its address is computed, split into %hi and %lo, and the
// %hi gets a register of its own as in the original. The fonts through their
// small alias: cc1 doesn't split a small symbol's address, so it stays one la,
// which sched2 places after the m_3DC reload (split, the %hi and the load tied
// and the load went later). The first font's entry through a pointer to it (int
// *f = ...), so the table's address is the one the loops reuse. Each title id's
// arm makes its own call (cross-jumped into one jal). One counter for both
// loops, set to 2 for the second just after the m_3CC.vx call (the original's
// in its delay slot).
void CModuleMr3::PlacesLayout() {
  int i;
  char *title;
  Screen *screen =
      (&gDisplayTable.GetDisplay(m_display)->m_screens)->Get(m_hudScreen[0]);
  u8 *signImage = (u8 *)Vrm::s_table[22]; // its first bytes: u0, then u1

  m_signX = 0x800000; // centred (as m_signY below)
  if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE ||
      gGameState.m_mode == GameState::MODE_TRIAL ||
      gGameState.m_mode == GameState::MODE_FREESTYLE) {
    m_signY = 0x30;
  } else {
    m_signY = 0x20;
  }
  for (i = 2; i >= 0; i--) { // the first three places' boxes: their aspects
    gRacePicAspects[i] = (m_pics[i].m_w << 12) / -m_pics[i].m_h;
  }
  if (m_race->m_mode == Race::MODE_TRAINING_SHADOW) {
    m_picTo.pad = screen->m_innerH >> 1;
    m_picTo.vy = screen->m_innerH >> 2;
    m_picFrom.pad = 4;
    m_picFrom.vy = screen->m_innerH >> 1;
    m_picTo.vx = 0;
    m_picFrom.vz = 0;
    m_picFrom.vx = 0;
    m_picTo.vz = (m_picTo.pad << 13) / 3 >> 12; // two thirds of its height
  } else {
    if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
      if (gGameState.m_settings.m_splitMode == 1) {
        if (gGameState.m_mode == GameState::MODE_FREESTYLE) {
          m_crouchY = 0x64;
        } else {
          m_crouchY = 0x54;
        }
        m_picTo.pad = screen->m_innerH >> 1;
        m_picTo.vy = screen->m_innerH >> 2;
        m_picFrom.pad = 4;
        m_picFrom.vy = screen->m_innerH >> 1;
      } else {
        m_crouchY = 0x54;
        m_picTo.pad = ((screen->m_innerH * 3) << 12 >> 14) - 8;
        m_picTo.vy = 8;
        m_picFrom.pad = 2;
        m_picFrom.vy = screen->m_innerH >> 1;
        m_signY = 0x800000;
        m_signX = (signImage[4] - signImage[0]) >> 1;
      }
    } else {
      m_crouchY = 0x49;
      m_picTo.pad = screen->m_innerH >> 1;
      m_picTo.vy = 0;
      m_picFrom.pad = 4;
      m_picFrom.vy = screen->m_innerH >> 1;
    }
    m_picFrom.vz = 0;
    m_picFrom.vx = screen->m_innerW >> 1;
  }
  m_picFont1 = 2;
  m_picFont2 = 2;
  title = Text(0x37); // the boxes' title, then the places' (0x33 on)
  {
    Font **font = &gRaceFont0[m_picFont1];

    m_picLinesFrom.vx = -(*font)->TextWidth(title);
  }
  i = 2;
  m_picLinesFrom.vy = m_picLinesTo.vy = m_picTo.vy + m_picTo.pad + 2;
  m_picLinesTo.pad = m_picTo.vy;
  m_picLinesFrom.pad = -(gRaceFont0[m_picFont2]->m_height * 2);
  for (; i >= 0; i--) {
    m_pics[i].m_font1 = gRaceFont0[m_picFont1];
    m_pics[i].m_font2 = gRaceFont0[m_picFont2];
    m_pics[i].m_line1 = title;
    m_pics[i].m_line2Dx = 0;
    if (i >= 3) {
      m_pics[i].m_line2 = Text(0x36);
    } else if (i >= 2) {
      m_pics[i].m_line2 = Text(0x35);
    } else if (i > 0) {
      m_pics[i].m_line2 = Text(0x34);
    } else {
      m_pics[i].m_line2 = Text(0x33);
    }
  }
}

void CModuleMr3::SetupRaceEnd() {}

// The recorder's words, read through an inline so that the call's stack
// arguments are loaded after it
inline u32 *CModuleMr3::ReplayWords() { return m_replayWords->m_words; }

// The race set up. The chunk's -fmove-all-movables keeps the loop's 4 in $s7 as
// the original; the tables stored in every arm, the last too, so that
// cross-jumping merges the stores alone.
int CModuleMr3::SetupRace(Mr3RaceArgs *c) {
  int i, split;

  m_race->m_mode = c->m_mode;
  m_race->m_trackKind = c->m_kind;
  m_race->m_laps = c->m_laps;
  for (i = 0; i < RACE_MAX_PLAYERS; i++) {
    m_cameras[i] = new Camera;
  }
  for (i = 0; i < 3; i++) { // the places' boxes'
    m_hudCameras[i] = new Camera;
  }
  split = 0; // two players' screens one above the other (split mode 0)
  if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
    split = !gGameState.m_settings.m_splitMode;
  }
  if (m_race->m_settings->m_discipline == RaceSettings::DISCIPLINE_TRIAL) {
    if (split) {
      gCameraViewDistances = gCamTrial2PDist;
      gCamViewHeights = gCamTrial2PHeights;
    } else {
      gCameraViewDistances = gCamTrialDist;
      gCamViewHeights = gCamTrialHeights;
    }
  } else if (m_race->m_settings->m_discipline ==
             RaceSettings::DISCIPLINE_FREESTYLE) {
    if (split) {
      gCameraViewDistances = gCamFree2PDist;
      gCamViewHeights = gCamFree2PHeights;
    } else {
      gCameraViewDistances = gCamFreeDist;
      gCamViewHeights = gCamFreeHeights;
    }
  } else if (m_race->m_trackKind == Race::TRACK_SPEED ||
             m_race->m_trackKind == Race::TRACK_DRAGSTER) {
    if (split) {
      gCameraViewDistances = gCamSpeed2PDist;
      gCamViewHeights = gCamSpeedHeights;
    } else {
      gCameraViewDistances = gCamSpeedDist;
      gCamViewHeights = gCamSpeedHeights;
    }
  } else {
    if (split) {
      gCameraViewDistances = gCamCross2PDist;
      gCamViewHeights = gCamCrossHeights;
    } else {
      gCameraViewDistances = gCamCrossDist;
      gCamViewHeights = gCamCrossHeights;
    }
  }
  for (i = 0; i < RACE_MAX_PLAYERS; i++) {
    Camera *camera = m_cameras[i];

    camera->SetMotion(m_race->m_settings->m_camMotion, gCamViewHeights,
                      gCameraViewDistances, 4);
    m_focal = m_race->m_settings->m_focal;
    m_unused454 = m_race->m_settings->m_unused558;
    m_camPitch[i] = camera->m_pitch;
    m_camYaw[i] = camera->m_yaw;
    m_camDistance[i] = -camera->m_offset.vz;
  }
  SetupRaceEnd();
  // the visible cells' lists: 75, 700 and 5 of them
  m_world->m_visA = (WorldCell **)new u8[75 * sizeof(WorldCell *)];
  m_world->m_visB = (WorldCell **)new u8[700 * sizeof(WorldCell *)];
  m_world->m_visC = (WorldCell **)new u8[5 * sizeof(WorldCell *)];
  // the buffer's sizes in 8-byte units (Mr3BufferSizes)
  if (!(m_race->m_mode & Race::MODES_TWO_PLAYERS)) {
    Singleton<SkidMarks>::Get()->Alloc((SkidNode *)m_buffer,
                                       gMr3BufferSizes->m_skidMarks << 3);
  }
  if (m_race->m_mode & Race::MODES_ONE_PLAYER) {
    m_replayInput->Alloc(
        0x3000, ReplayWords(), m_replayWords->m_pairs << 1,
        (BitStreamBlock *)(m_buffer + (gMr3BufferSizes->m_skidMarks << 3)),
        gMr3BufferSizes->m_replay << 3);
  }
  Sfx::SetTwoPlayers((m_race->m_mode & Race::MODES_TWO_PLAYERS) != 0);
  return 1;
}

int CModuleMr3::Create(int *args) {
  CModuleKeep::Create(args);
  gTexts = (Texts *)gDbTexts;
  return 1;
}
int CModuleMr3::Start(int *args) {
  Mr3RaceArgs *c = (Mr3RaceArgs *)args;
  int ok = 1;
  int aiCount;
  Race *run;

  gRace = (CModuleMr3 *)gModuleAdding;
  if (gGameState.m_demo == 2) { // StartDemo's
    if (m_demo && Race::SettingsRestore(m_demo) && ReplayRestore(m_demo)) {
      m_replayInput->m_recorded = m_demo->m_frames;
      m_replaying = ok;
    }
    c->m_mode = m_demo->m_raceMode;
    c->m_kind = Race::TrackKind(gGameState.m_track);
    c->m_laps = gGameState.m_laps;
  }
  gGameState.m_raceFlags = 0;
  gGameState.m_raceFinished = 0;
  gCobjetAnims = m_anims;
  gFarScaledObjects = m_objects;
  gModels = m_models;
  gLevelRoot3 = m_levelRoot3;
  m_startCount = 0;
  gLevelRoot4 = m_levelRoot4;
  CModuleKeep::Start(args);
  m_race->m_laps = c->m_laps;
  ok = SetupRace(c);
  m_keptView = -1;
  // the places' boxes' cameras at the intro's third character
  if (((Cobjet **)m_chars)[2]) {
    Matrix *src = ((Cobjet **)m_chars)[2]->m_matp;
    int k;

    for (k = 2; k >= 0; k--) {
      Vector3 pos;
      int x, y, z;

      m_hudCameras[k]->m_matrix = *src;
      m_hudCameras[k]->m_matrix.t[0] = m_hudCameras[k]->m_matrix.t[1] =
          m_hudCameras[k]->m_matrix.t[2] = 0;
      x = src->t[0];
      y = src->t[1];
      z = src->t[2];
      pos.vx = x;
      pos.vy = y;
      pos.vz = z;
      m_hudCameras[k]->m_pos.Set(pos);
    }
  }
  m_race->m_updateTop5 = Race::TOP5_NONE;
  m_race->m_record = 0;
  run = m_race;
  if (!(run->m_mode & Race::MODES_TWO_PLAYERS)) {
    // A workaround (docs/decomp.md, "Loop-note workarounds"): the record's
    // choice in a do-while (0) for the registers (28 off without)
    do {
      if (run->m_mode & Race::MODES_SOLO) {
        run->m_record = &gGameState.m_soloRecords;
      } else {
        if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
          run->m_record = &gGameState.m_records[gGameState.m_track].m_a;
        } else {
          run->m_record = &gGameState.m_records[gGameState.m_track].m_b;
        }
        m_race->m_updateTop5 = Race::TOP5_TABLE;
      }
      run = m_race;
    } while (0);
  }
  if (!run->m_record || gGameState.m_demo) {
    run->m_updateTop5 = Race::TOP5_NONE;
  }
  m_replaying = 0;
  if (m_race->m_mode & Race::MODES_GHOST) {
    s_ghostReplay.Alloc();
    s_ghostReplay.ClearWritten();
    s_recordingPath.Alloc();
    s_recordingPath.Clear();
  }
  m_race->SetupSeats(c);
  // no AI without the track's gates (m_bits.m_racing cleared)
  if (!m_track->HasGates()) {
    int k = 0;
    RaceEntry *b = m_race->m_entries;

    for (; k < RACE_MAX_ENTRIES; k++, b++) {
      if (b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_AI) {
        b->m_flags &= ~0x40;
      }
    }
  }
  m_race->MakeBikes();
  for (int i = 0; i < RACE_MAX_ENTRIES; i++) {
    char name[] = "n_curmotoX";
    void *object;
    CobjetMotoHumain *m;

    name[9] = '1' + i; // the X
    object = m_objects->Find(name, sizeof(name) - 1);
    if (object) {
      RaceEntry *b;

      // m's 0 set here, not before the test: see the comment above
      m = 0;
      b = m_race->EntryAt(i);

      if (b && (((u32)b->m_flags >> 6) & 1)) {
        m = b->RiderBike();
      }
      if (m) {
        ((Cobjet *)object)->SetMatrix(m->m_matp, 0);
      }
    }
  }
  run = m_race;
  {
    RaceEntry *b = run->m_entries;

    for (int i = 0; i < RACE_MAX_ENTRIES; i++, b++) {
      if (((u32)b->m_flags >> 6) & 1) {
        ResetBike(i);
      }
    }
  }
  {
    int i = 0;

    run = m_race;
    for (; i < RACE_MAX_PLAYERS; i++) {
      RaceEntry *b = run->EntryAt(run->m_humanEntries[i]);

      if (b) {
        CobjetMotoHumain *bike = b->RiderBike();

        // the gears the player's (GearType 0 automatic) but on the dragster's
        // tracks (16, 17) and in the quick arcade
        if (run->m_settings->m_discipline >=
                RaceSettings::DISCIPLINE_MOTOCROSS &&
            run->m_settings->m_discipline <= RaceSettings::DISCIPLINE_SPEED &&
            gGameState.m_track != 16 && gGameState.m_track != 17 &&
            gGameState.m_mode != GameState::MODE_QUICK_ARCADE) {
          bike->m_automatic = gGameState.m_settings.m_gear[i] == 0;
        } else {
          bike->m_automatic = 1;
        }
        run = m_race;
      }
    }
  }
  if (run->m_ghostBike) {
    RaceEntry *b = run->EntryAt(run->m_humanEntries[0]);

    ((CobjetMotoHumain *)run->m_ghostBike)->m_entry = b;
    SetupBike((CobjetMotoHumain *)m_race->m_ghostBike, RaceEntry::KIND_AI,
              b->m_grid);
    run = m_race;
  }
  {
    int i;
    Motor *motor;
    RaceEntry *b;

    RaceEntry *player = run->EntryAt(run->m_humanEntries[0]);

    aiCount = 0;
    i = 0;
    motor = player->RiderBike()->m_motor;
    b = run->m_entries;
    for (; i < RACE_MAX_ENTRIES; b++, i++) {
      if (b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_AI) {
        ((MotoAi *)b->m_bike)->Setup(this, b, aiCount);
        aiCount++;
        b->RiderBike()->m_topSpeed = motor->m_topSpeed;
      }
    }
  }
  if (m_race->m_ghostBike) {
    ((MotoAi *)m_race->m_ghostBike)
        ->Setup(this,
                (RaceEntry *)((CobjetMotoHumain *)m_race->m_ghostBike)->m_entry,
                0);
  }
  m_track->GroupAi(this);
  m_freeSlot = m_objects->FreeSlot();
  {
    RaceEntry *b = m_race->m_entries;

    for (int i = 0; i < RACE_MAX_ENTRIES; i++, b++) {
      if (b->m_bike) {
        m_objects->Set(m_freeSlot, (Cobjet *)b->m_bike);
        m_freeSlot = m_objects->FreeSlot();
      }
    }
  }
  if (m_race->m_ghostBike) {
    // A workaround (docs/decomp.md, "Loop-note workarounds"): the ghost bike's
    // add in a do-while (0) for the registers (84 off without)
    do {
      m_objects->Set(m_freeSlot, (Cobjet *)m_race->m_ghostBike);
      m_freeSlot = m_objects->FreeSlot();
    } while (0);
  }
  {
    int i = 0;
    RaceEntry *b = m_race->m_entries;

    for (; i < RACE_MAX_ENTRIES; i++, b++) {
      if (((u32)b->m_flags >> 6) & 1) {
        SetBikeLods(i);
      }
    }
  }
  if (m_race->m_ghostBike) {
    SetObjectLods((Cobjet *)m_race->m_ghostBike);
  }
  {
    int i = 0;
    RaceEntry *b = m_race->m_entries;

    for (; i < RACE_MAX_ENTRIES; i++, b++) {
      BikeSounds::SetupBike(i, b);
    }
  }
  InitShadows();
  {
    int i = 0;
    int player = 0;
    RaceEntry *b = m_race->m_entries;

    for (; i < RACE_MAX_ENTRIES; i++, b++) {
      if (b->m_bits.m_racing && b->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
        b->m_controls = &m_controls[player];
        player++;
      }
    }
  }
  for (int i = RACE_MAX_PLAYERS - 1; i >= 0; i--) {
    m_playerEntry[i] = -1;
  }
  RaceInit();
  m_restart = 1;
  {
    Display *display = gDisplay;
    u8 *colour = display->m_bg;

    colour[0] = m_race->m_settings->m_bgColour[0];
    colour[1] = m_race->m_settings->m_bgColour[1];
    colour[2] = m_race->m_settings->m_bgColour[2];
    display->m_draw[0].r0 = colour[0];
    display->m_draw[0].g0 = colour[1];
    display->m_draw[0].b0 = colour[2];
    display->m_draw[1].r0 = colour[0];
    display->m_draw[1].g0 = colour[1];
    display->m_draw[1].b0 = colour[2];
  }
  {
    RaceEntry *b = m_race->m_entries;

    for (int i = 0; i < RACE_MAX_ENTRIES; i++, b++) {
      b->SetCockpit(this);
    }
  }
  CountEntries();
  if (m_map) {
    m_map->Init(20, 150); // the map's place on the screen
  }
  gRace = 0;
  ApplyOptions();
  SceneSounds::ResolveNames();
  return ok;
}

/* The file's .sbss (0x800CB3C8-0x800CB410; docs/data_map.md, ".bss"), commons
 * in psylink's order of their names (maspsx_plus.py, "Commons"): gMr3Static's
 * sentry, the object (0x30 bytes, on 8; built by GCC's static initializer),
 * the two scales CModuleMr3::PlacesLayout writes (CModuleMr3::ShowPlace, the
 * file before's, reads them), then 8 bytes nothing reads. */
Mr3Static gMr3Static; // nothing reads it (#162)
int gRacePicAspects[2];
int gRaceSetupSpare[2];
