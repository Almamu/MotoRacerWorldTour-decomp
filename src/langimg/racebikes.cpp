#include "common.h"
#include <libgte.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

// Sized here, ahead of crashbody.h's unsized declaration, so this file treats
// the 8-byte table as small data and reaches it through $gp. crashbody.cpp
// sees only the unsized one, so the two files compile it differently, as the
// original's did (docs/decomp.md).
extern s8 gCrashFallTrack[8];
#include "input.h"
#include "langimg/anim.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/cockpit.h"
#include "langimg/controls.h"
#include "langimg/display.h"
#include "langimg/envmap.h"
#include "langimg/faceanim.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/mesh.h"
#include "langimg/motor.h"
#include "langimg/mr3.h"
#include "langimg/race.h"
#include "langimg/racehud.h"
#include "langimg/replay.h"
#include "langimg/rider.h"
#include "langimg/rumble.h"
#include "langimg/screen.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/traffic.h"
#include "langimg/vecmath.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-39-langimg-chunk38.md). */

// The records tables (0x98 bytes a track), declared small: each addressed as
// one la Reached with lui here and with $gp by the old chunk_39's code (its
// --small-externs), so a second name for the lui: ASPSX reached a symbol with
// lui until it knew its size, and evidently learned this one's between the two
// parts (a definition there? docs/data_map.md). A workaround.
extern int gReplayIntroSkipFlag_lui;
__asm__(".set gReplayIntroSkipFlag_lui, gReplayIntroSkipFlag");
extern int gRaceSeed;

void CModuleMr3::ResetBike(int index) {
  Race *race = m_race;
  RaceEntry *entry = race->EntryAt(index);
  CobjetMotoHumain *rider;

  rider = entry->RiderBike();
  if (entry->m_controls) {
    ((BikeControls *)entry->m_controls)->Clear();
  }
  rider->m_entry = entry;
  SetupBike(rider, entry->Kind(), entry->m_grid);
}

int CModuleMr3::SetupBike(CobjetMotoHumain *rider, int kind, int grid) {
  int done = 0;
  MotorSetup *setup; // the player's setup (GameState::CurrentSetup's)

  if (kind == RaceEntry::KIND_AI) {
    done = 1;
    ((MotoAi *)rider)->UpdateMatrix();
  } else if (kind == RaceEntry::KIND_PLAYER) {
    // The slot through a copy: with grid itself cleared the mode took $a0, not
    // $v1
    int slot = grid;

    if (m_race->m_mode == Race::MODE_TRIAL_2P ||
        m_race->m_mode == Race::MODE_TRIAL ||
        m_race->m_mode == Race::MODE_FREESTYLE_2P ||
        m_race->m_mode == Race::MODE_FREESTYLE ||
        gGameState.m_mode == GameState::MODE_TRAFFIC ||
        gGameState.m_mode == GameState::MODE_DRAGSTER) {
      slot = 0;
    }
    rider->m_motor = &m_motors[slot];
    setup = gGameState.CurrentSetup();
    if (setup) {
      rider->m_motor->m_config.m_setups[MotorConfig::SETUP_PLAYER] = *setup;
      rider->m_motor->m_setup = MotorConfig::SETUP_PLAYER;
      rider->m_motor->m_config.ApplySetup(rider->m_motor->m_setup,
                                          rider->m_motor);
    }
    rider->Reset();
    rider->SetMotor();
    rider->Place();
    done = 1;
  }
  return done;
}

int CModuleMr3::PlaceBike(int index) {
  int ok = 0;
  Race *race = m_race;
  RaceEntry *entry = race->EntryAt(index);
  CobjetMotoHumain *rider;

  rider = entry->RiderBike();
  if (*entry->m_info->m_placeOnTrack) {
    int kind = entry->Kind();

    if (kind == RaceEntry::KIND_AI) {
      ok = 1;
      ((MotoAi *)rider)->UpdateMatrix();
    } else if (kind == RaceEntry::KIND_PLAYER) {
      ok = 1;
      rider->Place();
    }
  }
  return ok;
}

/* A bike's controls for the frame: the pressed and held buttons merged, the
 * steering ones (BUTTON_LEFT, BUTTON_RIGHT) dropped when the stick already
 * points that way, and the bike's mode applied. The frame time is set in two
 * arms by the race's state (m_kind, at 0x1E08) that compile alike:
 * cross-jumping merges them after flow, so the state's load stays, unused, as
 * in the original; the flags are written through the parameter itself but for
 * the brake of the arrived and eliminated modes, and the parameters are copied
 * into locals in the order entry, module, state (all the permuter's). */
void CModuleMr3::RaceEntryControls(MotoState *stateArg, RaceEntry *entryArg) {
  RaceEntry *entry = entryArg;
  CModuleMr3 *module = this;
  MotoState *state = stateArg;
  BikeControls *controls = entry->m_controls;

  stateArg->m_buttons = (short)(controls->m_axisHeld | controls->m_held);
  controls->m_axisHeld = 0;
  if ((stateArg->m_buttons & BikeControls::BUTTON_LEFT) &&
      controls->m_steer >= 0) {
    stateArg->m_buttons &= ~BikeControls::BUTTON_LEFT;
  }
  if ((stateArg->m_buttons & BikeControls::BUTTON_RIGHT) &&
      controls->m_steer <= 0) {
    stateArg->m_buttons &= ~BikeControls::BUTTON_RIGHT;
  }
  if (!(stateArg->m_buttons &
        (BikeControls::BUTTON_LEFT | BikeControls::BUTTON_RIGHT))) {
    controls->m_steer = 0;
  }
  switch (entry->m_flagBytes[1]) {
  case RaceEntry::MODE_UNUSED:
  case RaceEntry::MODE_RUNNING:
    break;
  case RaceEntry::MODE_NOT_STARTED:
    stateArg->m_buttons |= BikeControls::BUTTON_BRAKE;
    break;
  case RaceEntry::MODE_ARRIVED:
  case RaceEntry::MODE_ELIMINATED:
    state->m_buttons = BikeControls::BUTTON_BRAKE;
    controls->m_throttleAxis = 0;
    controls->m_throttle = -0x7F; // the axis' end
    break;
  }
  module->RecordControls(stateArg->m_buttons, controls);
  if (module->m_race->m_kind) {
    (entry->RiderBike())->SetFrameTime(gTimer.m_frameMs);
  } else {
    (entry->RiderBike())->SetFrameTime(gTimer.m_frameMs);
  }
}

int CModuleMr3::RecordControls(int buttons, BikeControls *controls) {
  int i;
  RaceEntry *entry;

  if (!m_replayInput) {
    return 0;
  }
  if (!(m_race->m_mode & Race::MODES_ONE_PLAYER) || m_replaying) {
    return 1;
  }
  i = 0;
  entry = m_race->m_entries;
  do {
    // the player's entry, racing
    if ((entry->m_flags & (RACE_ENTRY_KIND_MASK | RACE_ENTRY_FLAG_RACING)) ==
        (RaceEntry::KIND_PLAYER << RACE_ENTRY_KIND_SHIFT |
         RACE_ENTRY_FLAG_RACING)) {
      m_replayInput->SetControls(buttons, controls);
      break;
    }
    entry++;
  } while (++i < RACE_MAX_ENTRIES);
  return 1;
}

// The record's two halves (its words are copied at their offsets by the caller)
inline void Record::CopyRacerGrid(Record *from) {
  m_racer = from->m_racer;
  m_grid = from->m_grid;
}

int CModuleMr3::ReplayRestore(DemoHeader *header) {
  int restored = 0;

  if (header) {
    *(DemoLapTimes *)m_race->m_endLapTimes = header->m_lapTimes;
    *(ReplayDemoWords *)m_race->m_endTimes = header->m_endTimes;
    {
      Race *run = m_race;

      ((Record *)run->m_bestLap)->m_value = header->m_bestLap.m_value;
      ((Record *)run->m_bestLap)->m_nameWord = header->m_bestLap.m_nameWord;
      ((Record *)run->m_bestLap)->CopyRacerGrid(&header->m_bestLap);
    }
    m_race->m_endClock = header->m_endClock;
    gRaceSeed = header->m_randSeed;
    restored = 1;
  }
  return restored;
}

int CModuleMr3::ReplayRecord() {
  int recorded = 0;
  int i;
  RaceEntry *entry;

  if (!m_replayInput) {
    return 0;
  }
  if (!(m_race->m_mode & Race::MODES_ONE_PLAYER)) {
    return 0;
  }
  if (m_replaying) {
    return 0;
  }
  i = 0;
  entry = m_race->m_entries;
  do {
    int player = RaceEntry::KIND_PLAYER;

    if (entry->Racing() && entry->Kind() == player) {
      int frameMs = gTimer.m_frameMs;

      if (frameMs) {
        m_replayInput->SetParity(entry->RiderBike());
        m_replayInput->SetFrameTime(frameMs);
        recorded = m_replayInput->Record();
      }
      break;
    }
    entry++;
  } while (++i < RACE_MAX_ENTRIES);
  return recorded;
}

int CModuleMr3::ReplayPlay() {
  short frameMs;
  int played = -1;
  int i;
  RaceEntry *entry;

  if (m_replaying) {
    int player = RaceEntry::KIND_PLAYER;

    i = 0;
    entry = m_race->m_entries;
    do {
      if (entry->Racing() && entry->Kind() == player) {
        if (!gReplayIntroSkipFlag_lui &&
            m_replayInput->Play(entry->m_controls, &frameMs)) {
          played = frameMs;
          m_replayInput->Event();
        } else {
          entry->SetMode(RaceEntry::MODE_ARRIVED);
        }
        break;
      }
      entry++;
    } while (++i < RACE_MAX_ENTRIES);
  }
  return played;
}

void CModuleMr3::ReplayCheck() {
  int i;
  RaceEntry *entry;

  if (m_replaying) {
    i = 0;
    entry = m_race->m_entries;
    do {
      int player = RaceEntry::KIND_PLAYER;
      int running = RaceEntry::MODE_RUNNING;

      if (entry->Racing() && entry->Kind() == player) {
        if (!gTimer.m_frameMs) {
          continue;
        }
        m_replayInput->CheckParity(entry->RiderBike());
        // out of sync for more than 40 frames: the replay ends there
        if (gReplayDesyncs > 40 && entry->m_flagBytes[1] == running) {
          gGameState.m_debugBits |= 2; // m_replayDesync
          entry->SetMode(RaceEntry::MODE_ARRIVED);
        }
        break;
      }
      entry++;
    } while (++i < RACE_MAX_ENTRIES);
  }
}

// The bump under a point, from the surface's map: a 64 x 64 map of bytes
// (0x80 level), x and z by 512 units (the point's in 32nds of the world's)
inline int CModuleMr3::BumpAt(CollPos *coll, Vector3 *point) {
  int surface = coll->m_face->m_surface;
  u8 *map =
      m_bumps->m_maps[m_bumps->m_bySurface[surface & COLL_SURFACE_MASK] & 7];

  int height;

  if (!map) {
    height = 0;
  } else {
    int x = (point->vx >> 9) & 0x3F;
    int z = (point->vz >> 3) & 0xFC0; // (vz >> 9 & 0x3F) * 64

    height = (map[z + x] - 0x80) * 4;
  }
  return height;
}

/* A bike's step: the replay's bike set from the recording, a player's
 * bike through its physics, its wheels kept on the track. */
