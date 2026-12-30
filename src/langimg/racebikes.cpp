#include "common.h"
#include <libgte.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

// Sized here, ahead of crashbody.h's unsized declaration, so this file treats
// the 8-byte table as small data and reaches it through $gp. crashbody.cpp
// sees only the unsized one, so the two files compile it differently, as the
// original's did (docs/decomp.md).
extern "C" s8 gCrashFallTrack[8];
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
#include "langimg/loading.h"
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
#include "match.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66, -G8, split addresses
 * (docs/matching/issue-39-langimg-chunk38.md). */

extern "C" {

// The records tables (0x98 bytes a track), declared small: each addressed as
// one la Reached with lui here and with $gp by the old chunk_39's code (its
// --small-externs), so a second name for the lui: ASPSX reached a symbol with
// lui until it knew its size, and evidently learned this one's between the two
// parts (a definition there? docs/data_map.md). A workaround.
extern int gReplayIntroSkipFlag_lui;
__asm__(".set gReplayIntroSkipFlag_lui, gReplayIntroSkipFlag");
extern int gRaceSeed;

void VecFromAngle(void *e, Vector3 *out, int shift);
}

void CModuleMr3::ResetBike(int k) {
  Race *r = m_race;
  RaceEntry *b = RaceGetEntry(r, k);
  CobjetMotoHumain *s;

  s = b->RiderBike();
  if (b->m_controls) {
    ((BikeControls *)b->m_controls)->Clear();
  }
  s->m_entry = b;
  SetupBike(s, (int)((u32)b->m_flags << 26) >> 27, b->m_grid);
}

int CModuleMr3::SetupBike(CobjetMotoHumain *s, int kind, int k) {
  int r = 0;
  MotorSetup *n; // the player's setup (GameState::CurrentSetup's)

  if (kind == 2) {
    r = 1;
    ((MotoAi *)s)->UpdateMatrix();
  } else if (kind == 1) {
    // The slot through a copy: with k itself cleared the mode took $a0, not $v1
    int slot = k;

    if (m_race->m_mode == Race::MODE_TRIAL_2P ||
        m_race->m_mode == Race::MODE_TRIAL ||
        m_race->m_mode == Race::MODE_FREESTYLE_2P ||
        m_race->m_mode == Race::MODE_FREESTYLE ||
        gGameState.m_mode == GameState::MODE_TRAFFIC ||
        gGameState.m_mode == GameState::MODE_DRAGSTER) {
      slot = 0;
    }
    s->m_motor = &m_motors[slot];
    n = gGameState.CurrentSetup();
    if (n) {
      s->m_motor->m_config.m_setups[1] = *n;
      s->m_motor->m_setup = 1;
      s->m_motor->m_config.ApplySetup(s->m_motor->m_setup, s->m_motor);
    }
    s->Reset();
    s->SetMotor();
    s->Place();
    r = 1;
  }
  return r;
}

int CModuleMr3::PlaceBike(int k) {
  int ok = 0;
  Race *r = m_race;
  RaceEntry *b = RaceGetEntry(r, k);
  CobjetMotoHumain *s;

  s = b->RiderBike();
  if (*b->m_info->m_100) {
    int kind = (int)((u32)b->m_flags << 26) >> 27;

    if (kind == 2) {
      ok = 1;
      ((MotoAi *)s)->UpdateMatrix();
    } else if (kind == 1) {
      ok = 1;
      s->Place();
    }
  }
  return ok;
}

/* A bike's controls for the frame: the pressed and held buttons merged, the
 * steering ones (4, 8) dropped when the stick already points that way, and the
 * bike's mode applied. The frame time is set in two arms by the race's kind
 * (m_kind, at 0x1E08) that compile alike: cross-jumping merges them after
 * flow, so the kind's load stays, unused, as in the original;
 * the flags are written through the parameter itself but for the 2 of modes 3
 * and 4, and the parameters are copied into locals in the order b, o, f (all
 * the permuter's). */
void CModuleMr3::RaceEntryControls(int *f_p, RaceEntry *b_p) {
  RaceEntry *b = b_p;
  CModuleMr3 *o = this;
  int *f = f_p;
  BikeControls *c = (BikeControls *)b->m_controls;

  *f_p = (short)(c->m_axisHeld | c->m_held);
  c->m_axisHeld = 0;
  if ((*f_p & 4) && c->m_steer >= 0) {
    *f_p &= ~4;
  }
  if ((*f_p & 8) && c->m_steer <= 0) {
    *f_p &= ~8;
  }
  if (!(*f_p & 0xC)) {
    c->m_steer = 0;
  }
  switch (b->m_flagBytes[1]) {
  case 0:
  case 2:
    break;
  case 1:
    *f_p |= 2;
    break;
  case 3:
  case 4:
    *f = 2;
    c->m_throttleAxis = 0;
    c->m_throttle = -0x7F;
    break;
  }
  o->RecordControls(*f_p, c);
  if (o->m_race->m_kind) {
    (b->RiderBike())->SetFrameTime(gTimer.m_frameMs);
  } else {
    (b->RiderBike())->SetFrameTime(gTimer.m_frameMs);
  }
}

int CModuleMr3::RecordControls(int f, BikeControls *c) {
  int i;
  RaceEntry *b;

  if (!m_replayInput) {
    return 0;
  }
  if (!(m_race->m_mode & Race::MODES_ONE_PLAYER) || m_replaying) {
    return 1;
  }
  i = 0;
  b = m_race->m_entries;
  do {
    if ((b->m_flags & 0x7E) == 0x42) {
      m_replayInput->SetControls(f, (ReplayControls *)c);
      break;
    }
    b++;
  } while (++i < 5);
  return 1;
}

// The record's two halves (its words are copied at their offsets by the caller)
static inline void CopyRacerGrid(Record *d, Record *s) {
  d->m_racer = s->m_racer;
  d->m_grid = s->m_grid;
}

int CModuleMr3::ReplayRestore(DemoHeader *c) {
  int r = 0;

  if (c) {
    *(DemoLapTimes *)m_race->m_endLapTimes = c->m_lapTimes;
    *(ReplayDemoWords *)m_race->m_endTimes = c->m_endTimes;
    {
      Race *run = m_race;

      ((Record *)run->m_bestLap)->m_value = c->m_bestLap.m_value;
      ((Record *)run->m_bestLap)->m_nameWord = c->m_bestLap.m_nameWord;
      CopyRacerGrid((Record *)run->m_bestLap, &c->m_bestLap);
    }
    m_race->m_endClock = c->m_endClock;
    gRaceSeed = c->m_randSeed;
    r = 1;
  }
  return r;
}

int CModuleMr3::ReplayRecord() {
  int r = 0;
  int i;
  RaceEntry *b;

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
  b = m_race->m_entries;
  do {
    int one = 1;

    if (((u32)b->m_flags >> 6) & 1 &&
        (int)((u32)b->m_flags << 26) >> 27 == one) {
      int t = gTimer.m_frameMs;

      if (t) {
        m_replayInput->SetParity(b->RiderBike());
        m_replayInput->SetFrameTime(t);
        r = m_replayInput->Record();
      }
      break;
    }
    b++;
  } while (++i < 5);
  return r;
}

int CModuleMr3::ReplayPlay() {
  short v;
  int r = -1;
  int i;
  RaceEntry *b;

  if (m_replaying) {
    int one = 1;

    i = 0;
    b = m_race->m_entries;
    do {
      if (((u32)b->m_flags >> 6) & 1 &&
          (int)((u32)b->m_flags << 26) >> 27 == one) {
        if (!gReplayIntroSkipFlag_lui &&
            m_replayInput->Play((ReplayControls *)b->m_controls, (u16 *)&v)) {
          r = v;
          m_replayInput->Event();
        } else {
          b->SetMode(3);
        }
        break;
      }
      b++;
    } while (++i < 5);
  }
  return r;
}

