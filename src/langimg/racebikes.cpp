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
    if ((entry->m_flags & (RaceEntry::FLAGS_KIND | RaceEntry::FLAG_RACING)) ==
        (RaceEntry::KIND_PLAYER << RaceEntry::KIND_SHIFT |
         RaceEntry::FLAG_RACING)) {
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
  u8 *map = m_bumps->m_maps[m_bumps->m_bySurface[surface & 7] & 7];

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
    if (entry == race->EntryAt(race->m_kind3Entries[0]) &&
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
            speed *= 1000; // per second, the frame's ms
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
    InputSetPortCount(2);
  } else {
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[1] != -1) {
      memset(&gMr3PadHandlers[1].m_digital, 0, sizeof(PadDigitalHandlers));
    }
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[3] != -1) {
      memset(&gMr3PadHandlers[1].m_analog, 0, sizeof(PadAnalogHandlers));
    }
    InputSetPortCount(1);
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
  for (i = 0; i < KEY_RING_SIZE; i++) {
    m_keys[i].m_key = 0;
    m_keys[i].m_pressed = 0;
    m_keys[i].m_releaseTime = 0;
  }
  for (i = 0; i < BikeComboTable::COMBO_COUNT; i++) {
    m_combos[i].m_entered = 0;
    m_combos[i].m_lastTime = -1;
    m_combos[i].m_lastPress = -1;
    m_combos[i].m_lastRelease = -1;
  }
  m_comboOutOfOrder = 0;
  m_axisEvent.cur = 0;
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
    BikeComboTable::COMBO_COUNT,
};
int IntCompare(const void *a, const void *b);
// the 24 parts a rider's poses set (Anim::SetPoseListed)
extern int gRiderPartIds[24];
extern int gTrackPosePartIds[1];
extern char gTrickPointsFormat[];

void BikeControls::NewFrame() {
  u16 lastBits = m_axisEvent.cur;

  m_axisEvent.cur = 0;
  m_axisEvent.pressed = 0;
  m_axisEvent.released = 0;
  m_axisEvent.val = 0;
  m_axisEvent.old = lastBits;
}