int CModuleMr3::RaceEntryStep(RaceEntry *entry) {
  int player = RaceEntry::KIND_PLAYER;
  // Kind() written out: through the inline the registers differ
  int kind = (int)((u32)entry->m_flags << 26) >> 27;

  if (kind == RaceEntry::KIND_GHOST) {
    Race *race;

    m_race->m_replayFlags &= ~Race::REPLAY_GHOST_PLAYED;
    race = m_race;
    if (entry == race->EntryAt(race->m_ghostEntries[0]) &&
        // the race's state compared with the kind, KIND_GHOST being
        // STATE_RACING's 3
        (race->m_mode & Race::MODES_GHOST) && race->m_kind == kind) {
      if (s_ghostReplay.HasFrames()) {
        race = m_race;
        if (race->m_mode != Race::MODE_TRAINING_SHADOW ||
            race->EntryAt(race->m_humanEntries[0])->m_lap >= 0) {
          Vector3 pos;
          SVector rot;
          Matrix matrix;
          int frameMs = gTimer.m_frameMs;

          if (s_ghostReplay.Play(frameMs, &pos, &rot)) {
            CobjetMotoHumain *rider;
            int speed;

            rot.vz = -rot.vz;
            rider = entry->RiderBike();
            matrix.RotationYXZ(&rot);
            ((Vector3 *)matrix.t)->Set(pos);
            rider->m_angles = rot;
            rider->m_angles.vx = rot.vx;
            rider->m_angles.vy = rot.vy;
            rider->m_angles.vz = -rot.vz;
            rider->m_pos.Set(pos);
            *(Matrix *)rider->m_matp = matrix;
            Vector3 moved = rider->m_pos - rider->m_lastPos;
            speed = moved.Length();
            speed *= SECONDS(1); // per second, over the frame's ms
            speed /= frameMs;
            if (rider->m_forwardSpeed < speed) {
              rider->m_braking = 0;
              rider->m_throttleHeld = 1;
            } else {
              rider->m_braking = 1;
              rider->m_throttleHeld = 0;
            }
            rider->m_forwardSpeed = speed;
            rider->m_moveSpeed = speed;
            rider->m_lastPos.Set(rider->m_pos);
            m_race->m_replayFlags |= Race::REPLAY_GHOST_PLAYED;
          }
        }
      } else {
        entry->SetMode(RaceEntry::MODE_ARRIVED);
      }
    }
  } else if (kind == player) {
    CobjetMotoHumain *rider;

    if (m_race->m_settings->m_discipline == RaceSettings::DISCIPLINE_TRIAL) {
      entry->Respawn();
    }
    rider = entry->RiderBike();
    if (rider) {
      BikeControls *controls;
      int pitch;
      int i, hit;
      Vector3 front, back, frontNormal, rearNormal, at;
      Vector3 *normal;

      RaceEntryControls(rider->m_state, entry);
      rider->FrameStart();
      controls = (BikeControls *)entry->m_controls;
      rider->DriveStep(-controls->m_throttle, controls->m_throttleAxis);
      rider->Gravity();
      rider->Steer(controls->m_steer, controls->m_steerAxis);
      rider->GroundForce();
      rider->AirDrag();
      rider->Springs();
      rider->GroundDrag();
      rider->SteerHeading();
      rider->StepAfterHeading();
      rider->SpinStep();
      rider->VelocityStep();
      rider->Move();
      pitch = controls->m_pitch;
      rider->AirPitch(pitch, controls->m_pitchAxis);
      rider->AccelPitch();
      front = rider->m_frontWheel;
      front >>= 5;
      back = rider->m_rearWheel;
      back >>= 5;
      hit = RaceEntryHitWalls(entry);
      if (rider->m_justPlaced && hit) {
        rider->PlaceColl(gRace->m_coll);
      }
      i = rider->m_frontColl->Move(&front);
      if (i != -1) {
        if (rider->m_justPlaced && i >= 0) {
          rider->PlaceColl(gRace->m_coll);
          front.Set(rider->m_frontWheel);
          front >>= 5;
          rider->m_frontColl->Move(&front);
        } else {
          front.Set(rider->m_frontWheel);
          front.vy = rider->m_frontGroundY;
          front >>= 5;
          if (front.vy < 0) {
            front.vy = 0;
          }
          // straight up, 26 bits of fraction (CollEdge::Direction's)
          frontNormal.vx = 0;
          frontNormal.vy = 1 << 26;
          frontNormal.vz = 0;
        }
      }
      normal = &frontNormal;
      if (rider->m_faceHeight) {
        front.vy = rider->m_frontColl->m_face->Height(&front, normal);
      } else {
        rider->m_frontColl->m_face->PushOut(&front, &front, normal);
      }
      front.vy += BumpAt(rider->m_frontColl, &front);
      i = rider->m_rearColl->Move(&back);
      if (i != -1) {
        if (rider->m_justPlaced && i >= 0) {
          rider->PlaceColl(gRace->m_coll);
          front.Set(rider->m_frontWheel);
          front >>= 5;
          back.Set(rider->m_rearWheel);
          back >>= 5;
          rider->m_frontColl->Move(&front);
          rider->m_rearColl->Move(&back);
        } else {
          back.Set(rider->m_rearWheel);
          back.vy = rider->m_rearGroundY;
          back >>= 5;
          if (back.vy < 0) {
            back.vy = 0;
          }
          rearNormal.vx = 0;
          rearNormal.vy = 1 << 26;
          rearNormal.vz = 0;
        }
      }
      normal = &rearNormal;
      if (rider->m_faceHeight) {
        back.vy = rider->m_rearColl->m_face->Height(&back, normal);
      } else {
        rider->m_rearColl->m_face->PushOut(&back, &back, normal);
      }
      back.vy += BumpAt(rider->m_rearColl, &back);
      at = rider->m_pos;
      i = rider->m_bodyColl->Move(&at);
      if (rider->m_justPlaced && i >= 0) {
        rider->PlaceColl(gRace->m_coll);
        front.Set(rider->m_frontWheel);
        front >>= 5;
        back.Set(rider->m_rearWheel);
        back >>= 5;
        rider->m_frontColl->Move(&front);
        rider->m_rearColl->Move(&back);
        at.Set(rider->m_pos);
        rider->m_bodyColl->Move(&at);
      }
      rider->m_justPlaced = 0;
      rider->GroundContacts(&front, &frontNormal, &back, &rearNormal);
      rider->SuspensionPitch();
      rider->StepBeforePitch();
      rider->PitchStep();
      rider->Landing(pitch, controls->m_pitchAxis);
      rider->LimitStep();
      rider->SurfaceGrip();
      rider->Gearbox();
      rider->PoseParts(entry, 1);
      rider->FrameEnd();
      m_race->m_replayFlags &= ~Race::REPLAY_PATH_RECORDED;
      {
        Race *race = m_race;

        // racing, or over (STATE_OVER to STATE_ENTRY_ARRIVED) and moving
        if (race->m_kind == Race::STATE_RACING ||
            ((unsigned int)(race->m_kind - Race::STATE_OVER) < 4 &&
             rider->m_forwardSpeed > 0)) {
          if ((race->m_mode & Race::MODE_TIME_ATTACK) ||
              (race->m_mode == Race::MODE_TRAINING_SHADOW &&
               entry->m_lap >= 0)) {
            if (!s_recordingPath.HasRoom()) {
              int frameMs = gTimer.m_frameMs;

              s_recordingPath.Record(frameMs, rider->m_pos, rider->m_angles);
              m_race->m_replayFlags |= Race::REPLAY_PATH_RECORDED;
            } else {
              m_race->m_replayFlags |= Race::REPLAY_PATH_FULL;
            }
          }
        }
      }
    }
  }
  (entry->RiderBike())->KeepGround();
  return 1;
}

int CModuleMr3::RaceEntryHitWalls(RaceEntry *entry) {
  CobjetMotoHumain *rider = entry->RiderBike();
  Vector3 front, back, aheadNormal, behindNormal, aheadPos, behindPos;
  int hit = 0;

  front = rider->m_frontWheel;
  front >>= 5;
  back = rider->m_rearWheel;
  back >>= 5;
  if (rider->m_aheadColl && rider->m_behindColl) {
    int again = 0;
    Vector3 *frontRef;

    {
      int i, j;

    top:
      frontRef = &front;
      aheadPos.Set(*frontRef);
      i = rider->m_aheadColl->Move(&aheadPos);
      if (i >= 0) {
        rider->m_aheadColl->m_face->m_edgeParts[i].Direction(&aheadNormal, 26);
      }
      behindPos.Set(back);
      j = rider->m_behindColl->Move(&behindPos);
      if (j >= 0) {
        rider->m_behindColl->m_face->m_edgeParts[j].Direction(&behindNormal,
                                                              26);
      }
      if (i < 0 && j < 0) {
        goto out;
      }
      hit = 1;
      if (rider->m_justPlaced) {
        goto out;
      }
      {
        int bounced = rider->HitWall(i >= 0, j >= 0, aheadNormal, behindNormal,
                                     aheadPos, behindPos, 0x333);

        if (entry->m_crashStart || !bounced || again) {
          goto out;
        }
      }
      again = 1;
      frontRef->Set(rider->m_frontWheel);
      *frontRef >>= 5;
      back.Set(rider->m_rearWheel);
      back >>= 5;
      goto top;
    }
  }
out:
  return hit;
}

// The configuration of index i
inline PadHandlers *PadHandlers::Config(int i) { return gPadConfigs[i]; }

void CModuleMr3::ApplyOptions() {
  Rumble::s_enabled[0] =
      ((GameState *)gGameStatePtr)->m_settings.m_padVibration[0];
  if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[0] != -1) {
    PadDigitalHandlers *d = &gMr3PadHandlers[0].m_digital;

    *d = PadHandlers::Config(
             ((GameState *)gGameStatePtr)->m_settings.m_padLayouts[0])
             ->m_digital;
  }
  if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[2] != -1) {
    PadAnalogHandlers *d = &gMr3PadHandlers[0].m_analog;

    *d = PadHandlers::Config(
             ((GameState *)gGameStatePtr)->m_settings.m_padLayouts[2])
             ->m_analog;
  }
  if (((GameState *)gGameStatePtr)->m_twoPlayers) {
    Rumble::s_enabled[1] =
        ((GameState *)gGameStatePtr)->m_settings.m_padVibration[1];
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[1] != -1) {
      PadDigitalHandlers *d = &gMr3PadHandlers[1].m_digital;

      *d = PadHandlers::Config(
               ((GameState *)gGameStatePtr)->m_settings.m_padLayouts[1])
               ->m_digital;
    }
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[3] != -1) {
      PadAnalogHandlers *d = &gMr3PadHandlers[1].m_analog;

      *d = PadHandlers::Config(
               ((GameState *)gGameStatePtr)->m_settings.m_padLayouts[3])
               ->m_analog;
    }
    Input::SetPortCount(2);
  } else {
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[1] != -1) {
      memset(&gMr3PadHandlers[1].m_digital, 0, sizeof(PadDigitalHandlers));
    }
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[3] != -1) {
      memset(&gMr3PadHandlers[1].m_analog, 0, sizeof(PadAnalogHandlers));
    }
    Input::SetPortCount(1);
  }
}

BikeControls::BikeControls() { Clear(); }

void BikeControls::Clear() {
  int i;

  m_steerButtons = 1;
  m_steerAxis = 0;
  m_throttleAxis = 0;
  m_pitchAxis = 0;
  m_rearView = 0;
  m_held = 0;
  m_axisHeld = 0;
  m_steer = 0;
  m_throttle = 0;
  m_unused06 = 0;
  m_pitch = 0;
  m_seqDone = -1;
  m_horn = 0;
  m_lastHorn = 0;
  m_newest = 0;
  m_count = 0;
  for (i = 0; i < BIKE_CONTROLS_KEY_RING_SIZE; i++) {
    m_keys[i].m_key = 0;
    m_keys[i].m_pressed = 0;
    m_keys[i].m_releaseTime = 0;
  }
  for (i = 0; i < BIKE_COMBO_TABLE_COMBO_COUNT; i++) {
    m_combos[i].m_entered = 0;
    m_combos[i].m_lastTime = -1;
    m_combos[i].m_lastPress = -1;
    m_combos[i].m_lastRelease = -1;
  }
  m_comboOutOfOrder = 0;
  m_axisEvent.held = 0;
  NewFrame();
}