void CModuleMr3::ReplayCheck() {
  int i;
  RaceEntry *b;

  if (m_replaying) {
    i = 0;
    b = m_race->m_entries;
    do {
      int one = 1;
      int two = 2;

      if (((u32)b->m_flags >> 6) & 1 &&
          (int)((u32)b->m_flags << 26) >> 27 == one) {
        if (!gTimer.m_frameMs) {
          continue;
        }
        m_replayInput->CheckParity(b->RiderBike());
        if (gReplayDesyncs > 0x28 && b->m_flagBytes[1] == two) {
          gGameState.m_debugBits |= 2;
          b->SetMode(3);
        }
        break;
      }
      b++;
    } while (++i < 5);
  }
}

// The bump under a point, from the surface's map
static inline int Bump38At(CModuleMr3 *o, CollPos *c, Vector3 *p) {
  int s = c->m_face->m_surface;
  u8 *map = o->m_bumps->m_maps[o->m_bumps->m_bySurface[s & 7] & 7];

  int h;

  if (!map) {
    h = 0;
  } else {
    int x = (p->vx >> 9) & 0x3F;
    int z = (p->vz >> 3) & 0xFC0;

    h = (map[z + x] - 0x80) * 4;
  }
  return h;
}

/* A bike's step: the replay's bike set from the recording, a player's
 * bike through its physics, its wheels kept on the track. */
int CModuleMr3::RaceEntryStep(RaceEntry *b) {
  int one = 1;
  int kind = (int)((u32)b->m_flags << 26) >> 27;

  if (kind == 3) {
    Race *r;

    m_race->m_replayFlags &= ~4;
    r = m_race;
    if (b == RaceGetEntry(r, r->m_kind3Entries[0]) &&
        (r->m_mode & Race::MODES_GHOST) && r->m_kind == kind) {
      if (((ReplayPath *)&gMr3PlaybackPathSmall)->HasFrames()) {
        r = m_race;
        if (r->m_mode != Race::MODE_TRAINING_SHADOW ||
            RaceGetEntry(r, r->m_humanEntries[0])->m_lap >= 0) {
          Vector3 pos;
          SVECTOR rot;
          Matrix mt;
          int dt = gTimer.m_frameMs;

          if (((ReplayPath *)&gMr3PlaybackPathSmall)->Play(dt, &pos, &rot)) {
            CobjetMotoHumain *m;
            int v;

            rot.vz = -rot.vz;
            m = b->RiderBike();
            mt.RotationYXZ(&rot);
            ((Vector3 *)mt.t)->Set(pos);
            *(SVECTOR *)&m->m_rx = rot;
            m->m_rx = rot.vx;
            m->m_ry = rot.vy;
            m->m_rz = -rot.vz;
            m->m_pos.Set(pos);
            *(Matrix *)m->m_matp = mt;
            Vector3 d = m->m_pos - m->m_lastPos;
            v = d.Length();
            v *= 1000;
            v /= dt;
            if (m->m_forwardSpeed < v) {
              m->m_braking = 0;
              m->m_throttleHeld = 1;
            } else {
              m->m_braking = 1;
              m->m_throttleHeld = 0;
            }
            m->m_forwardSpeed = v;
            m->m_moveSpeed = v;
            m->m_lastPos.Set(m->m_pos);
            m_race->m_replayFlags |= 4;
          }
        }
      } else {
        b->SetMode(3);
      }
    }
  } else if (kind == one) {
    CobjetMotoHumain *m;

    if (m_race->m_settings->m_discipline == RaceSettings::DISCIPLINE_TRIAL) {
      b->Respawn();
    }
    m = b->RiderBike();
    if (m) {
      BikeControls *c;
      int k7;
      int i, hit;
      Vector3 front, back, nf, nb, at;
      Vector3 *n;

      RaceEntryControls((int *)m->m_state, b);
      m->FrameStart();
      c = (BikeControls *)b->m_controls;
      m->DriveStep(-c->m_throttle, c->m_throttleAxis);
      m->Gravity();
      m->Steer(c->m_steer, c->m_steerAxis);
      m->GroundForce();
      m->AirDrag();
      m->Springs();
      m->GroundDrag();
      m->SteerHeading();
      m->StepAfterHeading();
      m->SpinStep();
      m->VelocityStep();
      m->Move();
      k7 = c->m_pitch;
      m->AirPitch(k7, c->m_pitchAxis);
      m->AccelPitch();
      front = m->m_frontWheel;
      front >>= 5;
      back = m->m_rearWheel;
      back >>= 5;
      hit = RaceEntryHitWalls(b);
      if (m->m_justPlaced && hit) {
        m->PlaceColl((CollSurface *)gRace->m_coll);
      }
      i = m->m_frontColl->Move(&front);
      if (i != -1) {
        if (m->m_justPlaced && i >= 0) {
          m->PlaceColl((CollSurface *)gRace->m_coll);
          front.Set(m->m_frontWheel);
          front >>= 5;
          m->m_frontColl->Move(&front);
        } else {
          front.Set(m->m_frontWheel);
          front.vy = m->m_frontGroundY;
          front >>= 5;
          if (front.vy < 0) {
            front.vy = 0;
          }
          nf.vx = 0;
          nf.vy = 0x4000000;
          nf.vz = 0;
        }
      }
      n = &nf;
      if (m->m_faceHeight) {
        front.vy = m->m_frontColl->m_face->Height(&front, n);
      } else {
        m->m_frontColl->m_face->PushOut(&front, &front, n);
      }
      front.vy += Bump38At(this, m->m_frontColl, &front);
      i = m->m_rearColl->Move(&back);
      if (i != -1) {
        if (m->m_justPlaced && i >= 0) {
          m->PlaceColl((CollSurface *)gRace->m_coll);
          front.Set(m->m_frontWheel);
          front >>= 5;
          back.Set(m->m_rearWheel);
          back >>= 5;
          m->m_frontColl->Move(&front);
          m->m_rearColl->Move(&back);
        } else {
          back.Set(m->m_rearWheel);
          back.vy = m->m_rearGroundY;
          back >>= 5;
          if (back.vy < 0) {
            back.vy = 0;
          }
          nb.vx = 0;
          nb.vy = 0x4000000;
          nb.vz = 0;
        }
      }
      n = &nb;
      if (m->m_faceHeight) {
        back.vy = m->m_rearColl->m_face->Height(&back, n);
      } else {
        m->m_rearColl->m_face->PushOut(&back, &back, n);
      }
      back.vy += Bump38At(this, m->m_rearColl, &back);
      at = m->m_pos;
      i = m->m_bodyColl->Move(&at);
      if (m->m_justPlaced && i >= 0) {
        m->PlaceColl((CollSurface *)gRace->m_coll);
        front.Set(m->m_frontWheel);
        front >>= 5;
        back.Set(m->m_rearWheel);
        back >>= 5;
        m->m_frontColl->Move(&front);
        m->m_rearColl->Move(&back);
        at.Set(m->m_pos);
        m->m_bodyColl->Move(&at);
      }
      m->m_justPlaced = 0;
      m->GroundContacts(&front, &nf, &back, &nb);
      m->SuspensionPitch();
      m->StepBeforePitch();
      m->PitchStep();
      m->Landing(k7, c->m_pitchAxis);
      m->LimitStep();
      m->SurfaceGrip();
      m->Gearbox();
      m->PoseParts(b, 1);
      m->FrameEnd();
      m_race->m_replayFlags &= ~1;
      {
        Race *r = m_race;

        if (r->m_kind == 3 ||
            ((unsigned int)(r->m_kind - 5) < 4 && m->m_forwardSpeed > 0)) {
          if ((r->m_mode & Race::MODE_TIME_ATTACK) ||
              (r->m_mode == Race::MODE_TRAINING_SHADOW && b->m_lap >= 0)) {
            if (!((ReplayPath *)&gMr3RecordingPathSmall)->HasRoom()) {
              int dt = gTimer.m_frameMs;

              ((ReplayPath *)&gMr3RecordingPathSmall)
                  ->Record(dt, m->m_pos, *(SVECTOR *)&m->m_rx);
              m_race->m_replayFlags |= 1;
            } else {
              m_race->m_replayFlags |= 2;
            }
          }
        }
      }
    }
  }
  (b->RiderBike())->KeepGround();
  return 1;
}