void BikeControls::Press(int bits, int value) {
  if (value == KEY_PRESSED) {
    m_axisEvent.cur |= bits;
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
        i = KEY_RING_SIZE - 1;
        record = &m_keys[KEY_RING_SIZE - 1];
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
      if (++m_newest >= KEY_RING_SIZE) {
        m_newest = 0;
      }
      if (++m_count > KEY_RING_SIZE) {
        m_count = KEY_RING_SIZE;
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
  for (i = BikeComboTable::COMBO_COUNT - 1; i >= 0; i--) {
    u32 entered = m_combos[i].m_entered;
    int key;
    int miss;

    if (entered >= BikeComboTable::COMBO_KEYS) {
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

      if (record && (record->m_releaseTime < 0 ||
                     record->m_releaseTime >= now - KEY_RELEASE_GRACE)) {
        ok = 1;
      }
      if (ok) {
        int pressed = record->m_pressed;

        if (m_combos[i].m_lastTime >= pressed) {
          ok = 0;
        }
        if (pressed < now - KEY_MAX_AGE) {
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
            before = KEY_RING_SIZE - 1;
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
    if (m_combos[i].m_entered && m_combos[i].m_lastTime < now - COMBO_TIMEOUT) {
      m_combos[i].m_entered = 0;
      m_combos[i].m_lastTime = -1;
      m_comboOutOfOrder &= ~(1 << i);
    }
  }
  if (best >= 0) {
    int j;
    int k;

    m_seqDone = best;
    for (j = 0; j < BikeComboTable::COMBO_COUNT; j++) {
      m_combos[j].m_entered = 0;
      m_combos[j].m_lastTime = now;
      m_combos[j].m_lastPress = -1;
      m_combos[j].m_lastRelease = -1;
    }
    m_comboOutOfOrder = 0;
    for (k = 0; k < KEY_RING_SIZE; k++) {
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

    for (j = 0; j < KEY_RING_SIZE; j++) {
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
        int down = event->cur & bit;

        if (down != (event->old & bit)) {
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
    int value = event->val;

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
    int value = event->val;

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

  if (gGameState.m_demo && event->cur) {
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
    padCopy.val = 0;
    padCopy.cur = event->cur;
    padCopy.old = event->old;
    padCopy.cur &= ~BikeControls::PAD_L2;
    padCopy.old &= ~BikeControls::PAD_L2;
    // The copy without L2 (the horn's) is never used: the pad goes on as it is
    controls->Buttons(event);
    controls->Combos();
  }
}

void PadHandlers::Up(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    BikeControls *controls = &module->m_controls[*player];
    int value = event->val;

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
    int value = event->val;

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
    int value = event->val;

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
    int value = event->val;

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
    int value = event->val;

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
    int value = event->val;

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
    int value = event->val;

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
    int value = event->val;

    controls->Press(BikeControls::PAD_CIRCLE, value);
    // 0xFE: another of the pad layer's values, meaning unclear
    controls->m_rearView = value == 0xFE || value == BikeControls::KEY_PRESSED;
  }
}

void PadHandlers::View(Ev *event, CModuleMr3 *module, int *player) {
  if (module) {
    int index = *player;
    int value = event->val;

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
    int value = event->val;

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
    int axis = event->val;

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
    int axis = event->val;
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
    int axis = event->val;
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
  if (module && event->val == BikeControls::KEY_PRESSED) {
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
    if (event->val == 0) { // unplugged
      memset(&press, 0, sizeof(press));
      press.val = BikeControls::KEY_PRESSED;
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

/* A bike's animation each frame: its pose, a crash's and a trick's clips, the
 * trick's name shown (never: show stays 0, but the original keeps the block),
 * then the pose's next step. The clip table, the font's name and
 * gTrackPosePartIds through small aliases, one la each as the original's. */
void RaceEntry::Animate(Pose *p) {
  BikeControls *e = (BikeControls *)m_controls;
  u32 now = gTimer.m_gameTime;
  int show;
  int none;
  int still;
  Vector3 v;
  char buf[0x80];
  Anim *l = &m_anim;
  AnimTrackPlayer *pl;

  l->SetPoseListed(&p[8], 0x18, gRiderPartIds);
  m_chains = 0;
  if (now - m_neighbourTime < 250) {
    if (m_neighbourTurnPositive) {
      m_rider.SetNeighbourTurn(0x320);
    } else {
      m_rider.SetNeighbourTurn(-0x320);
    }
  } else {
    m_rider.SetNeighbourTurn(0);
  }
  show = 0;
  still = m_bike->m_onGround;
  if (!still) {
    m_airFrames++;
  }
  if (m_putBack) {
    m_curPose = &p[1];
  }
  if (m_crashAsk > 0) {
    MotoBase *d = m_bike;

    m_crashAsk = 0;
    v = d->m_baseVelocity;
    if (d->m_human) {
      ((CobjetMotoHumain *)d)->Crash(0);
    } else {
      ((MotoAi *)d)->Crash();
    }
    m_rider.m_poseSet = 0;
  } else {
    none = -1;
    if ((u8)(m_crashAsk + 4) < 4) {
      if (!m_crashing) {
        MotoBase *d;

        m_crash.m_velocity.Set(m_bike->m_baseVelocity);
        if ((u8)(m_crashAsk + 2) < 2) {
          m_crashAsk = 2;
          if (still & 1) {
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
        } else if (m_crashAsk == -3) {
          m_crashAsk = 2;
          m_crash.m_fall = CrashBody::FALL_THROWN;
          m_player.Start(m_riderTracks[gCrashFallTrack[CrashBody::FALL_THROWN]],
                         now, m_curPose);
          m_crash.m_nextTracks = 0;
        } else if (m_crashAsk == -4) {
          m_crashAsk = 2;
          if (m_bike->m_angles.vz <= 0) {
            m_crash.m_fall = CrashBody::FALL_SLIDE_OTHER;
          } else {
            m_crash.m_fall = CrashBody::FALL_SLIDE;
          }
          m_player.Start(m_riderTracks[gCrashFallTrack[m_crash.m_fall]], now,
                         m_curPose);
          m_crash.m_nextTracks = 0;
        }
        d = m_bike;
        m_crashAsk = 0;
        if (d->m_human) {
          ((CobjetMotoHumain *)d)->Crash(0);
        } else {
          ((MotoAi *)d)->Crash();
        }
        m_rider.m_poseSet = 0;
        if (!m_player.m_on) {
          m_crashAsk = 0;
        }
      } else {
        m_crashAsk = 0;
      }
    } else {
      int k = m_startTrack;

      if (k != none) {
        pl = &m_player;
        if (!m_player.m_on) {
          pl->Start(m_riderTracks[k], now, m_curPose);
        }
        m_startTrack = none;
      } else if (e) {
        if (m_trickState) {
          e->m_seqDone = k;
        } else {
          if (e->m_seqDone != k) {
            if (e->m_seqDone < m_riderTrackCount - FIRST_TRICK_TRACK) {
              m_trick = e->m_seqDone + FIRST_TRICK_TRACK;
              if (!still && !m_trickTime) {
                if (m_index != k && TrickMsg::Get()) {
                  TrickMsg::Get()->Show(m_index, m_trick - FIRST_TRICK_TRACK);
                }
                m_trickTime = gTimer.m_gameTime;
              }
            }
            e->m_seqDone = -1;
          }
          if (still) {
            m_trickTime = 0;
            m_landTime = now;
          } else if (m_trickTime && m_landTime + 100 < now) {
            m_player.Start(m_riderTracks[m_trick], now, m_curPose);
            m_trickState = TRICK_PLAYING;
            m_trickSfx = 0;
            gRace->m_cameras[m_index]->m_swingState = Camera::SWING_TRICK;
          }
        }
      }
    }
  }
  pl = &m_player;
  if (show && m_riderTrackCount > FIRST_TRICK_TRACK &&
      m_trick >= FIRST_TRICK_TRACK) {
    // the tricks from 26 on have messages
    TrickName *t = &gTrickMessages[m_trick - FIRST_TRICK_TRACK];

    if (t->m_name) {
      int id;
      Screen *f;
      HudText *x;

      if (m_trickText) {
        m_trickText->m_life = 1;
      }
      id = gRace->m_hudScreen[0];
      f = (&gDisplayTable.GetDisplay(gRace->m_display)->m_screens)->Get(id);
      sprintf(buf, gTrickPointsFormat, t->m_name, t->m_score);
      {
        int fx = f->m_cx;
        int fy = f->m_bottom - 10;

        x = gHudVisibleList->AddText(id, buf, fx, fy, -1, 0);
      }
      if (x) {
        x->m_life = 1000;
        x->m_align = Font::ANCHOR_X_MIDDLE | Font::ANCHOR_Y_BOTTOM;
        x->m_font = 0x13;
        m_trickText = x;
      }
      show = 0;
    }
  }
  if (m_player.m_on) {
    int done;

    pl->Play(now);
    m_curPose = &m_player.m_pose; // the pose the track plays
    ((Anim *)l)->EasePoseListed(m_curPose, 1, gTrackPosePartIds);
    m_chains = pl->m_track->m_sound;
    done = !m_player.m_on;
    if (m_trickState) {
      TrickName *t = &gTrickMessages[m_trick - FIRST_TRICK_TRACK];
      u32 start = pl->m_start;
      u32 len = pl->m_track->m_length;
      u32 el = now - start; // before the still test: the branch's delay slot

      if (!still) {
        if (el > len >> 1 && !m_trickSfx) {
          Sfx::Play(t->m_sfx, 0x7F);
          m_trickSfx = 1;
        }
        if (done) {
          m_trickPoints = t->m_score;
          if (m_index != -1 && TrickMsg::Get()) {
            TrickMsg::Get()->SetState(m_index, TrickMsg::STATE_SCORED, 2000,
                                      m_trickPoints);
          }
        }
      } else {
        u32 q = len >> 2;
        u32 a = start + q;
        u32 end = start + len - q;

        if (a < now && now < end) {
          done = 1;
          m_player.m_on = 0;
          m_crashAsk = -1;
        }
        if (m_trickState == TRICK_PLAYING && now >= end) {
          int h = t->m_score >> 1;

          m_trickPoints = h;
          if (m_index != -1 && TrickMsg::Get()) {
            TrickMsg::Get()->SetState(m_index, TrickMsg::STATE_HALF_SCORED,
                                      2000, h);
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
  } else if ((int)(m_flags << 26) >> 27 == 1) {
    if (m_rider.m_poseSet || !m_curPose) {
      if (m_crashing) {
        m_curPose = &p[1];
      } else {
        int k = m_info->m_category;

        if ((u32)(k - 5) < 2) {
          m_rider.AnimFromInput(this, (Pose *)p);
        } else {
          m_rider.AnimRide(this, (Pose *)p, k != 1);
        }
        if (!m_crashAsk) {
          m_chains = 0xF;
        }
      }
    }
  } else {
    MotoBase *d = m_bike;
    int free = !d->m_far;

    if (free) {
      int k = m_info->m_category;

      if ((u32)(k - 5) < 2) {
        m_rider.AnimHold(this, (Pose *)p);
      } else {
        m_rider.AnimRide(this, (Pose *)p, k == 2);
        if (!m_crashAsk) {
          m_chains = 0xF;
        }
      }
    } else if (d->IsFar()) {
      m_curPose = &p[1];
    }
  }
  if (still) {
    m_airFrames = 0;
  }
  if (m_rider.m_poseSet) {
    ((Anim *)l)->EasePoseListed(m_curPose, 0x18, gRiderPartIds);
  } else {
    ((Anim *)l)->SetAnglesListed(m_curPose, 0x18, gRiderPartIds);
    m_rider.m_poseSet = 1;
  }
}

void RaceEntry::Restart() {
  Reset();
  m_putBack = 0;
  m_trickText = 0;
  m_trick = FIRST_TRICK_TRACK;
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
  Anim *l;
  AnimChannel *c;

  m_hidden = 0;
  m_neighbourTime = -10000;
  m_neighbourTurnPositive = 0;
  if (m_cockpit) {
    ((Cockpit *)m_cockpit)->Reset(this);
  }
  m_rider.Reset();
  m_rider.m_poseSet = 0;
  m_crashAsk = 0;
  m_crashStart = 0;
  m_crashing = 0;
  m_crashDone = 0;
  l = &m_anim;
  l->RiderChannel()->m_flags &= ~AnimChannel::FLAG_PARENT_MATRIX_SET;
  c = l->RiderChannel();
  if (!(c->m_flags & AnimChannel::FLAG_PARENT_MATRIX_SET)) {
    c->m_parentMat = c->m_parent ? c->m_parent->m_mat : 0;
  }
  l->m_twoPass = 0;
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
  m_smoke = -1;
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
void FaceAnim::SetFrame(int f) {
  int n = m_count;

  if (n) {
    int clut = 0;
    int uv;
    FaceAnimFace **p;
    FaceAnimUv *u;

    if (m_clutMoves) {
      clut = ((f >> 2) << 6) | (f & 3);
    }
    {
      int q, r, w, h;

      DIV(f, m_perRow);
      w = m_width;
      h = m_height;
      MFHI(r);
      MFLO(q);
      uv = (r * w) | ((q * h) << 8);
    }
    u = m_uvs;
    p = m_faces;
    for (; n != 0; n--) {
      FaceAnimFace *q = *p++;
      int u0 = u->m_uv0;
      int u1 = u->m_uv1;
      int u2 = u->m_uv3;
      int u3 = u->m_uv2;
      int c = u->m_clut;

      u0 += uv;
      u1 += uv;
      u2 += uv;
      u3 += uv;
      c += clut;
      q->m_clut = c;
      q->m_uv0 = u0;
      q->m_uv1 = u1;
      q->m_uv3 = u2;
      q->m_uv2 = u3;
      u++;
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
TrickName gTrickMessages[24] = {
    {gTrickSplitName, 100, -1, 0x100},
    {gTrickSplitXName, 150, -1, 0x100},
    {gTrickTailstandName, 100, -1, 0x100},
    {gTrickCuffedName, 150, -1, 0x100},
    {gTrickTwistName, 200, -1, 0x100},
    {gTrickBarneyName, 150, -1, 0x100},
    {gTrickAerialName, 100, -1, 0x100},
    {gTrickDoubleCanCanName, 300, -1, 0x100},
    {gTrickDoubleCanCanName, 300, -1, 0x100},
    {gTrickNacNacName, 350, -1, 0x100},
    {gTrickNacNacName, 350, -1, 0x100},
    {gTrickSupermanName, 500, -1, 0x100},
    {gTrickNothingName, 200, -1, 0x100},
    {gTrickWindsurfName, 300, -1, 0x100},
    {gTrickSaranWrapName, 200, -1, 0x100},
    {gTrickCliffhangerName, 500, -1, 0x100},
    {gTrickDoubleCandyBarName, 650, -1, 0x100},
    {gTrickFrontFenderGrabName, 100, -1, 0x100},
    {gTrickHellClickerName, 250, -1, 0x100},
    {gTrickLoopingName, 1600, -1, 0x100},
    {gTrickCordobesName, 1200, -1, 0x100},
    {gTrickStayingAliveName, 1400, -1, 0x100},
    {gTrickHartAttackName, 1000, -1, 0x100},
    {gTrickSupermanSeatGrabName, 1200, -1, 0x100},
};
// clang-format on
int gTrickMessageCount = 24; // the count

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
void FaceAnim::SetFrames(int f, int g) {
  SetFrame(f);
  this[1].SetFrame(g);
}

/* Entry i's bike's model parts set from the race's m_info. Its address is
 * written as the array's plus i: m_entries[i] adds the race's address to the
 * index, the original the other way round. */
void CModuleMr3::SetBikeLods(int i) {
  SetObjectLods((m_race->m_entries + i)->m_bike);
}

void CModuleMr3::SetObjectLods(Cobjet *c) {
  c->SetLodList(2, m_race->m_info->m_parts);
}

/* An object's n parts set from a list. */
void Cobjet::SetLodList(int n, int *parts) {
  int i;

  if (AllocLods(n)) {
    for (i = 0; i < n; i++) {
      m_lods[i] = parts[i];
    }
    m_flags &= ~0x12;
  }
}

// A vector of the model m at byte offset off

/* The wheels' and parts' positions for the flags (1, 2, 4, 8) kept for the
 * next frame, then the parts' two-bone chains (the channels 11, 13, 4 and 6)
 * solved and turned. */
void CModuleMr3::SolveChains(Anim *o, int f) {
  int f1 = f & 1;
  int f2, f4, f8;

  if (f1) {
    o->m_chans[11].m_ikPos.Set(o->m_chans[11].m_pos);
    o->m_chans[12].m_ikPos.Set(o->m_chans[12].m_pos);
    o->m_chans[27].m_ikPos.Set(o->m_chans[17].m_pos);
  }
  f2 = f & 2;
  if (f2) {
    o->m_chans[13].m_ikPos.Set(o->m_chans[13].m_pos);
    o->m_chans[14].m_ikPos.Set(o->m_chans[14].m_pos);
    o->m_chans[28].m_ikPos.Set(o->m_chans[18].m_pos);
  }
  f4 = f & 4;
  if (f4) {
    o->m_chans[4].m_ikPos.Set(o->m_chans[4].m_pos);
    o->m_chans[5].m_ikPos.Set(o->m_chans[5].m_pos);
    o->m_chans[29].m_ikPos.Set(o->m_chans[19].m_pos);
  }
  f8 = f & 8;
  if (f8) {
    o->m_chans[6].m_ikPos.Set(o->m_chans[6].m_pos);
    o->m_chans[7].m_ikPos.Set(o->m_chans[7].m_pos);
    o->m_chans[30].m_ikPos.Set(o->m_chans[20].m_pos);
  }
  gAnimIkStage = 1;
  if (f1) {
    o->m_chans[11].IkSolveTwoBones(8);
  }
  if (f2) {
    o->m_chans[13].IkSolveTwoBones(8);
  }
  if (f4) {
    o->m_chans[4].IkSolveTwoBones(8);
  }
  if (f8) {
    o->m_chans[6].IkSolveTwoBones(8);
  }
  if (f1) {
    o->m_chans[11].IkTurnTwoBones(8);
  }
  if (f2) {
    o->m_chans[13].IkTurnTwoBones(8);
  }
  if (f4) {
    o->m_chans[4].IkTurnTwoBones(8);
  }
  if (f8) {
    o->m_chans[6].IkTurnTwoBones(8);
  }
  gAnimIkStage = 2;
}

// a - b, all six loads first
inline Vector3 *Vector3::SetDiffLoadsFirst(Vector3 *a, Vector3 *b) {
  long ax = a->vx;
  long ay = a->vy;
  long az = a->vz;
  long bx = b->vx;
  long by = b->vy;
  long bz = b->vz;

  ax -= bx;
  ay -= by;
  az -= bz;
  vx = ax;
  vy = ay;
  vz = az;
  return this;
}

// Through the array's address (m_faces[s] written in place computes the
// selection's offset first: 3 of CModuleMr3::BikeDraw's instructions differ)
inline FaceAnim *Mr3BikeModels::Faces(int s) {
  FaceAnim(*a)[2] = m_faces;

  return a[s];
}

/* A bike drawn: its animation through its pointer to member (twice with a
 * shadow), or its model alone. */
void CModuleMr3::BikeDraw(int x, RaceEntry *b, Camera *eye, Camera *prev,
                          int mode, int draw) {
  int on = 1;
  Anim *a = &b->m_anim;
  int f, n, kind, lod;

  gAnimDrawByKind[1] = m_replaying ? &Anim::DrawKind1Lit : &Anim::DrawKind1;
  f = b->m_grid & 7;
  n = b->m_number;
  kind = b->KindField();
  lod = 0;
  if (kind == 3) {
    Race *r;

    r = m_race;
    on = 0;
    if (b == r->EntryAt(r->m_kind3Entries[0])) {
      if (s_ghostReplay.HasFrames() || b->m_flagBytes[1] == kind) {
        r = m_race;
        if ((r->m_mode & Race::MODE_TIME_ATTACK) ||
            (r->m_mode == Race::MODE_TRAINING_SHADOW &&
             r->EntryAt(r->m_humanEntries[0])->m_lap >= 0)) {
          on = 1;
        }
      }
    }
  }
  if (on) {
    Matrix out, r1, m6;
    Vector3 d;

    r1 = *b->BikeObject()->m_matp;
    m6 = eye->m_view;
    m6.Mul(&r1, &out);
    {
      Vector3 *mt, *et;

      mt = (Vector3 *)r1.t;
      et = (Vector3 *)m6.t;
      d.SetDiffLoadsFirst(mt, et);
    }
    d.RotateGte((Vector3 *)out.t);
    ((Vector3 *)out.t)->MulFix(0x100);
    if (b->KindField() == RaceEntry::KIND_PLAYER) {
      if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
        mode = 2;
      } else {
        mode = 3;
      }
    }
    if ((unsigned int)(mode - 2) < 2) {
      int sel = mode == 2;

      a->SetModel(m_lods->m_models[lod][sel]);
      m_lods->Faces(sel)->SetFrames(n, f);
      a->m_clutAdd = f;
      r1.Identity();
      a->PoseMatrices(&r1);
      if (!prev) {
        a->Positions();
        if (b->m_chains) {
          SolveChains(a, b->m_chains);
        }
      }
      if (draw) {
        EnvMap *spr;
        int k;
        int c = 0x808080;

        // The colour by the rear wheel's surface on the tracks of kinds 5
        // and 6; k, the surface, then holds the map's texture index (one
        // variable for both: the 0x9E then takes $a0 and the texture $v1, as
        // the original's)
        if ((unsigned int)(m_race->m_trackKind - Race::TRACK_SPEED) < 2) {
          k = ((MotoBase *)b->m_bike)->RearSurface() & 7;
          switch (k) {
          case 7:
            c = 0x6A797E;
            break;
          case 6:
            c = 0x346A7C;
            break;
          }
        }
        a->m_color = c;
        k = 0x9E;
        gEnvMap.m_index = k;
        gEnvMap.m_texture = (VrmTexture *)Vrm::s_table[k];
        spr = &gEnvMap;
        if (m_replaying) {
          gEnvMap.m_model = b->BikeObject()->m_matp;
          spr->SetMatrix();
        }
        if (a->m_twoPass) {
          a->m_mask = 1;
          {
            Matrix *po = &out;
            (a->*a->m_draw)(po);
          }
          {
            Matrix *po = &out;

            r1 = b->m_crash.m_riderMatrix;
            m6 = eye->m_view;
            m6.Mul(&r1, po);
            {
              Vector3 *mt, *et;

              mt = (Vector3 *)r1.t;
              et = (Vector3 *)m6.t;
              d.SetDiffLoadsFirst(mt, et);
            }
            d.RotateGte((Vector3 *)po->t);
            ((Vector3 *)po->t)->MulFix(0x100);
            if (m_replaying) {
              spr->m_model = &r1;
              spr->SetMatrix();
            }
            a->m_mask = 2;
            (a->*a->m_draw)(po);
          }
        } else {
          a->m_mask = 0;
          {
            Matrix *po = &out;
            (a->*a->m_draw)(po);
          }
        }
      }
    } else {
      int i;
      int c = 0x808080;
      Cobjet *o;

      gModelInScratch = 0;
      i = lod * 2 + mode;
      if ((unsigned int)(m_race->m_trackKind - Race::TRACK_SPEED) < 2) {
        int k = ((MotoBase *)b->m_bike)->RearSurface() & 7;

        switch (k) {
        case 7:
          c = 0x6A797E;
          break;
        case 6:
          c = 0x346A7C;
          break;
        }
      }
      b->BikeObject()->m_color = c;
      b->BikeObject()->m_palette = f;
      o = b->BikeObject();
      gModelPalette = o->m_palette << 24;
      gModels->m_items[o->m_lods[i]]->Draw(o->m_matp);
    }
  }
}

// The pose's root position, widened (built in the caller's temporary, so the
// shift's result goes straight into a fresh vector in the first slot)
inline Vector3 Pose::RootPosition() return d { m_positions[2].ToVector(d); }

/* A bike's crash steps. The crash state is re-read through its byte field (its
 * sign extension), the shape's position copied field by field, the translation
 * set through an inline taking the matrix (offsets from it in $s0), and the
 * timeline's address in a local before the first call. No do { } while (0)
 * around VecAdd: its loop note made the copy's first insn a barrier, so the
 * load of w.vx couldn't take &p->m_328's addiu into its delay slot. The
 * vectors are block-local: the first block's t and the rider's t share slot 0,
 * each built in place without its address in a register. */
void RaceEntry::CrashStep(CollSurface *surface) {
  int done = 0;

  if (m_crashStart) {
    m_crashing = 1;
    CrashStart();
  }
  if (m_crashing) {
    m_crash.Step(surface);
    m_crash.GetMatrix(m_bike->m_matp);
    m_bike->m_lastPos.Set(m_bike->m_pos);
    {
      MotoBase *o = m_bike;

      Matrix *s = o->m_matp;
      Vector3 t;
      int tx = s->t[0];
      int ty = s->t[1];
      int tz = s->t[2];

      t.vx = tx;
      t.vy = ty;
      t.vz = tz;
      o->m_pos.Set(t);
    }
    if (!m_player.m_on || m_crashing == -1 || m_crash.m_hit) {
      s8 *q = m_crash.m_nextTracks;

      m_crash.m_hit = 0;
      if (q) {
        int k = -1;

        if (*q != -1) {
          k = *q;
          m_crash.m_nextTracks = q + 1;
        }
        if (m_crashing == -2) {
          m_crashing = -3;
        }
        if (m_crashing == -1) {
          Pose *sq = &m_player.m_pose;
          u8 *g;

          m_crashing = -2;
          g = (u8 *)&m_player;
          Vector3 t = sq->RootPosition() << 12 - m_anim.m_model->m_shift;
          Vector3 u, w;

          ((AnimTrackPlayer *)g)->Start(m_riderTracks[k], gTimer.m_gameTime, 0);
          ((AnimTrackPlayer *)g)->Play(gTimer.m_gameTime);
          m_curPose = sq;
          sq->m_positions[2].ToVector(w);
          new (&u) Vector3(w << 12 - m_anim.m_model->m_shift);
          Vector3 y = -u + t;
          m_crash.m_riderMatrix.Rotate(&y, &w);
          w += *((Vector3 *)m_crash.m_riderMatrix.t);
          m_crash.m_riderPos.Set(w);
          m_crash.m_riderMatrix.SetTrans(m_crash.m_riderPos);
          m_anim.SetAnglesListed(m_curPose, 0x18, gRiderPartIds);
          m_anim.m_chans[2].m_offset.Set(0, 0, 0);
        } else if (k >= 0) {
          m_player.Start(m_riderTracks[k], gTimer.m_gameTime,
                         m_crash.m_owner->m_curPose);
        } else {
          done = 1;
        }
      }
    }
  }
  if (done) {
    m_crashing = 0;
    m_crashDone = 1;
  }
}

void RaceEntry::CrashStart() {
  MotoBase *q;

  m_crashPosKept = 0;
  m_cockpitViewSaved = m_cockpitView;
  m_cockpitView = 0;
  m_eyeViewSaved = m_eyeView;
  m_eyeView = 0;
  q = m_bike;
  m_crash.Start(&q->m_baseVelocity, q->m_bodyColl, q->m_onGround, this,
                &m_crashAngles);
  m_trickTime = 0;
}

// The bike back on the track: at its start in the race's state 5, else on
// the camera's track at its point, turned along it
void RaceEntry::CrashEnd() {
  MotoBase *m;
  int ok;

  m_crashPosKept = 0;
  m_cockpitView = m_cockpitViewSaved;
  m_eyeView = m_eyeViewSaved;
  m_crash.End();
  m = m_bike;
  if (m->m_human) {
    CModuleMr3 *g = gRace;

    ok = 0;
    if (g->m_race->m_settings->m_discipline == RaceSettings::DISCIPLINE_TRIAL) {
      m->m_pos.Set(m_startPos);
      m_bike->m_angles = m_startAngles;
      if (!m_checkpoint) {
        ((CobjetMotoHumain *)m)->m_surface6Armed = 0;
      }
    } else if (g) {
      Track *c = g->m_track;

      if (c && c->HasGates() && c->m_listCount) {
        int k = m->m_racePos.m_pt1;
        int sg = m->m_racePos.m_sec1;

        if (!k && sg == 1) {
          k = 1;
        }
        if (k >= 0) {
          TrackGateList *e = &c->m_lists[sg];
          Vector3 v, d, q, t, t2;

          v = e->m_gates[k].m_pos;
          m_bike->m_pos.Set(v);
          ok = 1;
          if (k > 0) {
            q = e->m_gates[k - 1].m_pos;
            t.SetDiff(v, q);
            d.Set(t);
          } else if (!k) {
            q = e->m_gates[1].m_pos;
            t2.SetDiff(q, v);
            d.Set(t2);
          }
          d.Normalize();
          if (m_playerIndex) {
            Vector3 *pt = &t;

            q.vy = 0;
            q.vx = d.vz;
            q.vz = -d.vx;
            Vector3 r = (m_playerIndex * 3) * q;
            pt->SetDiv(r, 2);
            q.Set(t);
            m_bike->m_pos += q;
          }
          {
            int a = gAcosTable[(d.vz + 0x1000) >> 1];

            if (d.vx < 0) {
              a = -a;
            }
            m_bike->m_angles.vx = 0;
            m_bike->m_angles.vy = a;
            m_bike->m_angles.vz = 0;
          }
        }
      }
    }
    ((CobjetMotoHumain *)m)->PutBack();
    if (ok && gRace) {
      m_bike->m_justPlaced = 1;
    }
  } else {
    ((MotoAi *)m)->PutBack();
    ((MotoAi *)m)->ResetMotion();
  }
  Reset();
}

void RaceEntry::ClearHits() { m_hits = 0; }

void RaceEntry::AddHit(int b) { m_hits |= 1 << b; }

int RaceEntry::HasHits() { return m_hits != 0; }

/* The first bit waiting, cleared with the others; -1 if none. It tests
 * bit 0 every time round: the original's. */
int RaceEntry::TakeHit() {
  int r = -1;
  int i;

  if (m_hits) {
    for (i = 0; i < 8; i++) {
      if (m_hits & 1) {
        r = i;
        m_hits = 0;
        break;
      }
    }
  }
  return r;
}

/* Two bikes' models hitting: their speeds along the line between them traded
 * (o, the other bike's model, may be null: a wall), cut when they're fast, and
 * each pushed. The struct copies are the original's mix: Vector3::Set where its
 * loads go to $v0-$a3, plain assignments (block moves through $t2-$t5) for the
 * others. hit's 0 is set after the first cross product, and f's address is
 * taken into pf after the first dot product, so it's in $s1 before the call. */
void RaceEntry::Bump(Vector3 *p, Vector3 *q, MotoBase *o) {
  Vector3 u;  // 0x10
  Vector3 c;  // 0x20
  Vector3 d;  // 0x30
  Vector3 a;  // 0x40
  Vector3 h;  // 0x50
  Vector3 f;  // 0x60
  Vector3 e;  // 0x70
  Vector3 g;  // 0x80
  Vector3 g2; // 0x90
  MotoBase *m;
  int hit;
  int hit2;
  int s;
  int t;
  int k;
  int dv;
  Vector3 *pf;

  m = m_bike;
  u.Set(m->m_baseVelocity);
  a.SetSum(u, *q);
  hit = 0;
  c.Set(a);
  d.Set(a);
  // built in place into a (a.SetPerpY(d), an inline, gives &a a register)
  new (&a) Vector3(d.PerpY());
  d.Set(a);
  d.Normalize();
  k = u.Dot(d, 12);
  pf = &f;
  e.SetMul(-k, d);
  pf->SetDiv(e, 0x1000);
  a.Set(f);
  k = q->Dot(d, 12);
  g.SetMul(-k, d);
  f.SetDiv(g, 0x1000);
  h.Set(f);
  f = c;
  f.Normalize();
  s = u.Dot(f, 12);
  t = q->Dot(f, 12);
  hit2 = 0;
  dv = s - t;
  if ((u32)(m_info->m_category - 5) < 2) {
    if (dv > 0x8000 && dv > s / 4) {
      hit = 1;
    } else if (dv < -0x8000 && dv < -s / 4) {
      hit2 = 1;
    }
  } else if (o) {
    if (m->m_moveSpeed > 0x8000 || o->m_moveSpeed > 0x8000) {
      if ((dv < 0 ? -dv : dv) > 0x5000) {
        hit = 1;
        hit2 = 1;
      }
    }
  }
  if (o) {
    if (m->m_moveSpeed > 0xA000 || o->m_moveSpeed > 0xA000) {
      dv /= 2;
    }
  }
  s -= dv;
  t += dv;
  k = 0xAAA;
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_SPEED ||
      gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_DRAGSTER) {
    k = 0xE00;
  }
  if (dv > 0 && !hit) {
    s = MULSHIFT(s, k, 12);
  } else if (dv < 0 && !hit2) {
    t = MULSHIFT(t, k, 12);
  }
  if (t < s) {
    if (s < 0x2000) {
      s = 0x2000;
    }
  } else if (t < 0x2000) {
    t = 0x2000;
  }
  if (o) {
    e.SetDiff(m->m_pos, o->m_pos);
    e.Normalize();
    a += e;
    h -= e;
  }
  e = f;
  e.MulFix(s);
  g2 = f;
  g2.MulFix(t);
  a += e;
  h += g2;
  if (m->m_human == 0) {
    ((MotoAi *)m)->SetHitVelocity(&a, hit);
  } else {
    ((CobjetMotoHumain *)m)->SetHitVelocity(&a, hit);
  }
  if (o) {
    if (*(s8 *)&o->m_human == 0) {
      ((MotoAi *)o)->SetHitVelocity(&h, hit2);
    } else {
      ((CobjetMotoHumain *)o)->SetHitVelocity(&h, hit2);
    }
  }
}

/* Whether b is within w of a, on the same segment of the track. */
int RaceEntry::Near(RaceEntry *b, Track *t, int w) {
  int sa;
  int pa;
  int sb;
  int pb;
  int len;
  int d;
  int r = 0;
  MotoBase *ob = b->m_bike;

  m_bike->GetPlace(&sa, &pa);
  ob->GetPlace(&sb, &pb);
  len = t->m_lists[sa].m_count;
  d = (pa - w / 2 + len) % len;
  if (sa == sb && pb >= d) {
    r = pb < d + w;
  }
  return r;
}

/* The four lists sorted, by its constructor (gAnimListsSorted's, the file's
 * static initializer's, under its sentry: -fconserve-space). */
struct AnimListsSort {
  AnimListsSort() {
    u32 i;

    for (i = 0; i < 4; i++) {
      qsort(gAnimSortLists[i].m_list, gAnimSortLists[i].m_n, 4, IntCompare);
    }
  }
};

/* The lists of part indices (Anim::SetAnglesListed's), this file's .data
 * (0x800C751C), and the lists with their lengths, sorted by qsort. Only the
 * sort reads the first two (gSortedPartIds0, 1); gTrackPosePartIds is the part
 * a pose track eases. */
int gSortedPartIds0[6] = {0, 1, 21, 22, 23, 24};
int gSortedPartIds1[15] = {3, 10, 2, 8, 9, 4, 5, 6, 7, 11, 12, 13, 14, 15, 16};
int gRiderPartIds[24] = {0,  19, 20, 17, 18, 2, 3, 8, 9,  10, 11, 13,
                         12, 14, 15, 16, 4,  6, 5, 7, 27, 28, 29, 30};
int gTrackPosePartIds[1] = {1};
AnimChannelList gAnimSortLists[4] = {
    {gSortedPartIds0, 6},
    {gSortedPartIds1, 15},
    {gRiderPartIds, 24},
    {gTrackPosePartIds, 1},
};

/* The file's last data (0x800C75F4): the poses its tricks start (chunk_17
 * reads them too), chunk_18's crash shapes (per kind of fall, the tracks of its
 * two halves, each to -1) and a format. The file ends with its static
 * initializer (gAnimListsSorted's): the three tables of speeds and the vtables
 * after are the next files' (chunk_41, chunk_42, the HUD's). */
s8 gCrashFallTrack[8] = {0x00, 0x06, 0x0C, 0x11, 0x0C, 0x06, 0x00, 0x00};
// clang-format off
s8 gFallRows[6][2][5] = {
    {{0x01, 0x02, 0xFF, 0x00, 0x00}, {0x03, 0x04, 0x05, 0xFF, 0x00}},
    {{0x07, 0x08, 0xFF, 0x00, 0x00}, {0x09, 0x0A, 0x0B, 0xFF, 0x00}},
    {{0x0D, 0x0E, 0xFF, 0x00, 0x00}, {0x0F, 0x10, 0xFF, 0x00, 0x00}},
    {{0x12, 0x13, 0xFF, 0x00, 0x00}, {0x14, 0x15, 0x16, 0xFF, 0x00}},
    {{0x0D, 0x0E, 0xFF, 0x00, 0x00}, {0x0F, 0xFF, 0x10, 0xFF, 0x00}},
    {{0x07, 0x08, 0xFF, 0x00, 0x00}, {0x09, 0x0A, 0xFF, 0x00, 0x00}},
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