/* This file's .data (0x800C6AE0): the colours, the picks' tables of the old
 * chunk_39's functions and the picks by index (read through the declarations
 * above) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
int gPadPort0[1] = {0};
int gPadPort1[1] = {1};
// The eight pad configurations (input.h's InputHandler tables), by the
// settings' pad layout: gPadConfigs points at them; each starts with its port's
// word
PadHandlers gPadConfig0 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::View, PadHandlers::Throttle,
      PadHandlers::Brake, PadHandlers::RearView, PadHandlers::GearDown,
      PadHandlers::Horn, PadHandlers::GearUp, PadHandlers::Boost,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{0,
      0,
      0,
      0,
      PadHandlers::GearDown,
      PadHandlers::Throttle,
      PadHandlers::Brake,
      PadHandlers::GearUp,
      PadHandlers::View,
      PadHandlers::Horn,
      PadHandlers::RearView,
      PadHandlers::Boost,
      PadHandlers::Start,
      PadHandlers::NoAction,
      PadHandlers::Horn,
      0,
      PadHandlers::SteerAxis,
      PadHandlers::PitchAxis,
      0,
      0,
      PadHandlers::Frame}}};
PadHandlers gPadConfig1 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::GearDown, PadHandlers::Throttle,
      PadHandlers::Brake, PadHandlers::GearUp, PadHandlers::View,
      PadHandlers::Horn, PadHandlers::RearView, PadHandlers::Boost,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{0,
      0,
      0,
      0,
      PadHandlers::View,
      0,
      0,
      PadHandlers::RearView,
      PadHandlers::GearDown,
      PadHandlers::Horn,
      PadHandlers::GearUp,
      PadHandlers::Boost,
      PadHandlers::Start,
      PadHandlers::NoAction,
      0,
      0,
      PadHandlers::SteerAxis,
      PadHandlers::PitchAxis,
      0,
      PadHandlers::ThrottleAxis,
      PadHandlers::Frame}}};
PadHandlers gPadConfig2 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::View, PadHandlers::Throttle,
      PadHandlers::Brake, PadHandlers::RearView, PadHandlers::GearDown,
      PadHandlers::Boost, PadHandlers::GearUp, PadHandlers::Horn,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{PadHandlers::Up,
      PadHandlers::Down,
      PadHandlers::SteerLeft,
      PadHandlers::SteerRight,
      PadHandlers::View,
      0,
      0,
      PadHandlers::RearView,
      PadHandlers::GearDown,
      PadHandlers::Horn,
      PadHandlers::GearUp,
      PadHandlers::Boost,
      PadHandlers::Start,
      PadHandlers::NoAction,
      0,
      0,
      0,
      0,
      0,
      PadHandlers::ThrottleAxis,
      PadHandlers::Frame}}};
PadHandlers gPadConfig3 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::View, PadHandlers::Throttle,
      PadHandlers::Brake, PadHandlers::RearView, PadHandlers::Boost,
      PadHandlers::Horn, PadHandlers::GearDown, PadHandlers::GearUp,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{0,
      0,
      0,
      0,
      PadHandlers::View,
      0,
      0,
      PadHandlers::RearView,
      PadHandlers::GearDown,
      0,
      PadHandlers::GearUp,
      0,
      PadHandlers::Start,
      PadHandlers::NoAction,
      PadHandlers::Horn,
      PadHandlers::Boost,
      0,
      PadHandlers::ThrottleAxis,
      PadHandlers::SteerAxis,
      PadHandlers::PitchAxis,
      PadHandlers::Frame}}};
PadHandlers gPadConfig4 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::RearView, PadHandlers::Throttle,
      PadHandlers::Brake, PadHandlers::Boost, PadHandlers::GearDown,
      PadHandlers::Horn, PadHandlers::GearUp, PadHandlers::View,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{0,
      0,
      0,
      0,
      0,
      PadHandlers::View,
      0,
      0,
      PadHandlers::GearDown,
      PadHandlers::Horn,
      PadHandlers::GearUp,
      PadHandlers::Boost,
      PadHandlers::Start,
      PadHandlers::NoAction,
      PadHandlers::RearView,
      PadHandlers::Boost,
      PadHandlers::SteerAxis,
      PadHandlers::PitchAxis,
      0,
      PadHandlers::ThrottleAxis,
      PadHandlers::Frame}}};
PadHandlers gPadConfig5 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::Brake, PadHandlers::RearView,
      PadHandlers::View, PadHandlers::Throttle, PadHandlers::GearDown,
      PadHandlers::Horn, PadHandlers::GearUp, PadHandlers::Boost,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{0,
      0,
      0,
      0,
      PadHandlers::GearDown,
      0,
      0,
      PadHandlers::GearUp,
      PadHandlers::View,
      PadHandlers::Horn,
      PadHandlers::RearView,
      PadHandlers::Boost,
      PadHandlers::Start,
      PadHandlers::NoAction,
      0,
      0,
      0,
      PadHandlers::ThrottleAxis,
      PadHandlers::SteerAxis,
      PadHandlers::PitchAxis,
      PadHandlers::Frame}}};
PadHandlers gPadConfig6 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::Brake, PadHandlers::GearDown,
      PadHandlers::GearUp, PadHandlers::Throttle, PadHandlers::View,
      PadHandlers::Horn, PadHandlers::RearView, PadHandlers::Boost,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{0,
      0,
      0,
      0,
      PadHandlers::View,
      0,
      0,
      PadHandlers::RearView,
      PadHandlers::GearDown,
      PadHandlers::Boost,
      PadHandlers::GearUp,
      PadHandlers::Horn,
      PadHandlers::Start,
      PadHandlers::NoAction,
      0,
      0,
      0,
      PadHandlers::ThrottleAxis,
      PadHandlers::SteerAxis,
      PadHandlers::PitchAxis,
      PadHandlers::Frame}}};
PadHandlers gPadConfig7 = {
    gPadPort0,
    PadHandlers::Connection,
    {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
      PadHandlers::SteerRight, PadHandlers::RearView, PadHandlers::Throttle,
      PadHandlers::Brake, PadHandlers::View, PadHandlers::Horn,
      PadHandlers::GearDown, PadHandlers::Boost, PadHandlers::GearUp,
      PadHandlers::Start, PadHandlers::NoAction, PadHandlers::Frame}},
    {{0,
      0,
      0,
      0,
      0,
      0,
      0,
      0,
      PadHandlers::GearDown,
      PadHandlers::Boost,
      PadHandlers::GearUp,
      PadHandlers::Horn,
      0,
      0,
      PadHandlers::RearView,
      PadHandlers::View,
      PadHandlers::SteerAxis,
      PadHandlers::PitchAxis,
      0,
      PadHandlers::ThrottleAxis,
      PadHandlers::Frame}}};
PadHandlers *gPadConfigs[8] = {&gPadConfig0, &gPadConfig1, &gPadConfig2,
                               &gPadConfig3, &gPadConfig4, &gPadConfig5,
                               &gPadConfig6, &gPadConfig7};

/* Was chunk_39 (docs/matching/issue-40-langimg-chunk39.md) */

/* Entries of 0x330 bytes and their flags
 * (docs/matching/issue-40-langimg-chunk39.md) */

/* The table, the first of this file's .data (0x800C6FD8), before the
 * functions' literals */
BikeComboTable gBikeCombos = {
    {
        {BikeControls::PAD_DOWN, BikeControls::PAD_UP, 0, 0, 0, 0, 0, 0, 0},
        {BikeControls::PAD_LEFT, BikeControls::PAD_DOWN,
         BikeControls::PAD_RIGHT, 0, 0, 0, 0, 0, 0},
        {BikeControls::PAD_DOWN, BikeControls::PAD_DOWN, 0, 0, 0, 0, 0, 0, 0},
        {BikeControls::PAD_LEFT, BikeControls::PAD_UP, BikeControls::PAD_RIGHT,
         0, 0, 0, 0, 0, 0},
        {BikeControls::PAD_DOWN, BikeControls::PAD_UP, BikeControls::PAD_RIGHT,
         BikeControls::PAD_DOWN, 0, 0, 0, 0, 0},
        {BikeControls::PAD_UP, BikeControls::PAD_DOWN, BikeControls::PAD_UP, 0,
         0, 0, 0, 0, 0},
        {BikeControls::PAD_LEFT, BikeControls::PAD_RIGHT, 0, 0, 0, 0, 0, 0, 0},
        {BikeControls::PAD_RIGHT, BikeControls::PAD_UP, BikeControls::PAD_LEFT,
         BikeControls::PAD_UP, BikeControls::PAD_RIGHT, 0, 0, 0, 0},
        {BikeControls::PAD_LEFT, BikeControls::PAD_UP, BikeControls::PAD_RIGHT,
         BikeControls::PAD_UP, BikeControls::PAD_LEFT, 0, 0, 0, 0},
        {BikeControls::PAD_RIGHT, BikeControls::PAD_DOWN,
         BikeControls::PAD_LEFT, BikeControls::PAD_DOWN,
         BikeControls::PAD_RIGHT, 0, 0, 0, 0},
        {BikeControls::PAD_LEFT, BikeControls::PAD_DOWN,
         BikeControls::PAD_RIGHT, BikeControls::PAD_DOWN,
         BikeControls::PAD_LEFT, 0, 0, 0, 0},
        {BikeControls::PAD_DOWN, BikeControls::PAD_LEFT, BikeControls::PAD_UP,
         BikeControls::PAD_DOWN, BikeControls::PAD_RIGHT, BikeControls::PAD_UP,
         0, 0, 0},
        {BikeControls::PAD_LEFT, BikeControls::PAD_UP, BikeControls::PAD_RIGHT,
         BikeControls::PAD_DOWN, 0, 0, 0, 0, 0},
        {BikeControls::PAD_DOWN, BikeControls::PAD_UP, BikeControls::PAD_DOWN,
         BikeControls::PAD_DOWN, BikeControls::PAD_UP, 0, 0, 0, 0},
        {BikeControls::PAD_RIGHT, BikeControls::PAD_DOWN,
         BikeControls::PAD_LEFT, BikeControls::PAD_UP, 0, 0, 0, 0, 0},
        {BikeControls::PAD_RIGHT, BikeControls::PAD_LEFT,
         BikeControls::PAD_DOWN, BikeControls::PAD_UP, BikeControls::PAD_DOWN,
         0, 0, 0, 0},
        {BikeControls::PAD_DOWN, BikeControls::PAD_UP, BikeControls::PAD_UP,
         BikeControls::PAD_LEFT, BikeControls::PAD_DOWN,
         BikeControls::PAD_RIGHT, BikeControls::PAD_UP, 0, 0},
        {BikeControls::PAD_UP, BikeControls::PAD_UP, 0, 0, 0, 0, 0, 0, 0},
        {BikeControls::PAD_RIGHT, BikeControls::PAD_RIGHT,
         BikeControls::PAD_LEFT, BikeControls::PAD_LEFT, 0, 0, 0, 0, 0},
        {BikeControls::PAD_RIGHT, BikeControls::PAD_DOWN,
         BikeControls::PAD_LEFT, BikeControls::PAD_UP, BikeControls::PAD_RIGHT,
         BikeControls::PAD_LEFT, BikeControls::PAD_RIGHT,
         BikeControls::PAD_LEFT, 0},
        {BikeControls::PAD_UP, BikeControls::PAD_UP, BikeControls::PAD_LEFT,
         BikeControls::PAD_DOWN, BikeControls::PAD_DOWN, BikeControls::PAD_DOWN,
         0, 0, 0},
        {BikeControls::PAD_UP, BikeControls::PAD_UP, BikeControls::PAD_DOWN,
         BikeControls::PAD_DOWN, BikeControls::PAD_LEFT, BikeControls::PAD_LEFT,
         BikeControls::PAD_RIGHT, BikeControls::PAD_RIGHT, 0},
        {BikeControls::PAD_RIGHT, BikeControls::PAD_LEFT,
         BikeControls::PAD_DOWN, BikeControls::PAD_UP, BikeControls::PAD_LEFT,
         0, 0, 0, 0},
        {BikeControls::PAD_DOWN, BikeControls::PAD_LEFT, BikeControls::PAD_UP,
         BikeControls::PAD_UP, BikeControls::PAD_LEFT, BikeControls::PAD_DOWN,
         0, 0, 0},
    },
    BIKE_COMBO_TABLE_COMBO_COUNT,
};
int IntCompare(const void *a, const void *b);
// the 24 parts a rider's poses set (Anim::SetPoseListed)
extern int gRiderPartIds[RACE_ENTRY_RIDER_PARTS];
extern int gTrackPosePartIds[1];
extern char gTrickPointsFormat[];

void BikeControls::NewFrame() {
  u16 lastBits = m_axisEvent.held;

  m_axisEvent.held = 0;
  m_axisEvent.pressed = 0;
  m_axisEvent.released = 0;
  m_axisEvent.value = 0;
  m_axisEvent.heldBefore = lastBits;
}

void BikeControls::Press(int bits, int value) {
  if (value == KEY_PRESSED) {
    m_axisEvent.held |= bits;
  }
}

/* The ring's newest record with the key, going back; 0 when none. */
ControlsKey *BikeControls::FindKey(int key) {
  int found = 0;
  int i = m_newest;
  int left = m_count;
  ControlsKey *record = &m_keys[i];

  if (left > 0) {
    do {
      if (record->m_key == key) {
        found = 1;
        break;
      }
      i--;
      left--;
      if (i < 0) {
        i = BIKE_CONTROLS_KEY_RING_SIZE - 1;
        record = &m_keys[BIKE_CONTROLS_KEY_RING_SIZE - 1];
      } else {
        record--;
      }
    } while (left > 0);
  }
  if (found) {
    return record;
  }
  return 0;
}

/* A key pressed (KEY_PRESSED) pushed on the ring unless still held;
 * released (KEY_RELEASED), its record closed. */
void BikeControls::Key(int key, int value) {
  ControlsKey *record = FindKey(key);
  int held = 0;

  if (record) {
    held = (u32)record->m_releaseTime >> 31; // its release time -1
  }
  if (value == KEY_PRESSED) {
    if (!held) {
      if (++m_newest >= BIKE_CONTROLS_KEY_RING_SIZE) {
        m_newest = 0;
      }
      if (++m_count > BIKE_CONTROLS_KEY_RING_SIZE) {
        m_count = BIKE_CONTROLS_KEY_RING_SIZE;
      }
      m_keys[m_newest].m_key = key;
      m_keys[m_newest].m_pressed = gTimer.m_frames;
      m_keys[m_newest].m_releaseTime = -1;
    }
  } else if (value == KEY_RELEASED) {
    if (held) {
      record->m_releaseTime = gTimer.m_frames;
    }
  }
}

// The table's address one la, which -fmove-all-movables leaves in the loop
// (CSE keeps it in $t1 across the call); m_seqDone is set before best so that
// CSE doesn't share the -1; the flags shifted into a local (the permuter's) for
// $a3 and $t2.
/* The button sequences followed: each takes its next key from the ring when it
 * was pressed in time after the last, and is dropped when another key came in
 * between or it waited too long. A finished one, while the horn (m_horn) has
 * just been let go, is the frame's (m_seqDone), and every sequence starts
 * again. */