int CModuleMr3::RaceEntryHitWalls(RaceEntry *b) {
  CobjetMotoHumain *m = b->RiderBike();
  Vector3 a, c, n0, n1, p0, p1;
  int r = 0;

  a = m->m_frontWheel;
  a >>= 5;
  c = m->m_rearWheel;
  c >>= 5;
  if (m->m_aheadColl && m->m_behindColl) {
    int again = 0;
    Vector3 *pa;

    {
      int i, j;

    top:
      pa = &a;
      p0.Set(*pa);
      i = m->m_aheadColl->Move(&p0);
      if (i >= 0) {
        VecFromAngle(&m->m_aheadColl->m_face->m_edges[i], &n0, 26);
      }
      p1.Set(c);
      j = m->m_behindColl->Move(&p1);
      if (j >= 0) {
        VecFromAngle(&m->m_behindColl->m_face->m_edges[j], &n1, 26);
      }
      if (i < 0 && j < 0) {
        goto out;
      }
      r = 1;
      if (m->m_justPlaced) {
        goto out;
      }
      {
        int v = m->HitWall(i >= 0, j >= 0, n0, n1, p0, p1, 0x333);

        if (b->m_crashStart || !v || again) {
          goto out;
        }
      }
      again = 1;
      pa->Set(m->m_frontWheel);
      *pa >>= 5;
      c.Set(m->m_rearWheel);
      c >>= 5;
      goto top;
    }
  }
out:
  return r;
}

// The configuration of index i
static inline PadHandlers *PadConfigAt(int i) { return gPadConfigs[i]; }

void RaceApplyOptions(void) {
  gRumbleEnabled[0] =
      ((GameState *)gGameStatePtr)->m_settings.m_padVibration[0];
  if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[0] != -1) {
    PadDigitalHandlers *d = &gMr3PadHandlers[0].m_digital;

    *d = PadConfigAt(((GameState *)gGameStatePtr)->m_settings.m_padLayouts[0])
             ->m_digital;
  }
  if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[2] != -1) {
    PadAnalogHandlers *d = &gMr3PadHandlers[0].m_analog;

    *d = PadConfigAt(((GameState *)gGameStatePtr)->m_settings.m_padLayouts[2])
             ->m_analog;
  }
  if (((GameState *)gGameStatePtr)->m_twoPlayers) {
    gRumbleEnabled[1] =
        ((GameState *)gGameStatePtr)->m_settings.m_padVibration[1];
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[1] != -1) {
      PadDigitalHandlers *d = &gMr3PadHandlers[1].m_digital;

      *d = PadConfigAt(((GameState *)gGameStatePtr)->m_settings.m_padLayouts[1])
               ->m_digital;
    }
    if (((GameState *)gGameStatePtr)->m_settings.m_padLayouts[3] != -1) {
      PadAnalogHandlers *d = &gMr3PadHandlers[1].m_analog;

      *d = PadConfigAt(((GameState *)gGameStatePtr)->m_settings.m_padLayouts[3])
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
  m_06 = 0;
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
  m_198 = 0;
  m_axisCur = 0;
  NewFrame();
}

/* This file's .data (0x800C6AE0): the colours, the picks' tables of the old
 * chunk_39's functions and the picks by index (read through the declarations
 * above) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
extern "C" {}
int gPadPort0[1] = {0};
int gPadPort1[1] = {1};
// The eight pad configurations (pad2.h's H tables), by the settings' pad
// layout: gPadConfigs points at them; each starts with its port's word
void *gPadConfig0[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadView,
                         (void *)PadThrottle,
                         (void *)PadBrake,
                         (void *)PadRearView,
                         (void *)PadGearDown,
                         (void *)PadHorn,
                         (void *)PadGearUp,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadGearDown,
                         (void *)PadThrottle,
                         (void *)PadBrake,
                         (void *)PadGearUp,
                         (void *)PadView,
                         (void *)PadHorn,
                         (void *)PadRearView,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadHorn,
                         0,
                         (void *)PadSteerAxis,
                         (void *)PadPitchAxis,
                         0,
                         0,
                         (void *)PadFrame};
void *gPadConfig1[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadGearDown,
                         (void *)PadThrottle,
                         (void *)PadBrake,
                         (void *)PadGearUp,
                         (void *)PadView,
                         (void *)PadHorn,
                         (void *)PadRearView,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadView,
                         0,
                         0,
                         (void *)PadRearView,
                         (void *)PadGearDown,
                         (void *)PadHorn,
                         (void *)PadGearUp,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         0,
                         0,
                         (void *)PadSteerAxis,
                         (void *)PadPitchAxis,
                         0,
                         (void *)PadThrottleAxis,
                         (void *)PadFrame};
void *gPadConfig2[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadView,
                         (void *)PadThrottle,
                         (void *)PadBrake,
                         (void *)PadRearView,
                         (void *)PadGearDown,
                         (void *)PadBoost,
                         (void *)PadGearUp,
                         (void *)PadHorn,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadView,
                         0,
                         0,
                         (void *)PadRearView,
                         (void *)PadGearDown,
                         (void *)PadHorn,
                         (void *)PadGearUp,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         0,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadThrottleAxis,
                         (void *)PadFrame};
void *gPadConfig3[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadView,
                         (void *)PadThrottle,
                         (void *)PadBrake,
                         (void *)PadRearView,
                         (void *)PadBoost,
                         (void *)PadHorn,
                         (void *)PadGearDown,
                         (void *)PadGearUp,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadView,
                         0,
                         0,
                         (void *)PadRearView,
                         (void *)PadGearDown,
                         0,
                         (void *)PadGearUp,
                         0,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadHorn,
                         (void *)PadBoost,
                         0,
                         (void *)PadThrottleAxis,
                         (void *)PadSteerAxis,
                         (void *)PadPitchAxis,
                         (void *)PadFrame};
void *gPadConfig4[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadRearView,
                         (void *)PadThrottle,
                         (void *)PadBrake,
                         (void *)PadBoost,
                         (void *)PadGearDown,
                         (void *)PadHorn,
                         (void *)PadGearUp,
                         (void *)PadView,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         0,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadView,
                         0,
                         0,
                         (void *)PadGearDown,
                         (void *)PadHorn,
                         (void *)PadGearUp,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadRearView,
                         (void *)PadBoost,
                         (void *)PadSteerAxis,
                         (void *)PadPitchAxis,
                         0,
                         (void *)PadThrottleAxis,
                         (void *)PadFrame};
void *gPadConfig5[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadBrake,
                         (void *)PadRearView,
                         (void *)PadView,
                         (void *)PadThrottle,
                         (void *)PadGearDown,
                         (void *)PadHorn,
                         (void *)PadGearUp,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadGearDown,
                         0,
                         0,
                         (void *)PadGearUp,
                         (void *)PadView,
                         (void *)PadHorn,
                         (void *)PadRearView,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         0,
                         0,
                         0,
                         (void *)PadThrottleAxis,
                         (void *)PadSteerAxis,
                         (void *)PadPitchAxis,
                         (void *)PadFrame};
void *gPadConfig6[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadBrake,
                         (void *)PadGearDown,
                         (void *)PadGearUp,
                         (void *)PadThrottle,
                         (void *)PadView,
                         (void *)PadHorn,
                         (void *)PadRearView,
                         (void *)PadBoost,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadView,
                         0,
                         0,
                         (void *)PadRearView,
                         (void *)PadGearDown,
                         (void *)PadBoost,
                         (void *)PadGearUp,
                         (void *)PadHorn,
                         (void *)PadStart,
                         (void *)PadNone2,
                         0,
                         0,
                         0,
                         (void *)PadThrottleAxis,
                         (void *)PadSteerAxis,
                         (void *)PadPitchAxis,
                         (void *)PadFrame};
void *gPadConfig7[38] = {(void *)gPadPort0,
                         (void *)PadConnection,
                         (void *)PadUp,
                         (void *)PadDown,
                         (void *)PadSteerLeft,
                         (void *)PadSteerRight,
                         (void *)PadRearView,
                         (void *)PadThrottle,
                         (void *)PadBrake,
                         (void *)PadView,
                         (void *)PadHorn,
                         (void *)PadGearDown,
                         (void *)PadBoost,
                         (void *)PadGearUp,
                         (void *)PadStart,
                         (void *)PadNone2,
                         (void *)PadFrame,
                         0,
                         0,
                         0,
                         0,
                         0,
                         0,
                         0,
                         0,
                         (void *)PadGearDown,
                         (void *)PadBoost,
                         (void *)PadGearUp,
                         (void *)PadHorn,
                         0,
                         0,
                         (void *)PadRearView,
                         (void *)PadView,
                         (void *)PadSteerAxis,
                         (void *)PadPitchAxis,
                         0,
                         (void *)PadThrottleAxis,
                         (void *)PadFrame};
PadHandlers *gPadConfigs[8] = {
    (PadHandlers *)gPadConfig0, (PadHandlers *)gPadConfig1,
    (PadHandlers *)gPadConfig2, (PadHandlers *)gPadConfig3,
    (PadHandlers *)gPadConfig4, (PadHandlers *)gPadConfig5,
    (PadHandlers *)gPadConfig6, (PadHandlers *)gPadConfig7};

/* Was chunk_39 (docs/matching/issue-40-langimg-chunk39.md) */