void BikeControls::Combos() {
  int best;
  int most;
  int i;
  int now;

  m_seqDone = -1;
  best = -1;
  most = 0;
  now = gTimer.m_frames;
  for (i = BIKE_COMBO_TABLE_COMBO_COUNT - 1; i >= 0; i--) {
    u32 entered = m_combos[i].m_entered;
    int key;
    int miss;

    if (entered >= BIKE_COMBO_TABLE_COMBO_KEYS) {
      continue;
    }
    key = gBikeCombos.m_keys[i][entered];
    miss = 1;
    if (!key) {
      if (!entered) {
        continue;
      }
      if (m_lastHorn && !m_horn && (!best || most < (int)entered)) {
        best = i;
        most = entered;
      }
    } else {
      ControlsKey *record = FindKey(key);
      int ok = 0;

      if (record &&
          (record->m_releaseTime < 0 ||
           record->m_releaseTime >= now - BIKE_CONTROLS_KEY_RELEASE_GRACE)) {
        ok = 1;
      }
      if (ok) {
        int pressed = record->m_pressed;

        if (m_combos[i].m_lastTime >= pressed) {
          ok = 0;
        }
        if (pressed < now - BIKE_CONTROLS_KEY_MAX_AGE) {
          ok = 0;
        }
        if (m_combos[i].m_lastPress != -1 &&
            pressed < m_combos[i].m_lastPress - 1) {
          ok = 0;
        }
        if (!entered && !m_horn) {
          ok = 0;
        }
        if (ok) {
          m_combos[i].m_entered = ++entered;
          m_combos[i].m_lastTime = now;
          m_combos[i].m_lastPress = record->m_pressed;
          miss = 0;
          m_combos[i].m_lastRelease = record->m_releaseTime;
        }
      }
    }
    if (miss && m_count && entered) {
      int last = entered - 1;
      int prev = gBikeCombos.m_keys[i][last];
      int newest = m_newest;
      int drop = 0;

      if (m_keys[newest].m_key != prev) {
        drop = m_keys[newest].m_pressed > m_combos[i].m_lastPress;
      }
      if (drop) {
        if (m_count >= 2) {
          int outOfOrder = m_comboOutOfOrder;
          int before = newest - 1;
          int comboBits;

          if (before < 0) {
            before = BIKE_CONTROLS_KEY_RING_SIZE - 1;
          }
          comboBits = outOfOrder >> i;
          if (m_keys[before].m_key == prev && !(comboBits & 1) &&
              m_keys[newest].m_pressed >= m_keys[before].m_pressed &&
              (m_keys[newest].m_releaseTime == -1 ||
               m_keys[before].m_releaseTime == -1 ||
               m_keys[newest].m_releaseTime < m_keys[before].m_releaseTime)) {
            drop = 0;
            m_comboOutOfOrder = outOfOrder | (1 << i);
          }
        }
        if (drop) {
          m_combos[i].m_entered = 0;
          m_combos[i].m_lastTime = -1;
          m_comboOutOfOrder &= ~(1 << i);
        }
      }
    }
    if (m_combos[i].m_entered &&
        m_combos[i].m_lastTime < now - BIKE_CONTROLS_COMBO_TIMEOUT) {
      m_combos[i].m_entered = 0;
      m_combos[i].m_lastTime = -1;
      m_comboOutOfOrder &= ~(1 << i);
    }
  }
  if (best >= 0) {
    int j;
    int k;

    m_seqDone = best;
    for (j = 0; j < BIKE_COMBO_TABLE_COMBO_COUNT; j++) {
      m_combos[j].m_entered = 0;
      m_combos[j].m_lastTime = now;
      m_combos[j].m_lastPress = -1;
      m_combos[j].m_lastRelease = -1;
    }
    m_comboOutOfOrder = 0;
    for (k = 0; k < BIKE_CONTROLS_KEY_RING_SIZE; k++) {
      if (m_keys[k].m_releaseTime == -1) {
        m_keys[k].m_releaseTime = now;
      }
    }
  }
  m_lastHorn = m_horn;
}

/* Unless the horn's held (m_horn), the held records closed now; else each
 * changed button of the pad's first 20 bits passed on, but for L3, R3 and the
 * shoulder and face buttons (the sequences take the directions). */
void BikeControls::Buttons(Ev *event) {
  int i;

  if (!m_horn) {
    int j;

    for (j = 0; j < BIKE_CONTROLS_KEY_RING_SIZE; j++) {
      if (m_keys[j].m_releaseTime == -1) {
        m_keys[j].m_releaseTime = gTimer.m_frames;
      }
    }
  } else {
    int bit = 1;

    for (i = 0; i < 20; i++) {
      if (!(bit & (BikeControls::PAD_L3 | BikeControls::PAD_R3 |
                   BikeControls::PAD_L2 | BikeControls::PAD_R2 |
                   BikeControls::PAD_L1 | BikeControls::PAD_R1 |
                   BikeControls::PAD_TRIANGLE | BikeControls::PAD_CIRCLE |
                   BikeControls::PAD_CROSS | BikeControls::PAD_SQUARE))) {
        int down = event->held & bit;

        if (down != (event->heldBefore & bit)) {
          Key(bit, down ? KEY_PRESSED : KEY_RELEASED);
        }
      }
      bit <<= 1;
    }
  }
}

void PadHandlers::SteerLeft(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    controls->m_steerAxis = 0;
    controls->m_steerButtons = 1;
    if (value == BikeControls::KEY_PRESSED) {
      controls->m_steer = -BIKE_CONTROLS_AXIS_MAX;
      controls->m_held |= BikeControls::BUTTON_LEFT;
    } else if (value == BikeControls::KEY_RELEASED) {
      controls->m_held &= ~BikeControls::BUTTON_LEFT;
      if (controls->m_held & BikeControls::BUTTON_RIGHT) {
        controls->m_steer = BIKE_CONTROLS_AXIS_MAX;
      } else {
        controls->m_steer = 0;
      }
    }
    controls->Press(BikeControls::PAD_LEFT, value);
  }
}

void PadHandlers::SteerRight(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    controls->m_steerAxis = 0;
    controls->m_steerButtons = 1;
    if (value == BikeControls::KEY_PRESSED) {
      controls->m_steer = BIKE_CONTROLS_AXIS_MAX;
      controls->m_held |= BikeControls::BUTTON_RIGHT;
    } else if (value == BikeControls::KEY_RELEASED) {
      controls->m_held &= ~BikeControls::BUTTON_RIGHT;
      if (controls->m_held & BikeControls::BUTTON_LEFT) {
        controls->m_steer = -BIKE_CONTROLS_AXIS_MAX;
      } else {
        controls->m_steer = 0;
      }
    }
    controls->Press(BikeControls::PAD_RIGHT, value);
  }
}

/* The frame's input: the axes' values past 84 (of BIKE_CONTROLS_AXIS_MAX) as
 * keys, then the pad's buttons. */
void PadHandlers::Frame(Ev *event, CModuleMr3 *module, int *player) {
  BikeControls *controls;

  if (gGameState.m_demo && event->held) {
    module->EndRace();
    module->TakeInput(0);
    module->SetVisible(0);
    module->SetActive(0);
  }
  controls = &module->m_controls[*player];
  if (!module->m_replaying) {
    Ev padCopy;

    controls->NewFrame();
    if (controls->m_steer < -84) {
      controls->Press(BikeControls::PAD_LEFT, BikeControls::KEY_PRESSED);
    } else if (controls->m_steer >= 85) {
      controls->Press(BikeControls::PAD_RIGHT, BikeControls::KEY_PRESSED);
    }
    if (controls->m_throttle < -84) {
      controls->Press(BikeControls::PAD_TRIANGLE, BikeControls::KEY_PRESSED);
    } else if (controls->m_throttle >= 85) {
      controls->Press(BikeControls::PAD_CROSS, BikeControls::KEY_PRESSED);
    }
    if (controls->m_pitch < -84) {
      controls->Press(BikeControls::PAD_UP, BikeControls::KEY_PRESSED);
    } else if (controls->m_pitch >= 85) {
      controls->Press(BikeControls::PAD_DOWN, BikeControls::KEY_PRESSED);
    }
    controls->Buttons(&controls->m_axisEvent);
    padCopy.pressed = 0;
    padCopy.released = 0;
    padCopy.value = 0;
    padCopy.held = event->held;
    padCopy.heldBefore = event->heldBefore;
    padCopy.held &= ~BikeControls::PAD_L2;
    padCopy.heldBefore &= ~BikeControls::PAD_L2;
    // The copy without L2 (the horn's) is never used: the pad goes on as it is
    controls->Buttons(event);
    controls->Combos();
  }
}

void PadHandlers::Up(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    if (value == BikeControls::KEY_PRESSED) {
      controls->m_pitch = -BIKE_CONTROLS_AXIS_MAX;
      controls->m_held |= BikeControls::BUTTON_UP;
    }
    if (value == BikeControls::KEY_RELEASED) {
      controls->m_pitch = 0;
      controls->m_held &= ~BikeControls::BUTTON_UP;
    }
    controls->m_pitchAxis = 0;
    controls->Press(BikeControls::PAD_UP, value);
  }
}

void PadHandlers::Down(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    if (value == BikeControls::KEY_PRESSED) {
      controls->m_pitch = BIKE_CONTROLS_AXIS_MAX;
      controls->m_held |= BikeControls::BUTTON_DOWN;
    }
    if (value == BikeControls::KEY_RELEASED) {
      controls->m_pitch = 0;
      controls->m_held &= ~BikeControls::BUTTON_DOWN;
    }
    controls->m_pitchAxis = 0;
    controls->Press(BikeControls::PAD_DOWN, value);
  }
}

void PadHandlers::Throttle(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    controls->m_throttleAxis = 0;
    if (value == BikeControls::KEY_PRESSED) {
      controls->m_held |= BikeControls::BUTTON_THROTTLE;
    }
    if (value == BikeControls::KEY_RELEASED) {
      controls->m_held &= ~BikeControls::BUTTON_THROTTLE;
    }
    controls->Press(BikeControls::PAD_CROSS, value);
  }
}

void PadHandlers::Brake(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    controls->m_throttleAxis = 0;
    if (value == BikeControls::KEY_PRESSED) {
      controls->m_held |= BikeControls::BUTTON_BRAKE;
    }
    if (value == BikeControls::KEY_RELEASED) {
      controls->m_held &= ~BikeControls::BUTTON_BRAKE;
    }
    controls->Press(BikeControls::PAD_SQUARE, value);
  }
}

void PadHandlers::Boost(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    if (value == BikeControls::KEY_PRESSED) {
      controls->m_held |= BikeControls::BUTTON_BOOST;
    }
    if (value == BikeControls::KEY_RELEASED) {
      controls->m_held &= ~BikeControls::BUTTON_BOOST;
    }
    controls->Press(BikeControls::PAD_R2, value);
  }
}

void PadHandlers::GearUp(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    if (value == BikeControls::KEY_PRESSED) {
      controls->m_held |= BikeControls::BUTTON_GEAR_UP;
    }
    if (value == BikeControls::KEY_RELEASED) {
      controls->m_held &= ~BikeControls::BUTTON_GEAR_UP;
    }
    controls->Press(BikeControls::PAD_R1, value);
  }
}

void PadHandlers::GearDown(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    if (value == BikeControls::KEY_PRESSED) {
      controls->m_held |= BikeControls::BUTTON_GEAR_DOWN;
    }
    if (value == BikeControls::KEY_RELEASED) {
      controls->m_held &= ~BikeControls::BUTTON_GEAR_DOWN;
    }
    controls->Press(BikeControls::PAD_L1, value);
  }
}

void PadHandlers::RearView(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->value;

    controls->Press(BikeControls::PAD_CIRCLE, value);
    // 0xFE: another of the pad layer's values, meaning unclear
    controls->m_rearView = value == 0xFE || value == BikeControls::KEY_PRESSED;
  }
}

void PadHandlers::View(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    int index = *player;
    int value = event->value;

    module->m_controls[index].Press(BikeControls::PAD_TRIANGLE, value);
    // in the countdown or racing
    if (!module->m_replaying &&
        (u32)(module->m_race->m_kind - Race::STATE_COUNTDOWN) < 2 &&
        value == BikeControls::KEY_PRESSED) {
      module->CameraPrevView(index);
    }
  }
}

void PadHandlers::Horn(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    int index = *player;
    BikeControls *controls = &module->m_controls[index];
    int value = event->value;

    controls->Press(BikeControls::PAD_L2, value);
    controls->m_horn = value != 0;
    if (value == BikeControls::KEY_PRESSED) {
      Race *race = module->m_race;
      RaceEntry *entry = race->EntryAt(index);

      entry->m_horn = 1;
      ((Traffic *)module->m_traffic)->MakeWay(entry, module->m_track);
    }
  }
}

void PadHandlers::SteerAxis(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int axis = event->value;

    controls->m_steerAxis = 1;
    controls->m_steerButtons = 0;
    controls->m_axisHeld &=
        ~(BikeControls::BUTTON_LEFT | BikeControls::BUTTON_RIGHT);
    controls->m_steer = axis * BIKE_CONTROLS_AXIS_MAX / 98;
    if (axis < 0) {
      controls->m_held = (controls->m_held | BikeControls::BUTTON_LEFT) &
                         ~BikeControls::BUTTON_RIGHT;
    } else if (axis > 0) {
      controls->m_held = (controls->m_held | BikeControls::BUTTON_RIGHT) &
                         ~BikeControls::BUTTON_LEFT;
    } else {
      controls->m_held &=
          ~(BikeControls::BUTTON_LEFT | BikeControls::BUTTON_RIGHT);
    }
  }
}

void PadHandlers::ThrottleAxis(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    int axis = event->value;
    BikeControls *controls = &module->m_controls[*player];
    u16 otherHeld = controls->m_axisHeld & ~(BikeControls::BUTTON_THROTTLE |
                                             BikeControls::BUTTON_BRAKE);

    controls->m_axisHeld = otherHeld;
    controls->m_throttle = axis * BIKE_CONTROLS_AXIS_MAX / 98;
    if (controls->m_throttle >= 64) {
      controls->m_axisHeld = otherHeld | BikeControls::BUTTON_BRAKE;
      controls->m_throttleAxis = 1;
    } else if (controls->m_throttle < -15) {
      controls->m_axisHeld = otherHeld | BikeControls::BUTTON_THROTTLE;
      controls->m_throttleAxis = 1;
    } else if (controls->m_held & BikeControls::BUTTON_BRAKE) {
      controls->m_throttle = BIKE_CONTROLS_AXIS_MAX;
    } else if (controls->m_held & BikeControls::BUTTON_THROTTLE) {
      controls->m_throttle = -BIKE_CONTROLS_AXIS_MAX;
    } else {
      controls->m_throttle = 0;
    }
  }
}

/* A value from -98 to 98 scaled to the axis' range; past 21 either way, a
 * direction's bit. */
void PadHandlers::PitchAxis(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    int axis = event->value;
    BikeControls *controls = &module->m_controls[*player];
    u16 otherHeld = controls->m_axisHeld &
                    ~(BikeControls::BUTTON_UP | BikeControls::BUTTON_DOWN);

    controls->m_axisHeld = otherHeld;
    controls->m_pitch = axis * BIKE_CONTROLS_AXIS_MAX / 98;
    if (controls->m_pitch >= 22) {
      controls->m_axisHeld = otherHeld | BikeControls::BUTTON_DOWN;
    } else if (controls->m_pitch < -21) {
      controls->m_axisHeld = otherHeld | BikeControls::BUTTON_UP;
    } else {
      controls->m_pitch = 0;
    }
    controls->m_pitchAxis = 1;
  }
}

void PadHandlers::NoGearDown(Ev *event, CModuleMr3 *module, int *player) {}

void PadHandlers::NoGearUp(Ev *event, CModuleMr3 *module, int *player) {}

void PadHandlers::NoAction(Ev *event, CModuleMr3 *module, int *player) {}

/* Start pressed: a choice made when a list is up; else the pause menu, by the
 * race's kind. */
void PadHandlers::Start(Ev *event, CModuleMr3 *module, int *player) {
  if (module && event->value == BikeControls::KEY_PRESSED) {
    CModuleGameMenu *menu = module->m_gameMenu;
    int none = menu->m_keys.m_found;

    if (none == -1) {
      Mr3Step *steps;
      int step;

      if (module->m_replaying) {
        menu->m_captionTime = none;
      }
      steps = module->m_steps;
      step = steps->m_idx;
      // in the intro's steps (0-6): skipped to step 7
      if ((u32)step < 7) {
        Seq *seq = steps->m_seqs[step];

        if (*module->m_chars) {
          (*module->m_chars)->StopAnims(-1);
        }
        seq->ResetLinks(-1);
        module->m_steps->m_idx = 7;
        module->NextIntroSeq();
      } else if (module->m_gameMenu && module->m_gameMenu->m_resumeWait <= 0) {
        int pause = 1;

        if (module->m_replaying) {
          if (module->m_race->m_kind == Race::STATE_REPLAYING) {
            gReplayIntroSkipFlag = pause;
          }
          pause = 0;
        } else if (module->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
          module->m_gameMenu->OpenMenu("PauseTwoPlayers", 3, 0);
          module->m_gameMenu->ClearKeys(2);
        } else {
          module->m_gameMenu->ClearKeys(1);
          if (gGameState.m_bonus != none ||
              (gGameState.m_mode != GameState::MODE_CHAMPIONSHIP &&
               gGameState.m_mode != GameState::MODE_QUICK_ARCADE)) {
            module->m_gameMenu->OpenMenu("PauseWithRestart", 3, 0);
          } else {
            module->m_gameMenu->OpenMenu("PauseRetire", 3, 0);
          }
        }
        if (pause) {
          int j;

          module->SetActive(0);
          module->TakeInput(0);
          for (j = 0; j < RACE_MAX_PLAYERS; j++) {
            ((BikeControls *)&module->m_controls[j])->Clear();
          }
        }
      }
    }
  }
}

void PadHandlers::Connection(Ev *event, CModuleMr3 *module, int *player) {
  Ev press;

  if (module) {
    if (player && module->m_controls) {
      module->m_controls[*player].Clear();
    }
    if (event->value == 0) { // unplugged
      memset(&press, 0, sizeof(press));
      press.value = BikeControls::KEY_PRESSED;
      module->m_gameMenu->m_resumeWait = 0;
      PadHandlers::Start(&press, module, player);
    }
  }
}

int IntCompare(const void *a, const void *b) {
  int x = *(const int *)a;
  int y = *(const int *)b;
  int r = -1;

  if (x >= y) {
    r = y < x;
  }
  return r;
}

// The model held (0x14D) and not let go (0x14E)
inline int MotoBase::IsFar() { return m_far && !m_keepNear; }

/* RaceEntry's animation, face and crash code, with an object's parts set
 * (Cobjet::SetLodList), follow the bikes' controls in this object as in the
 * original: the object's .sdata, read across all of them in its order, keeps
 * them in one file (docs/source_files.md). */

/* A bike's animation each frame: its pose, a crash's and a trick's clips, the
 * trick's name shown (never: show stays 0, but the original keeps the block),
 * then the pose's next step. The clip table, the font's name and
 * gTrackPosePartIds through small aliases, one la each as the original's. */
void RaceEntry::Animate(Pose *poses) {
  BikeControls *controls = (BikeControls *)m_controls;
  u32 now = gTimer.m_gameTime;
  int showName;
  int noTrack;
  int onGround;
  Vector3 velocity;
  char line[0x80];
  Anim *anim = &m_anim;
  AnimTrackPlayer *player;

  // the level's poses (Mr3BikeModels::m_poses): [8] the one set by the ids,
  // [1] the pose held
  anim->SetPoseListed(&poses[8], RACE_ENTRY_RIDER_PARTS, gRiderPartIds);
  m_chains = 0;
  if (now - m_neighbourTime < SECONDS(0.25)) {
    if (m_neighbourTurnPositive) {
      m_rider.SetNeighbourTurn(RACE_ENTRY_NEIGHBOUR_TURN);
    } else {
      m_rider.SetNeighbourTurn(-RACE_ENTRY_NEIGHBOUR_TURN);
    }
  } else {
    m_rider.SetNeighbourTurn(0);
  }
  showName = 0;
  onGround = m_bike->m_onGround;
  if (!onGround) {
    m_airFrames++;
  }
  if (m_putBack) {
    m_curPose = &poses[1];
  }
  if (m_crashAsk > CRASH_NONE) {
    MotoBase *bike = m_bike;

    m_crashAsk = CRASH_NONE;
    velocity = bike->m_baseVelocity;
    if (bike->m_human) {
      ((CobjetMotoHumain *)bike)->Crash(0);
    } else {
      ((MotoAi *)bike)->Crash();
    }
    m_rider.m_poseSet = 0;
  } else {
    noTrack = TRACK_NONE;
    // CRASH_SLIDE to CRASH_FRONT_WHEEL
    if ((u8)(m_crashAsk - CRASH_SLIDE) <= CRASH_FRONT_WHEEL - CRASH_SLIDE) {
      if (!m_crashing) {
        MotoBase *bike;

        m_crash.m_velocity.Set(m_bike->m_baseVelocity);
        // CRASH_BACK_WHEEL or CRASH_FRONT_WHEEL
        if ((u8)(m_crashAsk - CRASH_BACK_WHEEL) <=
            CRASH_FRONT_WHEEL - CRASH_BACK_WHEEL) {
          m_crashAsk = CRASH_STARTED;
          if (onGround & MotoBase::GROUND_FRONT) {
            if (m_crash.m_velocity.vy & 1) {
              m_crash.m_fall = CrashBody::FALL_GROUND;
            } else {
              m_crash.m_fall = CrashBody::FALL_GROUND_OTHER;
            }
            m_player.Start(m_riderTracks[gCrashFallTrack[m_crash.m_fall]], now,
                           m_curPose);
          } else {
            m_crash.m_fall = CrashBody::FALL_AIR;
            m_player.Start(m_riderTracks[gCrashFallTrack[CrashBody::FALL_AIR]],
                           now, m_curPose);
          }
          m_crash.m_nextTracks = 0;
        } else if (m_crashAsk == CRASH_THROWN) {
          m_crashAsk = CRASH_STARTED;
          m_crash.m_fall = CrashBody::FALL_THROWN;
          m_player.Start(m_riderTracks[gCrashFallTrack[CrashBody::FALL_THROWN]],
                         now, m_curPose);
          m_crash.m_nextTracks = 0;
        } else if (m_crashAsk == CRASH_SLIDE) {
          m_crashAsk = CRASH_STARTED;
          if (m_bike->m_angles.vz <= 0) {
            m_crash.m_fall = CrashBody::FALL_SLIDE_OTHER;
          } else {
            m_crash.m_fall = CrashBody::FALL_SLIDE;
          }
          m_player.Start(m_riderTracks[gCrashFallTrack[m_crash.m_fall]], now,
                         m_curPose);
          m_crash.m_nextTracks = 0;
        }
        bike = m_bike;
        m_crashAsk = CRASH_NONE;
        if (bike->m_human) {
          ((CobjetMotoHumain *)bike)->Crash(0);
        } else {
          ((MotoAi *)bike)->Crash();
        }
        m_rider.m_poseSet = 0;
        if (!m_player.m_on) {
          m_crashAsk = CRASH_NONE;
        }
      } else {
        m_crashAsk = CRASH_NONE;
      }
    } else {
      int startTrack = m_startTrack;

      if (startTrack != noTrack) {
        player = &m_player;
        if (!m_player.m_on) {
          player->Start(m_riderTracks[startTrack], now, m_curPose);
        }
        m_startTrack = noTrack;
      } else if (controls) {
        if (m_trickState) {
          controls->m_seqDone = startTrack;
        } else {
          if (controls->m_seqDone != startTrack) {
            if (controls->m_seqDone <
                m_riderTrackCount - RACE_ENTRY_FIRST_TRICK_TRACK) {
              m_trick = controls->m_seqDone + RACE_ENTRY_FIRST_TRICK_TRACK;
              if (!onGround && !m_trickTime) {
                if (m_index != startTrack && Singleton<TrickMsg>::Get()) {
                  Singleton<TrickMsg>::Get()->Show(
                      m_index, m_trick - RACE_ENTRY_FIRST_TRICK_TRACK);
                }
                m_trickTime = gTimer.m_gameTime;
              }
            }
            controls->m_seqDone = -1;
          }
          if (onGround) {
            m_trickTime = 0;
            m_landTime = now;
          } else if (m_trickTime && m_landTime + SECONDS(0.1) < now) {
            m_player.Start(m_riderTracks[m_trick], now, m_curPose);
            m_trickState = TRICK_PLAYING;
            m_trickSfx = 0;
            gRace->m_cameras[m_index]->m_swingState = Camera::SWING_TRICK;
          }
        }
      }
    }
  }
  player = &m_player;
  if (showName && m_riderTrackCount > RACE_ENTRY_FIRST_TRICK_TRACK &&
      m_trick >= RACE_ENTRY_FIRST_TRICK_TRACK) {
    // the tricks' tracks have messages
    TrickName *trick = &gTrickMessages[m_trick - RACE_ENTRY_FIRST_TRICK_TRACK];

    if (trick->m_name) {
      int screenId;
      Screen *screen;
      HudText *text;

      if (m_trickText) {
        m_trickText->m_life = 1;
      }
      screenId = gRace->m_hudScreen[0];
      screen = (&gDisplayTable.GetDisplay(gRace->m_display)->m_screens)
                   ->Get(screenId);
      sprintf(line, gTrickPointsFormat, trick->m_name, trick->m_score);
      {
        int textX = screen->m_cx;
        int textY = screen->m_bottom - 10; // pixels

        text = gHudVisibleList->AddText(screenId, line, textX, textY, -1, 0);
      }
      if (text) {
        text->m_life = SECONDS(1);
        text->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_BOTTOM;
        text->m_font = 0x13; // Vrm::s_table's font
        m_trickText = text;
      }
      showName = 0;
    }
  }
  if (m_player.m_on) {
    int done;

    player->Play(now);
    m_curPose = &m_player.m_pose; // the pose the track plays
    ((Anim *)anim)->EasePoseListed(m_curPose, 1, gTrackPosePartIds);
    m_chains = player->m_track->m_sound;
    done = !m_player.m_on;
    if (m_trickState) {
      TrickName *trick =
          &gTrickMessages[m_trick - RACE_ENTRY_FIRST_TRICK_TRACK];
      u32 start = player->m_start;
      u32 length = player->m_track->m_length;
      u32 elapsed =
          now - start; // before the still test: the branch's delay slot

      if (!onGround) {
        if (elapsed > length >> 1 && !m_trickSfx) {
          Sfx::Play(trick->m_sfx, SFX_VOLUME_MAX);
          m_trickSfx = 1;
        }
        if (done) {
          m_trickPoints = trick->m_score;
          if (m_index != -1 && Singleton<TrickMsg>::Get()) {
            Singleton<TrickMsg>::Get()->SetState(
                m_index, TrickMsg::STATE_SCORED, SECONDS(2), m_trickPoints);
          }
        }
      } else {
        u32 quarter = length >> 2;
        u32 cutFrom = start + quarter;
        u32 cutUntil = start + length - quarter;

        if (cutFrom < now && now < cutUntil) {
          done = 1;
          m_player.m_on = 0;
          m_crashAsk = CRASH_FRONT_WHEEL;
        }
        if (m_trickState == TRICK_PLAYING && now >= cutUntil) {
          int halfPoints = trick->m_score >> 1;

          m_trickPoints = halfPoints;
          if (m_index != -1 && Singleton<TrickMsg>::Get()) {
            Singleton<TrickMsg>::Get()->SetState(
                m_index, TrickMsg::STATE_HALF_SCORED, SECONDS(2), halfPoints);
          }
          m_trickState++;
        }
      }
    }
    if (done) {
      m_trickTime = 0;
      m_landTime = now;
      m_trickState = TRICK_NONE;
      m_trickSfx = 0;
    }
  } else if ((int)(m_flags << 26) >> 27 == KIND_PLAYER) {
    if (m_rider.m_poseSet || !m_curPose) {
      if (m_crashing) {
        m_curPose = &poses[1];
      } else {
        int category = m_info->m_category;

        if ((u32)(category - RACE_CATEGORY_ROAD) < RACE_CATEGORY_ROAD_COUNT) {
          m_rider.AnimFromInput(this, (Pose *)poses);
        } else {
          m_rider.AnimRide(this, (Pose *)poses,
                           category != 1); // the first dirt one
        }
        if (!m_crashAsk) {
          m_chains = CHAINS_ALL;
        }
      }
    }
  } else {
    MotoBase *bike = m_bike;
    int nearby = !bike->m_far;

    if (nearby) {
      int category = m_info->m_category;

      if ((u32)(category - RACE_CATEGORY_ROAD) < RACE_CATEGORY_ROAD_COUNT) {
        m_rider.AnimHold(this, (Pose *)poses);
      } else {
        m_rider.AnimRide(this, (Pose *)poses,
                         category == 2); // the second dirt one
        if (!m_crashAsk) {
          m_chains = CHAINS_ALL;
        }
      }
    } else if (bike->IsFar()) {
      m_curPose = &poses[1];
    }
  }
  if (onGround) {
    m_airFrames = 0;
  }
  if (m_rider.m_poseSet) {
    ((Anim *)anim)
        ->EasePoseListed(m_curPose, RACE_ENTRY_RIDER_PARTS, gRiderPartIds);
  } else {
    ((Anim *)anim)
        ->SetAnglesListed(m_curPose, RACE_ENTRY_RIDER_PARTS, gRiderPartIds);
    m_rider.m_poseSet = 1;
  }
}