/* Entries of 0x330 bytes and their flags
 * (docs/matching/issue-40-langimg-chunk39.md) */

extern "C" {
/* The table, the first of this file's .data (0x800C6FD8), before the
 * functions' literals */
BikeComboTable gBikeCombos = {
    {
        {0x40, 0x10, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x80, 0x40, 0x20, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x40, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x80, 0x10, 0x20, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x40, 0x10, 0x20, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x10, 0x40, 0x10, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x80, 0x20, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x20, 0x10, 0x80, 0x10, 0x20, 0x0, 0x0, 0x0, 0x0},
        {0x80, 0x10, 0x20, 0x10, 0x80, 0x0, 0x0, 0x0, 0x0},
        {0x20, 0x40, 0x80, 0x40, 0x20, 0x0, 0x0, 0x0, 0x0},
        {0x80, 0x40, 0x20, 0x40, 0x80, 0x0, 0x0, 0x0, 0x0},
        {0x40, 0x80, 0x10, 0x40, 0x20, 0x10, 0x0, 0x0, 0x0},
        {0x80, 0x10, 0x20, 0x40, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x40, 0x10, 0x40, 0x40, 0x10, 0x0, 0x0, 0x0, 0x0},
        {0x20, 0x40, 0x80, 0x10, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x20, 0x80, 0x40, 0x10, 0x40, 0x0, 0x0, 0x0, 0x0},
        {0x40, 0x10, 0x10, 0x80, 0x40, 0x20, 0x10, 0x0, 0x0},
        {0x10, 0x10, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x20, 0x20, 0x80, 0x80, 0x0, 0x0, 0x0, 0x0, 0x0},
        {0x20, 0x40, 0x80, 0x10, 0x20, 0x80, 0x20, 0x80, 0x0},
        {0x10, 0x10, 0x80, 0x40, 0x40, 0x40, 0x0, 0x0, 0x0},
        {0x10, 0x10, 0x40, 0x40, 0x80, 0x80, 0x20, 0x20, 0x0},
        {0x20, 0x80, 0x40, 0x10, 0x80, 0x0, 0x0, 0x0, 0x0},
        {0x40, 0x80, 0x10, 0x10, 0x80, 0x40, 0x0, 0x0, 0x0},
    },
    24,
};
extern int gReplayIntroSkipFlag;
int IntCompare(int *a, int *b);
extern int
    gRiderPartIds; // the 24 parts a rider's poses set (Anim::SetPoseListed)
extern int D_800C75D0[];
extern int D_800C75D0_s asm("D_800C75D0");
extern char gTrickPointsFormat[];
}

void BikeControls::NewFrame() {
  u16 v = m_axisCur;

  m_axisCur = 0;
  m_1A6 = 0;
  m_1A8 = 0;
  m_19C = 0;
  m_axisOld = v;
}

void BikeControls::Press(int bits, int st) {
  if (st == KEY_PRESSED) {
    m_axisCur |= bits;
  }
}

/* The ring's newest record with the key, going back; 0 when none. */
ControlsKey *BikeControls::FindKey(int key) {
  int found = 0;
  int i = m_newest;
  int n = m_count;
  ControlsKey *r = &m_keys[i];

  if (n > 0) {
    do {
      if (r->m_key == key) {
        found = 1;
        break;
      }
      i--;
      n--;
      if (i < 0) {
        i = KEY_RING_SIZE - 1;
        r = &m_keys[KEY_RING_SIZE - 1];
      } else {
        r--;
      }
    } while (n > 0);
  }
  if (found) {
    return r;
  }
  return 0;
}

/* A key pressed (0xFF) pushed on the ring unless still held; released (0), its
 * record closed. */
void BikeControls::Key(int key, int st) {
  ControlsKey *r = FindKey(key);
  int held = 0;

  if (r) {
    held = (u32)r->m_releaseTime >> 31;
  }
  if (st == KEY_PRESSED) {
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
  } else if (st == KEY_RELEASED) {
    if (held) {
      r->m_releaseTime = gTimer.m_frames;
    }
  }
}

// The table's address one la, which -fmove-all-movables leaves in the loop
// (CSE keeps it in $t1 across the call); m_0D is set before best so that CSE
// doesn't share the -1; the flags shifted into a local (the permuter's) for $a3
// and $t2.
/* The button sequences followed: each takes its next key from the ring when it
 * was pressed in time after the last, and is dropped when another key came in
 * between or it waited too long. A finished one, while 0x0E has just been let
 * go, is the frame's (0x0D), and every sequence starts again. */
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
    u32 n = m_combos[i].m_entered;
    int key;
    int miss;

    if (n >= BikeComboTable::COMBO_KEYS) {
      continue;
    }
    key = gBikeCombos.m_keys[i][n];
    miss = 1;
    if (!key) {
      if (!n) {
        continue;
      }
      if (m_lastHorn && !m_horn && (!best || most < (int)n)) {
        best = i;
        most = n;
      }
    } else {
      ControlsKey *r = FindKey(key);
      int ok = 0;

      if (r && (r->m_releaseTime < 0 ||
                r->m_releaseTime >= now - KEY_RELEASE_GRACE)) {
        ok = 1;
      }
      if (ok) {
        int t = r->m_pressed;

        if (m_combos[i].m_lastTime >= t) {
          ok = 0;
        }
        if (t < now - KEY_MAX_AGE) {
          ok = 0;
        }
        if (m_combos[i].m_lastPress != -1 && t < m_combos[i].m_lastPress - 1) {
          ok = 0;
        }
        if (!n && !m_horn) {
          ok = 0;
        }
        if (ok) {
          m_combos[i].m_entered = ++n;
          m_combos[i].m_lastTime = now;
          m_combos[i].m_lastPress = r->m_pressed;
          miss = 0;
          m_combos[i].m_lastRelease = r->m_releaseTime;
        }
      }
    }
    if (miss && m_count && n) {
      int m = n - 1;
      int prev = gBikeCombos.m_keys[i][m];
      int k = m_newest;
      int drop = 0;

      if (m_keys[k].m_key != prev) {
        drop = m_keys[k].m_pressed > m_combos[i].m_lastPress;
      }
      if (drop) {
        if (m_count >= 2) {
          int f = m_198;
          int j = k - 1;
          int s;

          if (j < 0) {
            j = KEY_RING_SIZE - 1;
          }
          s = f >> i;
          if (m_keys[j].m_key == prev && !(s & 1) &&
              m_keys[k].m_pressed >= m_keys[j].m_pressed &&
              (m_keys[k].m_releaseTime == -1 || m_keys[j].m_releaseTime == -1 ||
               m_keys[k].m_releaseTime < m_keys[j].m_releaseTime)) {
            drop = 0;
            m_198 = f | (1 << i);
          }
        }
        if (drop) {
          m_combos[i].m_entered = 0;
          m_combos[i].m_lastTime = -1;
          m_198 &= ~(1 << i);
        }
      }
    }
    if (m_combos[i].m_entered && m_combos[i].m_lastTime < now - COMBO_TIMEOUT) {
      m_combos[i].m_entered = 0;
      m_combos[i].m_lastTime = -1;
      m_198 &= ~(1 << i);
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
    m_198 = 0;
    for (k = 0; k < KEY_RING_SIZE; k++) {
      if (m_keys[k].m_releaseTime == -1) {
        m_keys[k].m_releaseTime = now;
      }
    }
  }
  m_lastHorn = m_horn;
}