void RaceEntry::Restart() {
  Reset();
  m_putBack = 0;
  m_trickText = 0;
  m_trick = RACE_ENTRY_FIRST_TRICK_TRACK;
}

// Both shadows placed at a model's position
inline void RaceEntry::PlaceShadows(MotoBase *d) {
  Vector3 v = ((Cobjet *)d)->m_pos;

  m_shadows.Place(&v);
  m_riderShadow.Place(&v);
}

/* A bike's state reset: its sound stopped, its controls cleared, its cameras
 * placed. */
void RaceEntry::Reset() {
  Anim *anim;
  AnimChannel *channel;

  m_hidden = 0;
  m_neighbourTime = -SECONDS(10); // long ago
  m_neighbourTurnPositive = 0;
  if (m_cockpit) {
    ((Cockpit *)m_cockpit)->Reset(this);
  }
  m_rider.Reset();
  m_rider.m_poseSet = 0;
  m_crashAsk = CRASH_NONE;
  m_crashStart = 0;
  m_crashing = CRASHING_NONE;
  m_crashDone = 0;
  anim = &m_anim;
  anim->RiderChannel()->m_flags &= ~AnimChannel::FLAG_PARENT_MATRIX_SET;
  channel = anim->RiderChannel();
  if (!(channel->m_flags & AnimChannel::FLAG_PARENT_MATRIX_SET)) {
    channel->m_parentMat = channel->m_parent ? channel->m_parent->m_mat : 0;
  }
  anim->m_twoPass = 0;
  m_player.m_on = 0;
  m_trickTime = 0;
  m_landTime = 0;
  m_trickState = TRICK_NONE;
  m_trickSfx = 0;
  m_trickPoints = 0;
  if (m_bike) {
    PlaceShadows(m_bike);
  }
  m_riderShadowOn = 0;
  m_smoke = -1; // none
}

// The division by hand: the original has the two scales' loads between its div
// and the mfhi, and mfhi before mflo, which a C division (one insn to GCC, its
// moves together) can't give: each step is a volatile asm
// (docs/matching_techniques.md, "Divides and multiplies by hand"; mulshift.h's
// DIV, MFLO, MFHI).

/* Frame f's texture coordinates (and clut row) set on the prims. The
 * coordinates are read first and added after: with the add in each read, the
 * m_06 or m_08 giv is the one left out of the combined pointer, and the adds go
 * in another order. */
void FaceAnim::SetFrame(int frame) {
  int faceCount = m_count;

  if (faceCount) {
    int clutOffset = 0;
    int uvOffset;
    FaceAnimFace **faces;
    FaceAnimUv *uvs;

    // four frames to a row of CLUTs (x in 16s, y from bit 6, as getClut's), the
    // frame's u and v (its high byte) its column and row of the texture
    if (m_clutMoves) {
      clutOffset = ((frame >> 2) << 6) | (frame & 3);
    }
    {
      int row, column, width, height;

      DIV(frame, m_perRow);
      width = m_width;
      height = m_height;
      MFHI(column);
      MFLO(row);
      uvOffset = (column * width) | ((row * height) << 8);
    }
    uvs = m_uvs;
    faces = m_faces;
    for (; faceCount != 0; faceCount--) {
      FaceAnimFace *face = *faces++;
      int uv0 = uvs->m_uv0;
      int uv1 = uvs->m_uv1;
      int uv3 = uvs->m_uv3;
      int uv2 = uvs->m_uv2;
      int faceClut = uvs->m_clut;

      uv0 += uvOffset;
      uv1 += uvOffset;
      uv3 += uvOffset;
      uv2 += uvOffset;
      faceClut += clutOffset;
      face->m_clut = faceClut;
      face->m_uv0 = uv0;
      face->m_uv1 = uv1;
      face->m_uv3 = uv3;
      face->m_uv2 = uv2;
      uvs++;
    }
  }
}

/* The rest of the file's data before the old chunk_40's: chunk_27's
 * gMr3PadHandlers, the players' pad handlers (chunk_38's functions read them),
 * and the tricks' names and scores
 * (chunk_57's TrickMsg::Show reads them). */
PadHandlers gMr3PadHandlers[2] = {
    {gPadPort0,
     PadHandlers::Connection,
     {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
       PadHandlers::SteerRight, PadHandlers::View, PadHandlers::Throttle,
       PadHandlers::Brake, PadHandlers::RearView, PadHandlers::GearDown,
       PadHandlers::Horn, PadHandlers::GearUp, PadHandlers::Boost,
       PadHandlers::Start, 0, PadHandlers::Frame}},
     {{0,
       0,
       0,
       0,
       0,
       PadHandlers::Throttle,
       PadHandlers::Brake,
       0,
       PadHandlers::GearDown,
       PadHandlers::Horn,
       PadHandlers::GearUp,
       PadHandlers::Boost,
       PadHandlers::Start,
       0,
       0,
       0,
       PadHandlers::SteerAxis,
       PadHandlers::PitchAxis,
       0,
       PadHandlers::ThrottleAxis,
       PadHandlers::Frame}}},
    {gPadPort1,
     PadHandlers::Connection,
     {{PadHandlers::Up, PadHandlers::Down, PadHandlers::SteerLeft,
       PadHandlers::SteerRight, PadHandlers::View, PadHandlers::Throttle,
       PadHandlers::Brake, PadHandlers::RearView, PadHandlers::GearDown,
       PadHandlers::Horn, PadHandlers::GearUp, PadHandlers::Boost,
       PadHandlers::Start, 0, PadHandlers::Frame}},
     {{0,
       0,
       0,
       0,
       0,
       PadHandlers::Throttle,
       PadHandlers::Brake,
       0,
       PadHandlers::NoGearDown,
       PadHandlers::Horn,
       PadHandlers::NoGearUp,
       PadHandlers::Boost,
       PadHandlers::Start,
       0,
       0,
       0,
       PadHandlers::SteerAxis,
       PadHandlers::PitchAxis,
       0,
       PadHandlers::ThrottleAxis,
       PadHandlers::Frame}}},
};
// The word after the second table (nothing here reads it)
void *gPadTableTail[1] = {(void *)2};
char gTrickSplitName[] = "SPLIT";
char gTrickSplitXName[] = "SPLIT X";
char gTrickTailstandName[] = "TAILSTAND";
char gTrickCuffedName[] = "CUFFED";
char gTrickTwistName[] = "TWIST";
char gTrickBarneyName[] = "BARNEY";
char gTrickAerialName[] = "AERIAL";
char gTrickDoubleCanCanName[] = "DOUBLE CAN CAN";
char gTrickNacNacName[] = "NAC NAC";
char gTrickSupermanName[] = "SUPERMAN";
char gTrickNothingName[] = "NOTHING";
char gTrickWindsurfName[] = "WINDSURF";
char gTrickSaranWrapName[] = "SARAN WRAP";
char gTrickCliffhangerName[] = "CLIFFHANGER";
char gTrickDoubleCandyBarName[] = "DOUBLE CANDY BAR";
char gTrickFrontFenderGrabName[] = "FRONT FENDER GRAB";
char gTrickHellClickerName[] = "HELL CLICKER";
char gTrickLoopingName[] = "LOOPING";
char gTrickCordobesName[] = "CORDOBES";
char gTrickStayingAliveName[] = "STAYING ALIVE";
char gTrickHartAttackName[] = "HART ATTACK";
char gTrickSupermanSeatGrabName[] = "SUPERMAN SEAT GRAB";
// clang-format off
TrickName gTrickMessages[TRICK_MESSAGE_COUNT] = {
    {gTrickSplitName, 100, Sfx::SOUND_NONE, 0x100},
    {gTrickSplitXName, 150, Sfx::SOUND_NONE, 0x100},
    {gTrickTailstandName, 100, Sfx::SOUND_NONE, 0x100},
    {gTrickCuffedName, 150, Sfx::SOUND_NONE, 0x100},
    {gTrickTwistName, 200, Sfx::SOUND_NONE, 0x100},
    {gTrickBarneyName, 150, Sfx::SOUND_NONE, 0x100},
    {gTrickAerialName, 100, Sfx::SOUND_NONE, 0x100},
    {gTrickDoubleCanCanName, 300, Sfx::SOUND_NONE, 0x100},
    {gTrickDoubleCanCanName, 300, Sfx::SOUND_NONE, 0x100},
    {gTrickNacNacName, 350, Sfx::SOUND_NONE, 0x100},
    {gTrickNacNacName, 350, Sfx::SOUND_NONE, 0x100},
    {gTrickSupermanName, 500, Sfx::SOUND_NONE, 0x100},
    {gTrickNothingName, 200, Sfx::SOUND_NONE, 0x100},
    {gTrickWindsurfName, 300, Sfx::SOUND_NONE, 0x100},
    {gTrickSaranWrapName, 200, Sfx::SOUND_NONE, 0x100},
    {gTrickCliffhangerName, 500, Sfx::SOUND_NONE, 0x100},
    {gTrickDoubleCandyBarName, 650, Sfx::SOUND_NONE, 0x100},
    {gTrickFrontFenderGrabName, 100, Sfx::SOUND_NONE, 0x100},
    {gTrickHellClickerName, 250, Sfx::SOUND_NONE, 0x100},
    {gTrickLoopingName, 1600, Sfx::SOUND_NONE, 0x100},
    {gTrickCordobesName, 1200, Sfx::SOUND_NONE, 0x100},
    {gTrickStayingAliveName, 1400, Sfx::SOUND_NONE, 0x100},
    {gTrickHartAttackName, 1000, Sfx::SOUND_NONE, 0x100},
    {gTrickSupermanSeatGrabName, 1200, Sfx::SOUND_NONE, 0x100},
};
// clang-format on
int gTrickMessageCount = TRICK_MESSAGE_COUNT;

/* Was chunk_40 (docs/matching/issue-41-langimg-chunk40.md) */

// A list and its length
struct AnimChannelList {
  int *m_list;
  int m_n;
};
// The lists to sort (this file's data, below)
extern AnimChannelList gAnimSortLists[4];

extern int gAnimIkStage;
extern short gAcosTable[]; // angles by cosine

/* Two animations' frames set. */
void FaceAnim::SetFrames(int frame, int nextFrame) {
  SetFrame(frame);
  this[1].SetFrame(nextFrame);
}

/* Entry i's bike's model parts set from the race's m_info. Its address is
 * written as the array's plus i: m_entries[i] adds the race's address to the
 * index, the original the other way round. */
void CModuleMr3::SetBikeLods(int entry) {
  SetObjectLods((m_race->m_entries + entry)->m_bike);
}

void CModuleMr3::SetObjectLods(Cobjet *object) {
  object->SetLodList(2, m_race->m_info->m_parts); // m_parts' two
}

/* A guest: Cobjet's (cobjet.cpp, another object), among the race entries'
 * code, where the original has it. */

/* An object's n parts set from a list. */
void Cobjet::SetLodList(int count, int *parts) {
  int i;

  if (AllocLods(count)) {
    for (i = 0; i < count; i++) {
      m_lods[i] = parts[i];
    }
    m_flags &= ~(FLAG_SHOWN | FLAG_VISIBLE);
  }
}

// A vector of the model m at byte offset off

/* The wheels' and parts' positions for the chains (RaceEntry::CHAIN_*) kept for
 * the next frame, then the parts' two-bone chains (the channels 11, 13, 4 and
 * 6) solved and turned (their 8 fraction bits). */
void CModuleMr3::SolveChains(Anim *anim, int chains) {
  int chain11 = chains & RaceEntry::CHAIN_CHANNEL_11;
  int chain13, chain4, chain6;

  if (chain11) {
    anim->m_chans[11].m_ikPos.Set(anim->m_chans[11].m_pos);
    anim->m_chans[12].m_ikPos.Set(anim->m_chans[12].m_pos);
    anim->m_chans[27].m_ikPos.Set(anim->m_chans[17].m_pos);
  }
  chain13 = chains & RaceEntry::CHAIN_CHANNEL_13;
  if (chain13) {
    anim->m_chans[13].m_ikPos.Set(anim->m_chans[13].m_pos);
    anim->m_chans[14].m_ikPos.Set(anim->m_chans[14].m_pos);
    anim->m_chans[28].m_ikPos.Set(anim->m_chans[18].m_pos);
  }
  chain4 = chains & RaceEntry::CHAIN_CHANNEL_4;
  if (chain4) {
    anim->m_chans[4].m_ikPos.Set(anim->m_chans[4].m_pos);
    anim->m_chans[5].m_ikPos.Set(anim->m_chans[5].m_pos);
    anim->m_chans[29].m_ikPos.Set(anim->m_chans[19].m_pos);
  }
  chain6 = chains & RaceEntry::CHAIN_CHANNEL_6;
  if (chain6) {
    anim->m_chans[6].m_ikPos.Set(anim->m_chans[6].m_pos);
    anim->m_chans[7].m_ikPos.Set(anim->m_chans[7].m_pos);
    anim->m_chans[30].m_ikPos.Set(anim->m_chans[20].m_pos);
  }
  gAnimIkStage = 1; // solving
  if (chain11) {
    anim->m_chans[11].IkSolveTwoBones(8);
  }
  if (chain13) {
    anim->m_chans[13].IkSolveTwoBones(8);
  }
  if (chain4) {
    anim->m_chans[4].IkSolveTwoBones(8);
  }
  if (chain6) {
    anim->m_chans[6].IkSolveTwoBones(8);
  }
  if (chain11) {
    anim->m_chans[11].IkTurnTwoBones(8);
  }
  if (chain13) {
    anim->m_chans[13].IkTurnTwoBones(8);
  }
  if (chain4) {
    anim->m_chans[4].IkTurnTwoBones(8);
  }
  if (chain6) {
    anim->m_chans[6].IkTurnTwoBones(8);
  }
  gAnimIkStage = 2; // solved
}

// Through the array's address (m_faces[s] written in place computes the
// selection's offset first: 3 of CModuleMr3::BikeDraw's instructions differ)
inline FaceAnim *Mr3BikeModels::Faces(int selection) {
  FaceAnim(*faces)[2] = m_faces;

  return faces[selection];
}

/* A bike drawn: its animation through its pointer to member (twice with a
 * shadow), or its model alone. */
void CModuleMr3::BikeDraw(int index, RaceEntry *entry, Camera *eye,
                          Camera *prev, int detail, int draw) {
  int drawn = 1;
  Anim *anim = &entry->m_anim;
  int grid, number, kind, lod;

  gAnimDrawByKind[1] = m_replaying ? &Anim::DrawKind1Lit : &Anim::DrawKind1;
  grid = entry->m_grid & (RACE_GRID_PLACES - 1);
  number = entry->m_number;
  kind = entry->KindField();
  lod = 0;
  if (kind == RaceEntry::KIND_GHOST) {
    Race *race;

    race = m_race;
    drawn = 0;
    if (entry == race->EntryAt(race->m_ghostEntries[0])) {
      // its mode RaceEntry::MODE_ARRIVED, the same 3 as its kind
      if (s_ghostReplay.HasFrames() || entry->m_flagBytes[1] == kind) {
        race = m_race;
        if ((race->m_mode & Race::MODE_TIME_ATTACK) ||
            (race->m_mode == Race::MODE_TRAINING_SHADOW &&
             race->EntryAt(race->m_humanEntries[0])->m_lap >= 0)) {
          drawn = 1;
        }
      }
    }
  }
  if (drawn) {
    Matrix modelView, model, view;
    Vector3 offset;

    model = *entry->BikeObject()->m_matp;
    view = eye->m_view;
    view.Mul(&model, &modelView);
    {
      Vector3 *modelTrans, *viewTrans;

      modelTrans = model.Trans();
      viewTrans = view.Trans();
      offset.SetDiffLoadsFirst(modelTrans, viewTrans);
    }
    offset.RotateGte(modelView.Trans());
    modelView.Trans()->MulFix(ONE / 16);
    if (entry->KindField() == RaceEntry::KIND_PLAYER) {
      if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
        detail = DETAIL_NEAR;
      } else {
        detail = DETAIL_NEAREST;
      }
    }
    // DETAIL_NEAR or DETAIL_NEAREST
    if ((unsigned int)(detail - DETAIL_NEAR) <= DETAIL_NEAREST - DETAIL_NEAR) {
      int selection = detail == DETAIL_NEAR;

      anim->SetModel(m_lods->m_models[lod][selection]);
      m_lods->Faces(selection)->SetFrames(number, grid);
      anim->m_clutAdd = grid;
      model.Identity();
      anim->PoseMatrices(&model);
      if (!prev) {
        anim->Positions();
        if (entry->m_chains) {
          SolveChains(anim, entry->m_chains);
        }
      }
      if (draw) {
        EnvMap *envMap;
        int surface;
        int colour = RGB(0x80, 0x80, 0x80);

        // The colour by the rear wheel's surface (of its low 3 bits: what 6
        // and 7 are isn't known) on the speed and dragster tracks; surface
        // then holds the map's texture index, Vrm::s_table's 0x9E (one
        // variable for both: the 0x9E then takes $a0 and the texture $v1, as
        // the original's)
        if ((unsigned int)(m_race->m_trackKind - Race::TRACK_SPEED) < 2) {
          surface =
              ((MotoBase *)entry->m_bike)->RearSurface() & COLL_SURFACE_MASK;
          switch (surface) {
          case CollFace::SURFACE_SHADED_LIGHT:
            colour = RGB(0x7E, 0x79, 0x6A);
            break;
          case CollFace::SURFACE_SHADED:
            colour = RGB(0x7C, 0x6A, 0x34);
            break;
          }
        }
        anim->m_color = colour;
        surface = 0x9E;
        gEnvMap.m_index = surface;
        gEnvMap.m_texture = (VrmTexture *)Vrm::s_table[surface];
        envMap = &gEnvMap;
        if (m_replaying) {
          gEnvMap.m_model = entry->BikeObject()->m_matp;
          envMap->SetMatrix();
        }
        if (anim->m_twoPass) {
          anim->m_mask = Anim::PASS_BIKE;
          {
            Matrix *matrix = &modelView;
            (anim->*anim->m_draw)(matrix);
          }
          {
            Matrix *matrix = &modelView;

            model = entry->m_crash.m_riderMatrix;
            view = eye->m_view;
            view.Mul(&model, matrix);
            {
              Vector3 *modelTrans, *viewTrans;

              modelTrans = model.Trans();
              viewTrans = view.Trans();
              offset.SetDiffLoadsFirst(modelTrans, viewTrans);
            }
            offset.RotateGte(matrix->Trans());
            matrix->Trans()->MulFix(ONE / 16);
            if (m_replaying) {
              envMap->m_model = &model;
              envMap->SetMatrix();
            }
            anim->m_mask = Anim::PASS_RIDER;
            (anim->*anim->m_draw)(matrix);
          }
        } else {
          anim->m_mask = Anim::PASS_ALL;
          {
            Matrix *matrix = &modelView;
            (anim->*anim->m_draw)(matrix);
          }
        }
      }
    } else {
      int lodIndex;
      int colour = RGB(0x80, 0x80, 0x80);
      Cobjet *object;

      gModelInScratch = 0;
      lodIndex =
          lod * 2 + detail; // the object's lods: two (the far ones) by detail
      if ((unsigned int)(m_race->m_trackKind - Race::TRACK_SPEED) < 2) {
        int surface =
            ((MotoBase *)entry->m_bike)->RearSurface() & COLL_SURFACE_MASK;

        switch (surface) {
        case CollFace::SURFACE_SHADED_LIGHT:
          colour = RGB(0x7E, 0x79, 0x6A);
          break;
        case CollFace::SURFACE_SHADED:
          colour = RGB(0x7C, 0x6A, 0x34);
          break;
        }
      }
      entry->BikeObject()->m_color = colour;
      entry->BikeObject()->m_palette = grid;
      object = entry->BikeObject();
      gModelPalette = object->m_palette << 24;
      gModels->m_items[object->m_lods[lodIndex]]->Draw(object->m_matp);
    }
  }
}

// The pose's root position, widened (built in the caller's temporary, so the
// shift's result goes straight into a fresh vector in the first slot)
inline Vector3 Pose::RootPosition() return root {
  m_positions[2].ToVector(root);
}

/* A bike's crash steps. The crash state is re-read through its byte field (its
 * sign extension), the shape's position copied field by field, the translation
 * set through an inline taking the matrix (offsets from it in $s0), and the
 * timeline's address in a local before the first call. No do { } while (0)
 * around the +=: its loop note made the copy's first insn a barrier, so the
 * load of riderPos.vx couldn't take &p->m_328's addiu into its delay slot.
 * The vectors are block-local: the first block's pos and oldRoot share slot 0,
 * each built in place without its address in a register. */
void RaceEntry::CrashStep(CollSurface *surface) {
  int done = 0;

  if (m_crashStart) {
    m_crashing = CRASHING_FALLING;
    CrashStart();
  }
  if (m_crashing) {
    m_crash.Step(surface);
    m_crash.GetMatrix(m_bike->m_matp);
    m_bike->m_lastPos.Set(m_bike->m_pos);
    {
      MotoBase *bike = m_bike;

      Matrix *matrix = bike->m_matp;
      Vector3 pos;
      int tx = matrix->t[0];
      int ty = matrix->t[1];
      int tz = matrix->t[2];

      pos.vx = tx;
      pos.vy = ty;
      pos.vz = tz;
      bike->m_pos.Set(pos);
    }
    if (!m_player.m_on || m_crashing == CRASHING_LANDED || m_crash.m_hit) {
      s8 *nextTracks = m_crash.m_nextTracks;

      m_crash.m_hit = 0;
      if (nextTracks) {
        int track = TRACK_NONE;

        if (*nextTracks != CRASH_TRACKS_END) {
          track = *nextTracks;
          m_crash.m_nextTracks = nextTracks + 1;
        }
        if (m_crashing == CRASHING_FIRST_TRACK) {
          m_crashing = CRASHING_NEXT_TRACKS;
        }
        if (m_crashing == CRASHING_LANDED) {
          Pose *pose = &m_player.m_pose;
          u8 *player;

          m_crashing = CRASHING_FIRST_TRACK;
          player = (u8 *)&m_player;
          Vector3 oldRoot = pose->RootPosition()
                            << 12 - m_anim.m_model->m_shift;
          Vector3 newRoot, riderPos;

          ((AnimTrackPlayer *)player)
              ->Start(m_riderTracks[track], gTimer.m_gameTime, 0);
          ((AnimTrackPlayer *)player)->Play(gTimer.m_gameTime);
          m_curPose = pose;
          pose->m_positions[2].ToVector(riderPos);
          new (&newRoot) Vector3(riderPos << 12 - m_anim.m_model->m_shift);
          Vector3 rootMove = -newRoot + oldRoot;
          m_crash.m_riderMatrix.Rotate(&rootMove, &riderPos);
          riderPos += *m_crash.m_riderMatrix.Trans();
          m_crash.m_riderPos.Set(riderPos);
          m_crash.m_riderMatrix.SetTrans(m_crash.m_riderPos);
          m_anim.SetAnglesListed(m_curPose, RACE_ENTRY_RIDER_PARTS,
                                 gRiderPartIds);
          m_anim.m_chans[2].m_offset.Set(0, 0, 0);
        } else if (track >= 0) {
          m_player.Start(m_riderTracks[track], gTimer.m_gameTime,
                         m_crash.m_owner->m_curPose);
        } else {
          done = 1;
        }
      }
    }
  }
  if (done) {
    m_crashing = CRASHING_NONE;
    m_crashDone = 1;
  }
}