/* Unless pressed (0x0E), the held records closed now; else each changed button
 * passed on. */
void BikeControls::Buttons(Ev *p) {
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
      if (!(bit & 0xFF06)) {
        int a = p->cur & bit;

        if (a != (p->old & bit)) {
          Key(bit, a ? KEY_PRESSED : KEY_RELEASED);
        }
      }
      bit <<= 1;
    }
  }
}

void PadSteerLeft(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    e->m_steerAxis = 0;
    e->m_steerButtons = 1;
    if (v == BikeControls::KEY_PRESSED) {
      e->m_steer = -0x7F;
      e->m_held |= BikeControls::BUTTON_LEFT;
    } else if (v == BikeControls::KEY_RELEASED) {
      e->m_held &= ~BikeControls::BUTTON_LEFT;
      if (e->m_held & BikeControls::BUTTON_RIGHT) {
        e->m_steer = 0x7F;
      } else {
        e->m_steer = 0;
      }
    }
    e->Press(0x80, v);
  }
}

void PadSteerRight(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    e->m_steerAxis = 0;
    e->m_steerButtons = 1;
    if (v == BikeControls::KEY_PRESSED) {
      e->m_steer = 0x7F;
      e->m_held |= BikeControls::BUTTON_RIGHT;
    } else if (v == BikeControls::KEY_RELEASED) {
      e->m_held &= ~BikeControls::BUTTON_RIGHT;
      if (e->m_held & BikeControls::BUTTON_LEFT) {
        e->m_steer = -0x7F;
      } else {
        e->m_steer = 0;
      }
    }
    e->Press(0x20, v);
  }
}

/* The frame's input: the analogue values past 85 as directions, then the pad's
 * buttons. */
void PadFrame(Ev *p, CModuleMr3 *o, int *i) {
  BikeControls *e;

  if (gGameState.m_demo && p->cur) {
    o->EndRace();
    o->TakeInput(0);
    o->SetVisible(0);
    o->SetActive(0);
  }
  e = &o->m_controls[*i];
  if (!o->m_replaying) {
    Ev t;

    e->NewFrame();
    if (e->m_steer < -84) {
      e->Press(0x80, BikeControls::KEY_PRESSED);
    } else if (e->m_steer >= 85) {
      e->Press(0x20, BikeControls::KEY_PRESSED);
    }
    if (e->m_throttle < -84) {
      e->Press(0x1000, BikeControls::KEY_PRESSED);
    } else if (e->m_throttle >= 85) {
      e->Press(0x4000, BikeControls::KEY_PRESSED);
    }
    if (e->m_pitch < -84) {
      e->Press(0x10, BikeControls::KEY_PRESSED);
    } else if (e->m_pitch >= 85) {
      e->Press(0x40, BikeControls::KEY_PRESSED);
    }
    e->Buttons((Ev *)&e->m_19C);
    t.pressed = 0;
    t.released = 0;
    t.val = 0;
    t.cur = p->cur;
    t.old = p->old;
    t.cur &= ~0x100;
    t.old &= ~0x100;
    // The copy without bit 8 is never used: the pad goes on as it is
    e->Buttons(p);
    e->Combos();
  }
}

void PadUp(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    if (v == BikeControls::KEY_PRESSED) {
      e->m_pitch = -0x7F;
      e->m_held |= BikeControls::BUTTON_UP;
    }
    if (v == BikeControls::KEY_RELEASED) {
      e->m_pitch = 0;
      e->m_held &= ~BikeControls::BUTTON_UP;
    }
    e->m_pitchAxis = 0;
    e->Press(0x10, v);
  }
}

void PadDown(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    if (v == BikeControls::KEY_PRESSED) {
      e->m_pitch = 0x7F;
      e->m_held |= BikeControls::BUTTON_DOWN;
    }
    if (v == BikeControls::KEY_RELEASED) {
      e->m_pitch = 0;
      e->m_held &= ~BikeControls::BUTTON_DOWN;
    }
    e->m_pitchAxis = 0;
    e->Press(0x40, v);
  }
}

void PadThrottle(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    e->m_throttleAxis = 0;
    if (v == BikeControls::KEY_PRESSED) {
      e->m_held |= BikeControls::BUTTON_THROTTLE;
    }
    if (v == BikeControls::KEY_RELEASED) {
      e->m_held &= ~BikeControls::BUTTON_THROTTLE;
    }
    e->Press(0x4000, v);
  }
}

void PadBrake(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    e->m_throttleAxis = 0;
    if (v == BikeControls::KEY_PRESSED) {
      e->m_held |= BikeControls::BUTTON_BRAKE;
    }
    if (v == BikeControls::KEY_RELEASED) {
      e->m_held &= ~BikeControls::BUTTON_BRAKE;
    }
    e->Press(0x8000, v);
  }
}

void PadBoost(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    if (v == BikeControls::KEY_PRESSED) {
      e->m_held |= BikeControls::BUTTON_BOOST;
    }
    if (v == BikeControls::KEY_RELEASED) {
      e->m_held &= ~BikeControls::BUTTON_BOOST;
    }
    e->Press(0x200, v);
  }
}

void PadGearUp(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    if (v == BikeControls::KEY_PRESSED) {
      e->m_held |= BikeControls::BUTTON_GEAR_UP;
    }
    if (v == BikeControls::KEY_RELEASED) {
      e->m_held &= ~BikeControls::BUTTON_GEAR_UP;
    }
    e->Press(0x800, v);
  }
}

void PadGearDown(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    if (v == BikeControls::KEY_PRESSED) {
      e->m_held |= BikeControls::BUTTON_GEAR_DOWN;
    }
    if (v == BikeControls::KEY_RELEASED) {
      e->m_held &= ~BikeControls::BUTTON_GEAR_DOWN;
    }
    e->Press(0x400, v);
  }
}

void PadRearView(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int v = *st;

    e->Press(0x2000, v);
    // 0xFE: another of the pad layer's values, meaning unclear
    e->m_rearView = v == 0xFE || v == BikeControls::KEY_PRESSED;
  }
}

void PadView(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    int k = *i;
    int v = *st;

    o->m_controls[k].Press(0x1000, v);
    if (!o->m_replaying && (u32)(o->m_race->m_kind - 2) < 2 &&
        v == BikeControls::KEY_PRESSED) {
      o->CameraPrevView(k);
    }
  }
}

void PadHorn(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    int k = *i;
    BikeControls *e = &o->m_controls[k];
    int v = *st;

    e->Press(0x100, v);
    e->m_horn = v != 0;
    if (v == BikeControls::KEY_PRESSED) {
      Race *r = o->m_race;
      RaceEntry *b = RaceGetEntry(r, k);

      b->m_horn = 1;
      ((Traffic *)o->m_traffic)->MakeWay(b, o->m_track);
    }
  }
}

void PadSteerAxis(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    BikeControls *e = &o->m_controls[*i];
    int x = *st;

    e->m_steerAxis = 1;
    e->m_steerButtons = 0;
    e->m_axisHeld &= ~(BikeControls::BUTTON_LEFT | BikeControls::BUTTON_RIGHT);
    e->m_steer = x * 127 / 98;
    if (x < 0) {
      e->m_held =
          (e->m_held | BikeControls::BUTTON_LEFT) & ~BikeControls::BUTTON_RIGHT;
    } else if (x > 0) {
      e->m_held =
          (e->m_held | BikeControls::BUTTON_RIGHT) & ~BikeControls::BUTTON_LEFT;
    } else {
      e->m_held &= ~(BikeControls::BUTTON_LEFT | BikeControls::BUTTON_RIGHT);
    }
  }
}

void PadThrottleAxis(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    int x = *st;
    BikeControls *e = &o->m_controls[*i];
    u16 f = e->m_axisHeld &
            ~(BikeControls::BUTTON_THROTTLE | BikeControls::BUTTON_BRAKE);

    e->m_axisHeld = f;
    e->m_throttle = x * 127 / 98;
    if (e->m_throttle >= 64) {
      e->m_axisHeld = f | BikeControls::BUTTON_BRAKE;
      e->m_throttleAxis = 1;
    } else if (e->m_throttle < -15) {
      e->m_axisHeld = f | BikeControls::BUTTON_THROTTLE;
      e->m_throttleAxis = 1;
    } else if (e->m_held & BikeControls::BUTTON_BRAKE) {
      e->m_throttle = 0x7F;
    } else if (e->m_held & BikeControls::BUTTON_THROTTLE) {
      e->m_throttle = -0x7F;
    } else {
      e->m_throttle = 0;
    }
  }
}

/* A value from -98 to 98 scaled to a byte; past 21 either way, a direction's
 * bit. */
void PadPitchAxis(int *st, CModuleMr3 *o, int *i) {
  if (o) {
    int x = *st;
    BikeControls *e = &o->m_controls[*i];
    u16 f =
        e->m_axisHeld & ~(BikeControls::BUTTON_UP | BikeControls::BUTTON_DOWN);

    e->m_axisHeld = f;
    e->m_pitch = x * 127 / 98;
    if (e->m_pitch >= 22) {
      e->m_axisHeld = f | BikeControls::BUTTON_DOWN;
    } else if (e->m_pitch < -21) {
      e->m_axisHeld = f | BikeControls::BUTTON_UP;
    } else {
      e->m_pitch = 0;
    }
    e->m_pitchAxis = 1;
  }
}

void PadNone0(void) {}

void PadNone1(void) {}

void PadNone2(void) {}

/* Start pressed: a choice made when a list is up; else the pause menu, by the
 * race's kind. */
void PadStart(int *st, CModuleMr3 *o, int *i) {
  if (o && *st == BikeControls::KEY_PRESSED) {
    CModuleGameMenu *m = o->m_gameMenu;
    int none = m->m_keys.m_found;

    if (none == -1) {
      Mr3Step *l;
      int k;

      if (o->m_replaying) {
        m->m_captionTime = none;
      }
      l = o->m_steps;
      k = l->m_idx;
      if ((u32)k < 7) {
        Seq *c = l->m_seqs[k];

        if (*o->m_chars) {
          (*o->m_chars)->StopAnims(-1);
        }
        c->ResetLinks(-1);
        o->m_steps->m_idx = 7;
        o->NextIntroSeq();
      } else if (o->m_gameMenu && o->m_gameMenu->m_resumeWait <= 0) {
        int f = 1;

        if (o->m_replaying) {
          if (o->m_race->m_kind == 4) {
            gReplayIntroSkipFlag = f;
          }
          f = 0;
        } else if (o->m_race->m_mode & Race::MODES_TWO_PLAYERS) {
          o->m_gameMenu->OpenMenu("PauseTwoPlayers", 3, 0);
          o->m_gameMenu->ClearKeys(2);
        } else {
          o->m_gameMenu->ClearKeys(1);
          if (gGameState.m_bonus != none ||
              (gGameState.m_mode != GameState::MODE_CHAMPIONSHIP &&
               gGameState.m_mode != GameState::MODE_QUICK_ARCADE)) {
            o->m_gameMenu->OpenMenu("PauseWithRestart", 3, 0);
          } else {
            o->m_gameMenu->OpenMenu("PauseRetire", 3, 0);
          }
        }
        if (f) {
          int j;

          o->SetActive(0);
          o->TakeInput(0);
          for (j = 0; j < 2; j++) {
            ((BikeControls *)&o->m_controls[j])->Clear();
          }
        }
      }
    }
  }
}

void PadConnection(int *st, CModuleMr3 *o, int *i) {
  int buf[4];

  if (o) {
    if (i && o->m_controls) {
      ((BikeControls *)&o->m_controls[*i])->Clear();
    }
    if (*st == 0) {
      memset(buf, 0, sizeof(buf));
      buf[0] = 0xFF;
      o->m_gameMenu->m_resumeWait = 0;
      PadStart(buf, o, i);
    }
  }
}

int IntCompare(int *a, int *b) {
  int x = *a;
  int y = *b;
  int r = -1;

  if (x >= y) {
    r = y < x;
  }
  return r;
}

// The model held (0x14D) and not let go (0x14E)
static inline int IsFar(MotoBase *d) { return d->m_far && !d->m_14E; }