void RaceEntry::CrashStart() {
  MotoBase *bike;

  m_crashPosKept = 0;
  m_cockpitViewSaved = m_cockpitView;
  m_cockpitView = 0;
  m_eyeViewSaved = m_eyeView;
  m_eyeView = 0;
  bike = m_bike;
  m_crash.Start(&bike->m_baseVelocity, bike->m_bodyColl, bike->m_onGround, this,
                &m_crashAngles);
  m_trickTime = 0;
}

// The bike back on the track: at its start in a trial, else on
// the camera's track at its point, turned along it
void RaceEntry::CrashEnd() {
  MotoBase *bike;
  int placed;

  m_crashPosKept = 0;
  m_cockpitView = m_cockpitViewSaved;
  m_eyeView = m_eyeViewSaved;
  m_crash.End();
  bike = m_bike;
  if (bike->m_human) {
    CModuleMr3 *module = gRace;

    placed = 0;
    if (module->m_race->m_settings->m_discipline ==
        RaceSettings::DISCIPLINE_TRIAL) {
      bike->m_pos.Set(m_startPos);
      m_bike->m_angles = m_startAngles;
      if (!m_checkpoint) {
        ((CobjetMotoHumain *)bike)->m_runEndArmed = 0;
      }
    } else if (module) {
      Track *track = module->m_track;

      if (track && track->HasGates() && track->m_listCount) {
        int gate = bike->m_racePos.m_pt1;
        int section = bike->m_racePos.m_sec1;

        if (!gate && section == 1) {
          gate = 1;
        }
        if (gate >= 0) {
          TrackGateList *gateList = &track->m_lists[section];
          Vector3 gatePos, direction, otherPos, fromLast, toNext;

          gatePos = gateList->m_gates[gate].m_pos;
          m_bike->m_pos.Set(gatePos);
          placed = 1;
          if (gate > 0) {
            otherPos = gateList->m_gates[gate - 1].m_pos;
            fromLast.SetDiff(gatePos, otherPos);
            direction.Set(fromLast);
          } else if (!gate) {
            otherPos = gateList->m_gates[1].m_pos;
            toNext.SetDiff(otherPos, gatePos);
            direction.Set(toNext);
          }
          direction.Normalize();
          // the other players' bikes beside it, 1.5 (4.12) apart
          if (m_playerIndex) {
            Vector3 *halfOffset = &fromLast;

            otherPos.vy = 0;
            otherPos.vx = direction.vz;
            otherPos.vz = -direction.vx;
            Vector3 offset = (m_playerIndex * 3) * otherPos;
            halfOffset->SetDiv(offset, 2);
            otherPos.Set(fromLast);
            m_bike->m_pos += otherPos;
          }
          {
            int heading = gAcosTable[(direction.vz + ONE) >> 1];

            if (direction.vx < 0) {
              heading = -heading;
            }
            m_bike->m_angles.vx = 0;
            m_bike->m_angles.vy = heading;
            m_bike->m_angles.vz = 0;
          }
        }
      }
    }
    ((CobjetMotoHumain *)bike)->PutBack();
    if (placed && gRace) {
      m_bike->m_justPlaced = 1;
    }
  } else {
    ((MotoAi *)bike)->PutBack();
    ((MotoAi *)bike)->ResetMotion();
  }
  Reset();
}

void RaceEntry::ClearHits() { m_hits = 0; }

void RaceEntry::AddHit(int entry) { m_hits |= 1 << entry; }

int RaceEntry::HasHits() { return m_hits != 0; }

/* The first bit waiting, cleared with the others; -1 if none. It tests
 * bit 0 every time round: the original's. */
int RaceEntry::TakeHit() {
  int hit = -1;
  int i;

  if (m_hits) {
    for (i = 0; i < RACE_ENTRY_HIT_BITS; i++) {
      if (m_hits & 1) {
        hit = i;
        m_hits = 0;
        break;
      }
    }
  }
  return hit;
}

/* Two bikes' models hitting: their speeds along the line between them traded
 * (other, the other bike's model, may be null: a wall), cut when they're fast,
 * and each pushed. The struct copies are the original's mix: Vector3::Set where
 * its loads go to $v0-$a3, plain assignments (block moves through $t2-$t5) for
 * the others. hit's 0 is set after the first cross product, and along's address
 * is taken into alongRef after the first dot product, so it's in $s1 before the
 * call. */
void RaceEntry::Bump(Vector3 *at, Vector3 *push, MotoBase *other) {
  Vector3 velocity;      // 0x10
  Vector3 sum;           // 0x20
  Vector3 normal;        // 0x30
  Vector3 newVelocity;   // 0x40
  Vector3 otherVelocity; // 0x50
  Vector3 along;         // 0x60
  Vector3 step;          // 0x70
  Vector3 pushStep;      // 0x80
  Vector3 otherStep;     // 0x90
  MotoBase *bike;
  int hit;
  int otherHit;
  int speed;
  int otherSpeed;
  int amount;
  int speedDiff;
  Vector3 *alongRef;

  bike = m_bike;
  velocity.Set(bike->m_baseVelocity);
  newVelocity.SetSum(velocity, *push);
  hit = 0;
  sum.Set(newVelocity);
  normal.Set(newVelocity);
  // built in place into a (a.SetPerpY(d), an inline, gives &a a register)
  new (&newVelocity) Vector3(normal.PerpY());
  normal.Set(newVelocity);
  normal.Normalize();
  amount = velocity.Dot(normal, 12);
  alongRef = &along;
  step.SetMul(-amount, normal);
  alongRef->SetDiv(step, ONE);
  newVelocity.Set(along);
  amount = push->Dot(normal, 12);
  pushStep.SetMul(-amount, normal);
  along.SetDiv(pushStep, ONE);
  otherVelocity.Set(along);
  along = sum;
  along.Normalize();
  speed = velocity.Dot(along, 12);
  otherSpeed = push->Dot(along, 12);
  otherHit = 0;
  speedDiff = speed - otherSpeed;
  if ((u32)(m_info->m_category - RACE_CATEGORY_ROAD) <
      RACE_CATEGORY_ROAD_COUNT) {
    if (speedDiff > METRES_PER_SECOND(8) && speedDiff > speed / 4) {
      hit = 1;
    } else if (speedDiff < -METRES_PER_SECOND(8) && speedDiff < -speed / 4) {
      otherHit = 1;
    }
  } else if (other) {
    if (bike->m_moveSpeed > METRES_PER_SECOND(8) ||
        other->m_moveSpeed > METRES_PER_SECOND(8)) {
      if ((speedDiff < 0 ? -speedDiff : speedDiff) > METRES_PER_SECOND(5)) {
        hit = 1;
        otherHit = 1;
      }
    }
  }
  if (other) {
    if (bike->m_moveSpeed > METRES_PER_SECOND(10) ||
        other->m_moveSpeed > METRES_PER_SECOND(10)) {
      speedDiff /= 2;
    }
  }
  speed -= speedDiff;
  otherSpeed += speedDiff;
  amount = FIXED(2.0 / 3); // the speeds kept
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_SPEED ||
      gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_DRAGSTER) {
    amount = FIXED(0.875);
  }
  if (speedDiff > 0 && !hit) {
    speed = MULSHIFT(speed, amount, 12);
  } else if (speedDiff < 0 && !otherHit) {
    otherSpeed = MULSHIFT(otherSpeed, amount, 12);
  }
  if (otherSpeed < speed) {
    if (speed < METRES_PER_SECOND(2)) {
      speed = METRES_PER_SECOND(2);
    }
  } else if (otherSpeed < METRES_PER_SECOND(2)) {
    otherSpeed = METRES_PER_SECOND(2);
  }
  if (other) {
    step.SetDiff(bike->m_pos, other->m_pos);
    step.Normalize();
    newVelocity += step;
    otherVelocity -= step;
  }
  step = along;
  step.MulFix(speed);
  otherStep = along;
  otherStep.MulFix(otherSpeed);
  newVelocity += step;
  otherVelocity += otherStep;
  if (bike->m_human == 0) {
    ((MotoAi *)bike)->SetHitVelocity(&newVelocity, hit);
  } else {
    ((CobjetMotoHumain *)bike)->SetHitVelocity(&newVelocity, hit);
  }
  if (other) {
    if (*(s8 *)&other->m_human == 0) {
      ((MotoAi *)other)->SetHitVelocity(&otherVelocity, otherHit);
    } else {
      ((CobjetMotoHumain *)other)->SetHitVelocity(&otherVelocity, otherHit);
    }
  }
}

/* Whether other is within width points around this one, on the same section
 * of the track. */
int RaceEntry::Near(RaceEntry *other, Track *track, int width) {
  int section;
  int point;
  int otherSection;
  int otherPoint;
  int pointCount;
  int from;
  int near = 0;
  MotoBase *otherBike = other->m_bike;

  m_bike->GetPlace(&section, &point);
  otherBike->GetPlace(&otherSection, &otherPoint);
  pointCount = track->m_lists[section].m_count;
  from = (point - width / 2 + pointCount) % pointCount;
  if (section == otherSection && otherPoint >= from) {
    near = otherPoint < from + width;
  }
  return near;
}

/* The four lists sorted, by its constructor (gAnimListsSorted's, the file's
 * static initializer's, under its sentry: -fconserve-space). */
struct AnimListsSort {
  AnimListsSort() {
    u32 i;

    for (i = 0; i < sizeof(gAnimSortLists) / sizeof(gAnimSortLists[0]); i++) {
      qsort(gAnimSortLists[i].m_list, gAnimSortLists[i].m_n, sizeof(int),
            IntCompare);
    }
  }
};

/* The lists of part indices (Anim::SetAnglesListed's), this file's .data
 * (0x800C751C), and the lists with their lengths, sorted by qsort. Only the
 * sort reads the first two (gSortedPartIds0, 1); gTrackPosePartIds is the part
 * a pose track eases. */
int gSortedPartIds0[6] = {0, 1, 21, 22, 23, 24};
int gSortedPartIds1[15] = {3, 10, 2, 8, 9, 4, 5, 6, 7, 11, 12, 13, 14, 15, 16};
int gRiderPartIds[RACE_ENTRY_RIDER_PARTS] = {0, 19, 20, 17, 18, 2,  3,  8,
                                             9, 10, 11, 13, 12, 14, 15, 16,
                                             4, 6,  5,  7,  27, 28, 29, 30};
int gTrackPosePartIds[1] = {1};
AnimChannelList gAnimSortLists[4] = {
    {gSortedPartIds0, sizeof(gSortedPartIds0) / sizeof(int)},
    {gSortedPartIds1, sizeof(gSortedPartIds1) / sizeof(int)},
    {gRiderPartIds, RACE_ENTRY_RIDER_PARTS},
    {gTrackPosePartIds, sizeof(gTrackPosePartIds) / sizeof(int)},
};

/* The file's last data (0x800C75F4): the poses its tricks start (chunk_17
 * reads them too), chunk_18's crash shapes (per kind of fall, the tracks of its
 * two halves, each to -1) and a format. The file ends with its static
 * initializer (gAnimListsSorted's): the three tables of speeds and the vtables
 * after are the next files' (chunk_41, chunk_42, the HUD's). */
s8 gCrashFallTrack[8] = {0x00, 0x06, 0x0C, 0x11, 0x0C, 0x06, 0x00, 0x00};
// clang-format off
s8 gFallRows[CRASH_FALL_KINDS][2][5] = {
    {{0x01, 0x02, CRASH_TRACKS_END, 0x00, 0x00}, {0x03, 0x04, 0x05, CRASH_TRACKS_END, 0x00}},
    {{0x07, 0x08, CRASH_TRACKS_END, 0x00, 0x00}, {0x09, 0x0A, 0x0B, CRASH_TRACKS_END, 0x00}},
    {{0x0D, 0x0E, CRASH_TRACKS_END, 0x00, 0x00}, {0x0F, 0x10, CRASH_TRACKS_END, 0x00, 0x00}},
    {{0x12, 0x13, CRASH_TRACKS_END, 0x00, 0x00}, {0x14, 0x15, 0x16, CRASH_TRACKS_END, 0x00}},
    {{0x0D, 0x0E, CRASH_TRACKS_END, 0x00, 0x00}, {0x0F, CRASH_TRACKS_END, 0x10, CRASH_TRACKS_END, 0x00}},
    {{0x07, 0x08, CRASH_TRACKS_END, 0x00, 0x00}, {0x09, 0x0A, CRASH_TRACKS_END, 0x00, 0x00}},
};
// clang-format on
char gTrickPointsFormat[] = "%s: %d PTS";

/* The file's .sbss (0x800CB410-0x800CB428; docs/data_map.md, ".bss"): the
 * file is built with -fconserve-space (the Makefile), so each is a common
 * symbol, the sorted lists' object (empty) built by GCC's static initializer
 * under its sentry (__sngAnimListsSorted); psylink allocated them in the order
 * of their names (maspsx_plus.py, "Commons"): gReplayIntroSkipFlag, a word
 * nothing reads, the sentry, the object, the chains' solve step
 * (CModuleMr3::SolveChains: 1 while it solves them, 2 after), a word nothing
 * reads. */
int gReplayIntroSkipFlag;
int gMotoUnusedLong;
int gAnimIkStage;
int gBikesUnused;
AnimListsSort gAnimListsSorted;