/* A bike's animation each frame: its pose, a crash's and a trick's clips, the
 * trick's name shown (never: show stays 0, but the original keeps the block),
 * then the pose's next step. The clip table, the font's name and D_800C75D0
 * through small aliases, one la each as the original's. */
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

  l->SetPoseListed(&p[8], 0x18, &gRiderPartIds);
  m_chains = 0;
  if (now - m_neighbourTime < 250) {
    if (m_534) {
      func_80022CCC(Rider(), 0x320);
    } else {
      func_80022CCC(Rider(), -0x320);
    }
  } else {
    func_80022CCC(Rider(), 0);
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
    m_poseSet = 0;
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
            m_player.Start(
                (AnimTrack *)m_riderTracks[gCrashFallTrack[m_crash.m_fall]],
                now, (int)m_curPose);
          } else {
            m_crash.m_fall = CrashBody::FALL_AIR;
            m_player.Start(
                (AnimTrack *)
                    m_riderTracks[gCrashFallTrack[CrashBody::FALL_AIR]],
                now, (int)m_curPose);
          }
          m_crash.m_nextTracks = 0;
        } else if (m_crashAsk == -3) {
          m_crashAsk = 2;
          m_crash.m_fall = CrashBody::FALL_THROWN;
          m_player.Start(
              (AnimTrack *)
                  m_riderTracks[gCrashFallTrack[CrashBody::FALL_THROWN]],
              now, (int)m_curPose);
          m_crash.m_nextTracks = 0;
        } else if (m_crashAsk == -4) {
          m_crashAsk = 2;
          if (m_bike->m_rz <= 0) {
            m_crash.m_fall = CrashBody::FALL_SLIDE_OTHER;
          } else {
            m_crash.m_fall = CrashBody::FALL_SLIDE;
          }
          m_player.Start(
              (AnimTrack *)m_riderTracks[gCrashFallTrack[m_crash.m_fall]], now,
              (int)m_curPose);
          m_crash.m_nextTracks = 0;
        }
        d = m_bike;
        m_crashAsk = 0;
        if (d->m_human) {
          ((CobjetMotoHumain *)d)->Crash(0);
        } else {
          ((MotoAi *)d)->Crash();
        }
        m_poseSet = 0;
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
          pl->Start((AnimTrack *)m_riderTracks[k], now, (int)m_curPose);
        }
        m_startTrack = none;
      } else if (e) {
        if (m_trickState) {
          e->m_seqDone = k;
        } else {
          if (e->m_seqDone != k) {
            if (e->m_seqDone < m_3DE - FIRST_TRICK_TRACK) {
              m_trick = e->m_seqDone + FIRST_TRICK_TRACK;
              if (!still && !m_trickTime) {
                if (m_index != k && gTrickMsg) {
                  ((TrickMsg *)gTrickMsg)
                      ->Show(m_index, m_trick - FIRST_TRICK_TRACK);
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
            m_player.Start((AnimTrack *)m_riderTracks[m_trick], now,
                           (int)m_curPose);
            m_trickState = TRICK_PLAYING;
            m_trickSfx = 0;
            gRace->m_cameras[m_index]->m_swingState = Camera::SWING_TRICK;
          }
        }
      }
    }
  }
  pl = &m_player;
  if (show && m_3DE > FIRST_TRICK_TRACK && m_trick >= FIRST_TRICK_TRACK) {
    // the tricks from 26 on have messages
    TrickName *t = &gTrickMessages[m_trick - FIRST_TRICK_TRACK];

    if (t->m_name) {
      int id;
      Screen *f;
      HudText *x;

      if (m_trickText) {
        ((HudText *)m_trickText)->m_life = 1;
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
    ((Anim *)l)->EasePoseListed(m_curPose, 1, &D_800C75D0_s);
    m_chains = pl->m_track->m_sound;
    done = !m_player.m_on;
    if (m_trickState) {
      TrickName *t = &gTrickMessages[m_trick - FIRST_TRICK_TRACK];
      u32 start = pl->m_start;
      u32 len = pl->m_track->m_length;
      u32 el = now - start; // before the still test: the branch's delay slot

      if (!still) {
        if (el > len >> 1 && !m_trickSfx) {
          SfxPlay(t->m_sfx, 0x7F);
          m_trickSfx = 1;
        }
        if (done) {
          m_trickPoints = t->m_score;
          if (m_index != -1 && gTrickMsg) {
            ((TrickMsg *)gTrickMsg)
                ->SetState(m_index, TrickMsg::STATE_SCORED, 2000,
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
          if (m_index != -1 && gTrickMsg) {
            ((TrickMsg *)gTrickMsg)
                ->SetState(m_index, TrickMsg::STATE_HALF_SCORED, 2000, h);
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
    if (m_poseSet || !m_curPose) {
      if (m_crashing) {
        m_curPose = &p[1];
      } else {
        int k = m_info->m_category;

        if ((u32)(k - 5) < 2) {
          Rider()->AnimFromInput(this, (Pose *)p);
        } else {
          Rider()->AnimRide(this, (Pose *)p, k != 1);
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
        Rider()->AnimHold(this, (Pose *)p);
      } else {
        Rider()->AnimRide(this, (Pose *)p, k == 2);
        if (!m_crashAsk) {
          m_chains = 0xF;
        }
      }
    } else if (IsFar(d)) {
      m_curPose = &p[1];
    }
  }
  if (still) {
    m_airFrames = 0;
  }
  if (m_poseSet) {
    ((Anim *)l)->EasePoseListed(m_curPose, 0x18, &gRiderPartIds);
  } else {
    ((Anim *)l)->SetAnglesListed(m_curPose, 0x18, &gRiderPartIds);
    m_poseSet = 1;
  }
}

void RaceEntry::Restart() {
  Reset();
  m_putBack = 0;
  m_trickText = 0;
  m_trick = FIRST_TRICK_TRACK;
}

// The animation's third channel
static inline AnimChannel *Chan39Of(Anim *l) { return &l->m_chans[2]; }

// Both cameras placed at a model's position
static inline void PlaceShadows(RaceEntry *o, MotoBase *d) {
  Vector3 v = ((Cobjet *)d)->m_pos;

  o->m_shadows.Place(&v);
  o->m_riderShadow.Place(&v);
}

/* A bike's state reset: its sound stopped, its controls cleared, its cameras
 * placed. */
void RaceEntry::Reset() {
  Anim *l;
  AnimChannel *c;

  m_hidden = 0;
  m_neighbourTime = -10000;
  m_534 = 0;
  if (m_cockpit) {
    ((Cockpit *)m_cockpit)->Reset(this);
  }
  Rider()->Reset();
  m_poseSet = 0;
  m_crashAsk = 0;
  m_crashStart = 0;
  m_crashing = 0;
  m_crashDone = 0;
  l = &m_anim;
  Chan39Of(l)->m_flags &= ~AnimChannel::FLAG_PARENT_MATRIX_SET;
  c = Chan39Of(l);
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
    PlaceShadows(this, m_bike);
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
 * the tricks' table (from D_800C72C0) and the tricks' names and scores
 * (chunk_57's TrickMsg::Show reads them). */
PadHandlers gMr3PadHandlers[2] = {
    {(int *)gPadPort0,
     (void *)PadConnection,
     {{(void *)PadUp, (void *)PadDown, (void *)PadSteerLeft,
       (void *)PadSteerRight, (void *)PadView, (void *)PadThrottle,
       (void *)PadBrake, (void *)PadRearView, (void *)PadGearDown,
       (void *)PadHorn, (void *)PadGearUp, (void *)PadBoost, (void *)PadStart,
       0, (void *)PadFrame}},
     {{0,
       0,
       0,
       0,
       0,
       (void *)PadThrottle,
       (void *)PadBrake,
       0,
       (void *)PadGearDown,
       (void *)PadHorn,
       (void *)PadGearUp,
       (void *)PadBoost,
       (void *)PadStart,
       0,
       0,
       0,
       (void *)PadSteerAxis,
       (void *)PadPitchAxis,
       0,
       (void *)PadThrottleAxis,
       (void *)PadFrame}}},
    {(int *)gPadPort1,
     (void *)PadConnection,
     {{(void *)PadUp, (void *)PadDown, (void *)PadSteerLeft,
       (void *)PadSteerRight, (void *)PadView, (void *)PadThrottle,
       (void *)PadBrake, (void *)PadRearView, (void *)PadGearDown,
       (void *)PadHorn, (void *)PadGearUp, (void *)PadBoost, (void *)PadStart,
       0, (void *)PadFrame}},
     {{0,
       0,
       0,
       0,
       0,
       (void *)PadThrottle,
       (void *)PadBrake,
       0,
       (void *)PadNone0,
       (void *)PadHorn,
       (void *)PadNone1,
       (void *)PadBoost,
       (void *)PadStart,
       0,
       0,
       0,
       (void *)PadSteerAxis,
       (void *)PadPitchAxis,
       0,
       (void *)PadThrottleAxis,
       (void *)PadFrame}}},
};
// The word after the second table (nothing here reads it)
void *D_800C72EC[1] = {(void *)2};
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
int D_800C7518 = 24; // the count

/* Was chunk_40 (docs/matching/issue-41-langimg-chunk40.md) */

// A list and its length
struct AnimChannelList {
  int *m_list;
  int m_n;
};
// The lists to sort (this file's data, below)
extern AnimChannelList gAnimSortLists[4];

extern "C" {
extern int gAnimIkStage;
void AnimSolveChains(void *x, Anim *o, int f);
int IntCompare(int *a, int *b);
void CobjetSetLodList(Cobjet *o, int n, int *parts);
extern short gAcosTable[]; // angles by cosine
extern int gRiderPartIds;
}

static inline void SVecZeroBack(short *v) {
  v[2] = 0;
  v[1] = 0;
  v[0] = 0;
}

/* Two animations' frames set. */
void FaceAnim::SetFrames(int f, int g) {
  SetFrame(f);
  this[1].SetFrame(g);
}

/* Entry i's bike's model parts set from the race's m_0C. Its address is written
 * as the array's plus i: m_entries[i] adds the race's address to the index, the
 * original the other way round. */
void CModuleMr3::SetBikeLods(int i) {
  SetObjectLods((Cobjet *)(m_race->m_entries + i)->m_bike);
}

void CModuleMr3::SetObjectLods(Cobjet *c) {
  CobjetSetLodList(c, 2, (*(RaceInfo **)&m_race->m_0C)->m_parts);
}

/* An object's n parts set from a list. */
void CobjetSetLodList(Cobjet *o, int n, int *parts) {
  int i;

  if (o->AllocLods(n)) {
    for (i = 0; i < n; i++) {
      o->m_lods[i] = parts[i];
    }
    o->m_flags &= ~0x12;
  }
}

// A vector of the model m at byte offset off

/* The wheels' and parts' positions for the flags (1, 2, 4, 8) kept for the
 * next frame, then the parts' two-bone chains (the channels 11, 13, 4 and 6)
 * solved and turned. */
void AnimSolveChains(void *x, Anim *o, int f) {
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

static inline int EntryKind(RaceEntry *b) {
  int k = b->m_bits.m_kind;

  return k;
}

// a - b, all six loads first
static inline Vector3 *VecDiff(Vector3 *d, Vector3 *a, Vector3 *b) {
  long ax = a->vx;
  long ay = a->vy;
  long az = a->vz;
  long bx = b->vx;
  long by = b->vy;
  long bz = b->vz;

  ax -= bx;
  ay -= by;
  az -= bz;
  d->vx = ax;
  d->vy = ay;
  d->vz = az;
  return d;
}

static inline FaceAnim *LodFaces(FaceAnim (*a)[2], int s) { return a[s]; }

/* A bike drawn: its animation through its pointer to member (twice with a
 * shadow), or its model alone. */
void CModuleMr3::BikeDraw(int x, RaceEntry *b, Matrix *eye, int noAnim,
                          int mode, int draw) {
  int on = 1;
  Anim *a = &b->m_anim;
  int f, n, kind, lod;

  gAnimDrawByKind[1] = m_replaying ? &Anim::DrawKind1Lit : &Anim::DrawKind1;
  f = b->m_grid & 7;
  n = b->m_0A;
  kind = EntryKind(b);
  lod = 0;
  if (kind == 3) {
    Race *r;

    r = m_race;
    on = 0;
    if (b == RaceGetEntry(r, r->m_kind3Entries[0])) {
      if (((ReplayPath *)&gMr3PlaybackPathSmall)->HasFrames() ||
          b->m_flagBytes[1] == kind) {
        r = m_race;
        if ((r->m_mode & Race::MODE_TIME_ATTACK) ||
            (r->m_mode == Race::MODE_TRAINING_SHADOW &&
             RaceGetEntry(r, r->m_humanEntries[0])->m_lap >= 0)) {
          on = 1;
        }
      }
    }
  }
  if (on) {
    Matrix out, r1, m6;
    Vector3 d;

    r1 = *b->BikeObject()->m_matp;
    m6 = eye[3];
    m6.Mul(&r1, &out);
    {
      Vector3 *mt, *et;

      mt = (Vector3 *)r1.t;
      et = (Vector3 *)m6.t;
      VecDiff(&d, mt, et);
    }
    d.RotateGte((Vector3 *)out.t);
    ((Vector3 *)out.t)->MulFix(0x100);
    if (EntryKind(b) == 1) {
      if (m_race->m_mode & Race::MODES_TWO_PLAYERS) {
        mode = 2;
      } else {
        mode = 3;
      }
    }
    if ((unsigned int)(mode - 2) < 2) {
      int sel = mode == 2;

      a->SetModel(m_lods->m_models[lod][sel]);
      LodFaces(m_lods->m_faces, sel)->SetFrames(n, f);
      a->m_clutAdd = f;
      r1.Identity();
      a->PoseMatrices(&r1);
      if (!noAnim) {
        a->Positions();
        if (b->m_chains) {
          AnimSolveChains(this, a, b->m_chains);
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
        gEnvMap.m_texture = (VrmTexture *)gVrmTable[k];
        spr = &gEnvMap;
        if (m_replaying) {
          gEnvMap.m_model = b->BikeObject()->m_matp;
          EnvMapSetMatrix(spr);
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
            m6 = eye[3];
            m6.Mul(&r1, po);
            {
              Vector3 *mt, *et;

              mt = (Vector3 *)r1.t;
              et = (Vector3 *)m6.t;
              VecDiff(&d, mt, et);
            }
            d.RotateGte((Vector3 *)po->t);
            ((Vector3 *)po->t)->MulFix(0x100);
            if (m_replaying) {
              spr->m_model = &r1;
              EnvMapSetMatrix(spr);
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
      ModelDraw(gModels->m_items[o->m_lods[i]], o->m_matp);
    }
  }
}

// A short vector widened, all three loads first
static inline void SVecWiden(Vector3 *d, short *s) {
  int x = s[0];
  int y = s[1];
  int z = s[2];

  d->vx = x;
  d->vy = y;
  d->vz = z;
}

// A pose's root position, widened (built in the caller's temporary, so the
// shift's result goes straight into a fresh vector in the first slot)
static inline Vector3 PoseRoot(Pose *sq) return d {
  SVecWiden(&d, (short *)sq->m_positions + 8);
}

/* A bike's crash steps. The crash state is re-read through its byte field (its
 * sign extension), the shape's position copied field by field, the translation
 * set through an inline taking the matrix (offsets from it in $s0), and the
 * timeline's address in a local before the first call. No do { } while (0)
 * around VecAdd: its loop note made the copy's first insn a barrier, so the
 * load of w.vx couldn't take &p->m_328's addiu into its delay slot. The
 * vectors are block-local: the first block's t and the rider's t share slot 0,
 * each built in place without its address in a register. */
void RaceEntry::CrashStep(int dt) {
  int done = 0;

  if (m_crashStart) {
    m_crashing = 1;
    CrashStart();
  }
  if (m_crashing) {
    m_crash.Step(dt);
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
          Vector3 t = PoseRoot(sq) << 12 - m_anim.m_model->m_shift;
          Vector3 u, w;

          ((AnimTrackPlayer *)g)
              ->Start((AnimTrack *)m_riderTracks[k], gTimer.m_gameTime, 0);
          ((AnimTrackPlayer *)g)->Play(gTimer.m_gameTime);
          m_curPose = sq;
          SVecWiden(&w, (short *)sq->m_positions + 8);
          new (&u) Vector3(w << 12 - m_anim.m_model->m_shift);
          Vector3 y = -u + t;
          m_crash.m_riderMatrix.Rotate(&y, &w);
          w += *((Vector3 *)m_crash.m_riderMatrix.t);
          m_crash.m_riderPos.Set(w);
          m_crash.m_riderMatrix.SetTrans(m_crash.m_riderPos);
          m_anim.SetAnglesListed(m_curPose, 0x18, &gRiderPartIds);
          m_anim.m_chans[2].m_offset.Set(0, 0, 0);
        } else if (k >= 0) {
          m_player.Start((AnimTrack *)m_riderTracks[k], gTimer.m_gameTime,
                         (int)m_crash.m_owner->m_curPose);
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
  m_crash.Start((int)&q->m_baseVelocity, q->m_bodyColl, q->m_onGround, this,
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
      *(SVECTOR *)&m_bike->m_rx = m_startAngles;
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
            m_bike->m_rx = 0;
            m_bike->m_ry = a;
            m_bike->m_rz = 0;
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
      qsort(gAnimSortLists[i].m_list, gAnimSortLists[i].m_n, 4,
            (int (*)(const void *, const void *))IntCompare);
    }
  }
};

/* The lists of indices (Anim::SetAnglesListed's), this file's .data
 * (0x800C751C), and the lists with their lengths, sorted by qsort */
int D_800C751C[6] = {0, 1, 21, 22, 23, 24};
int D_800C7534[15] = {3, 10, 2, 8, 9, 4, 5, 6, 7, 11, 12, 13, 14, 15, 16};
int gRiderPartIds_tab[24] __asm__("gRiderPartIds") = {
    0,  19, 20, 17, 18, 2, 3, 8, 9,  10, 11, 13,
    12, 14, 15, 16, 4,  6, 5, 7, 27, 28, 29, 30};
int D_800C75D0[1] = {1};
AnimChannelList gAnimSortLists[4] = {
    {D_800C751C, 6},
    {D_800C7534, 15},
    {gRiderPartIds_tab, 24},
    {D_800C75D0, 1},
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
 * (AnimSolveChains: 1 while it solves them, 2 after), a word nothing reads. */
extern "C" {
int gReplayIntroSkipFlag;
int gMotoUnusedLong;
int gAnimIkStage;
int gBikesUnused;
}
AnimListsSort gAnimListsSorted;
