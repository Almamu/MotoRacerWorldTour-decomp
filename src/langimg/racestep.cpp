#include "common.h"
#include "langimg/bike.h"
#include "langimg/bikesound.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/mr3.h"
#include "langimg/particle.h"
#include "langimg/race.h"
#include "langimg/racehud.h"
#include "langimg/replay.h"
#include "langimg/rumble.h"
#include "langimg/scenesound.h"
#include "langimg/seq.h"
#include "langimg/sfx.h"
#include "langimg/skidmark.h"
#include "langimg/spadstack.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/traffic.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include <libgte.h>
#include <stdlib.h>

/* The game's code built with GCC 2.91.66: more of the race
 * (docs/matching/issue-36-langimg-chunk35.md). */

// An entry back at the start, with row timesRow's times cleared
inline void CModuleMr3::RestartRacer(RaceEntry *entry, TrackSections *sections,
                                     int timesRow) {
  int j;

  entry->SetMode(RaceEntry::MODE_RUNNING);
  entry->m_nextGate = 1;
  if (sections->m_lastGate <= 0) {
    entry->m_nextGate = 0;
  }
  entry->m_lap = 0;
  entry->m_time = 0;
  for (j = 0; j < RACE_MAX_LAPS; j++) {
    u32 *lapTimes = m_race->m_lapTimes[timesRow];

    lapTimes[j] = (u32)-1;
  }
  for (j = 0; j < TRACK_MAX_GATES; j++) {
    // The race's address moved j splits along, then row timesRow of that: the
    // original adds j * 8 (a RaceSplit's size) to the race and then the row's
    // base (0x1E8 / 0x1A8). Through m_splits[timesRow][j] GCC adds the base
    // first; written as one sum, CSE folds the base into the stores' offsets.
    RaceSplit *split = (RaceSplit *)(j * 8 + (int)m_race);

    split = ((Race *)split)->m_splits[timesRow];
    split->m_time = -1;
    split->m_lap = 0;
  }
}

// The race restarted (and the ghost kept, in a ghost race); with the cheat, the
// last lap's time shown. The -1 test kept in an if of its own (GCC folds
// lapTime > 0 && lapTime != -1 to the first test).
void CModuleMr3::LapRestart(int index, RaceEntry *entry) {
  TrackSections *sections = &m_race->m_sections;

  if (m_race->m_mode == Race::MODE_TRAINING_SHADOW) {
    RaceEntry *ghost;

    KeepGhost();
    ShowGhost();
    s_ghostReplay.Rewind();
    s_recordingPath.Clear();
    ghost = m_race->EntryAt(m_race->m_ghostEntries[0]);
    entry->m_toLine = 0;
    entry->m_pointsRun = 0;
    ghost->m_toLine = 0;
    ghost->m_pointsRun = 0;
    RestartRacer(ghost, sections, 1);
    ghost->m_pt = m_race->m_sections.m_gates[0].m_pt;
    ghost->m_sec = m_race->m_sections.m_gates[0].m_sec;
    ghost->m_startTrack = -1;
    ghost->m_bike->m_pos.Set(entry->m_bike->m_pos);
    ghost->m_bike->m_lastPos.Set(ghost->m_bike->m_pos);
    ghost->m_bike->PlaceColl(m_coll);
    m_script->Set(0, Mr3ScriptStep::KIND_WAIT, SECONDS(5), 0, 0);
    m_script->Set(1, Mr3ScriptStep::KIND_HIDE_PLACES, -1, 0, 0);
    m_script->Start(this, 0);
  }
  if (gGameState.m_cheats & (1 << GameState::CHEAT_TIMERS)) {
    int lap = entry->m_lap;

    if (lap == 1) {
      int lapTime = m_race->m_lapTimes[index][0];

      if (lapTime > 0) {
        if (lapTime != -1) {
          char text[16];

          TimeToStr(text, lapTime, 0);
          // the message's kind is the lap (1); 0xFFFF its colour
          Message(text, SECONDS(12), entry->m_index, lap, RGB(0xFF, 0xFF, 0),
                  -1);
        }
      }
    }
  }
  RestartRacer(entry, sections, 0);
}

/* A gate passed: its time and lap stored, then, with showGap, the gap to the
 * racer one place ahead kept in the hooked racer's pair and shown. other, the
 * racer at the other end of the gap, is also the place passed to
 * RaceGap::SetTime (group D29): it then prefers the argument's $a3, which it
 * holds from its -1 on, as the original's (where the -1 tests compare with
 * it), and the lap and j take $t2 and $t1. */
void CModuleMr3::EntryGateTime(int index, RaceEntry *entry, int gate,
                               int showGap) {
  Mr3Pair *gap;
  RaceSplit *split = &m_race->m_splits[index][gate];
  u32 now = entry->m_time;
  int lap, player, other;
  u32 gapTime;

  split->m_time = now;
  lap = entry->m_lap;
  split->m_lap = lap;
  if (showGap) {
    other = -1;
    player = entry->m_index;
    gap = 0;
    if (player != -1) {
      if (m_race->m_placeOf[index] > 0) {
        int j = m_race->m_byPlace[m_race->m_placeOf[index] - 1];
        RaceSplit *aheadSplit = &m_race->m_splits[j][gate];
        u32 aheadTime = aheadSplit->m_time;

        if (aheadTime != (u32)-1 && aheadSplit->m_lap == lap) {
          other = j;
          gap = &m_gaps[player];
          gap->m_behind = other;
          {
            int behindPlace = m_race->m_placeOf[gap->m_behind];

            gap->m_behindPlace = behindPlace;
          }
          gap->m_behindTime = aheadSplit->m_time;
          gap->m_ahead = index;
          {
            int aheadPlace = m_race->m_placeOf[gap->m_ahead];

            gap->m_aheadPlace = aheadPlace;
          }
          gapTime = aheadTime - now;
          gap->m_aheadTime = split->m_time;
        }
      }
    } else if (m_race->m_placeOf[index] > 0) {
      int j = m_race->m_byPlace[m_race->m_placeOf[index] - 1];
      int aheadPlayer = m_race->EntryAt(j)->m_index;

      if (aheadPlayer != -1) {
        RaceSplit *aheadSplit = &m_race->m_splits[j][gate];
        u32 aheadTime = aheadSplit->m_time;

        if (aheadTime != (u32)-1 && aheadSplit->m_lap == lap) {
          player = aheadPlayer;
          gap = &m_gaps[player];
          gap->m_behind = j;
          {
            int behindPlace = m_race->m_placeOf[gap->m_behind];

            gap->m_behindPlace = behindPlace;
          }
          other = index;
          gap->m_behindTime = aheadSplit->m_time;
          gap->m_ahead = other;
          {
            int aheadPlace = m_race->m_placeOf[gap->m_ahead];

            gap->m_aheadPlace = aheadPlace;
          }
          gapTime = now - aheadTime;
          gap->m_aheadTime = split->m_time;
        }
      }
    }
    if (other != -1) {
      u32 laterTime = gap->m_aheadTime;

      if (laterTime < gap->m_behindTime) {
        int behind = gap->m_behind;

        gap->m_behind = laterTime;
        gap->m_aheadTime = behind;
      }
      if (!m_replaying) {
        other = m_race->m_placeOf[other] +
                '1'; // the place, as the call's character
        if (Singleton<RaceGap>::Get()) {
          Singleton<RaceGap>::Get()->SetTime(player, gapTime, other);
        }
      } else {
        int captionFlag = 0;

        // motocross, supercross and speed, but for tracks 14 and 15
        if ((u32)(m_race->m_settings->m_discipline -
                  RaceSettings::DISCIPLINE_MOTOCROSS) < 3 &&
            gGameState.m_track != 14) {
          captionFlag = gGameState.m_track != 15;
        }
        m_gameMenu->ShowCaption("Replay_DifPilot", SECONDS(5), 1, (int)gap, 0,
                                captionFlag);
      }
    }
  }
}

int CModuleMr3::RaceStart() {
  int i, j;
  RaceEntry *entry = m_race->m_entries;

  for (i = 0; i < RACE_MAX_ENTRIES; entry++, i++) {
    if (entry->Racing()) {
      entry->SetMode(RaceEntry::MODE_RUNNING);
      entry->m_time = 0;
      entry->m_lap = -1;
      if (m_race->m_settings->m_gridLap ||
          (m_race->m_mode & Race::MODES_STUNTS)) {
        entry->m_lap = 0;
      }
      for (j = 0; j < RACE_MAX_LAPS; j++) {
        m_race->m_lapTimes[i][j] = (u32)-1;
      }
      for (j = 0; j < TRACK_MAX_GATES; j++) {
        m_race->m_splits[i][j].Clear();
      }
    }
  }
  // the sequences of modes 5 to 7 reset, the steps' sequence 9 started (their
  // meaning isn't known)
  m_seqs->Reset(5);
  m_seqs->Reset(6);
  m_seqs->Reset(7);
  if (m_steps->m_seqs[9]) {
    m_steps->m_seqs[9]->Start(1, 0, -1);
  }
  m_race->m_hudRedraw = 1;
  m_steps->m_stepRunning = 1;
  if (m_race->m_mode & Race::MODES_GHOST) {
    s_ghostReplay.Rewind();
    s_recordingPath.Clear();
  }
  return 1;
}

void CModuleMr3::RestartSounds() { Sfx::RestartRace(); }

// The matrix's translation through a pointer local declared in a block around
// the two axes: the original spills it to a slot of its own after the matrix's
// and the first vector's (as m.Trans() GCC kept it as the matrix plus
// 0x14; declared at the loop's top, its slot came first).
void CModuleMr3::SoundsUpdate(int all) {
  int screens = 1;
  int i;

  // two rows of screens (above and below, or side by side): two listeners
  if ((u32)(gDisplayTable.GetDisplay(m_display)->m_screens.m_layout -
            ScreenList::LAYOUT_ABOVE_BELOW) < 2) {
    screens = 2;
  }
  for (i = 0; i < screens; i++) {
    Camera *camera = m_cameras[i];
    Vector3 pos, velocity, front, top;
    Matrix inverse;
    Vector3 turned, axisZ, axisY;

    if (!camera) {
      continue;
    }
    inverse = camera->m_inverse;
    pos.Set(camera->m_pos);
    velocity.Set(camera->m_speed);
    axisZ.Set(0, 0, ONE);
    {
      Vector3 *translation = inverse.Trans();

      inverse.Apply(&axisZ, translation, &turned);
      front.Set(turned);
      axisY.Set(0, ONE, 0);
      inverse.Apply(&axisY, translation, &turned);
      top.Set(turned);
    }
    Sfx::SetListener(i, &pos, &velocity, &front, &top);
    SceneSounds::UpdatePlayer(i, camera);
    if (all) {
      int j;
      RaceEntry *entry = m_race->m_entries;

      for (j = 0; j < RACE_MAX_ENTRIES; j++, entry++) {
        if (entry->Racing()) {
          int distance;

          turned.SetDiff(entry->m_bike->m_pos, pos);
          distance = turned.Length();
          if (screens == 1 || (screens == 2 && i == j)) {
            BikeSounds::UpdateBike(j, entry, distance);
          }
        }
      }
    }
  }
}

/* A guest: Race's (race.cpp, another object), among the race's step,
 * where the original has it. */

// The squared distance between two vectors, each axis in 64ths and clamped to
// 0x6882 so the sum can't overflow (3 * 0x6882 * 0x6882 is just under 2^31).
// dy's square in a variable of its own (dySq): squared in place it took another
// register.
int Race::DistanceSq(Vector3 *a, Vector3 *b) {
  int dx = a->vx;
  int dy = a->vy;
  int dz = a->vz;
  int dxSq, dySq;

  dx -= b->vx;
  dy -= b->vy;
  dz -= b->vz;

  dx = Abs(dx);
  dx >>= 6;
  if (dx > 0x6882) {
    dx = 0x6882;
  }
  dxSq = dx * dx;
  dy = Abs(dy);
  dy >>= 6;
  if (dy > 0x6882) {
    dy = 0x6882;
  }
  dySq = dy * dy;
  dz = Abs(dz);
  dz >>= 6;
  if (dz > 0x6882) {
    dz = 0x6882;
  }
  dz *= dz;
  return dxSq + dySq + dz;
}

/* The bikes' collisions, pair by pair. RaceEntry::Bump takes the other bike's
 * model itself as a fourth argument, after its two vectors. */
void CModuleMr3::Collide() {
  int i, k;
  RaceEntry *entry, *other;

  entry = m_race->m_entries;
  for (i = 0; i < RACE_MAX_ENTRIES; i++, entry++) {
    if (entry->Racing()) {
      entry->ClearHits();
      if (entry->m_bike->m_human) {
        ((CobjetMotoHumain *)entry->m_bike)->m_inSlipstream = 0;
      }
    }
  }
  other = m_race->m_entries;
  for (k = 0; k < RACE_MAX_ENTRIES - 1; k++, other++) {
    if (other->Racing() && other->Kind() != RaceEntry::KIND_GHOST) {
      for (i = k + 1, entry = &m_race->m_entries[i]; i < RACE_MAX_ENTRIES;
           i++, entry++) {
        if (entry->Racing() && entry->Kind() != RaceEntry::KIND_GHOST) {
          MotoBase *otherBike = other->m_bike;
          MotoBase *bike = entry->m_bike;

          // within 5 points along the track of each other
          if (!m_track->HasGates() || other->Near(entry, m_track, 5)) {
            int distanceSq = Race::DistanceSq(&otherBike->m_pos, &bike->m_pos);

            // closer than 64 64ths (4096 units)
            if (distanceSq < 64 * 64) {
              other->AddHit(i);
              entry->AddHit(k);
            }
            if (otherBike->m_human || bike->m_human) {
              Slipstream(other, entry, distanceSq);
            }
          }
        }
      }
    }
  }
  entry = m_race->m_entries;
  for (i = 0; i < RACE_MAX_ENTRIES; i++, entry++) {
    if (entry->Racing()) {
      ((Traffic *)m_traffic)->Collide(entry);
    }
  }
  entry = m_race->m_entries;
  for (i = 0; i < RACE_MAX_ENTRIES; i++, entry++) {
    if (entry->Racing() && entry->HasHits()) {
      int hit = entry->TakeHit();

      if (hit != -1) {
        MotoBase *hitBike = (MotoBase *)m_race->m_entries[hit].m_bike;

        if (!entry->m_crashing && !m_race->m_entries[hit].m_crashing) {
          entry->Bump(&hitBike->m_pos, &hitBike->m_baseVelocity, hitBike);
        }
      }
    }
  }
}

void CModuleMr3::Slipstream(RaceEntry *entry, RaceEntry *other,
                            int distanceSq) {
  // closer than 448 64ths (28672 units, 7 * 4096)
  if (distanceSq <= 448 * 448) {
    CobjetMotoHumain *rider = (CobjetMotoHumain *)entry->m_bike;

    if (!rider->m_human) {
      RaceEntry *swap = entry;

      entry = other;
      other = swap;
      rider = (CobjetMotoHumain *)entry->m_bike;
    }
    rider->Slipstream((CobjetMotoHumain *)other->m_bike, 1);
  }
}

// The particles (gParticles' kinds) by the rear wheel's surface: the skid's
// (only the first read), then the wheel's spray's
int gSkidSounds[8] = {0, -1, -1, -1, -1, -1, -1, -1};
int gEngineSounds[8] = {0, 2, 10, 10, -1, -1, -1, -1};

/* The bikes' sounds and smoke: a crash's sound, the skid when braking hard (by
 * the race's kind), the smoke behind, and the engine by its revs. */
// forward: (0, 0, -ONE) turned by angles into r, plus r's translation
// (zeroed). The two turns take their slots from two forms: the first block's r
// and angles at 0x48 and 0x68 with axis (0x70) the inline's, which stays
// allocated, so the second block's r and axis go to 0x80 and 0xA0.
inline void Matrix::ForwardOf(SVector *angles, Vector3 *forward) {
  Vector3 axis;

  Rotation(angles);
  t[0] = t[1] = t[2] = 0;
  axis.Set(0, 0, -ONE);
  Rotate(&axis, forward);
  *forward += *((Vector3 *)t);
}
// The same with r the inline's own (the second block's form)
inline void SVector::Forward(Vector3 *forward) {
  Matrix r;
  Vector3 axis;

  r.Rotation(this);
  r.t[0] = r.t[1] = r.t[2] = 0;
  axis.Set(0, 0, -ONE);
  r.Rotate(&axis, forward);
  *forward += *r.Trans();
}
void CModuleMr3::BikeEffects() {
  int i;
  RaceEntry *entry;

  for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
    MotoBase *bike;
    Matrix *matrix;
    int surface;
    int onGround;
    int speed;
    int speedChange;
    Vector3 *rearPos;
    Vector3 *lastRearPos;
    Vector3 *forwardAxis;
    Vector3 point;     // 0x18
    Vector3 direction; // 0x28
    Vector3 forward;   // 0x38

    if (entry->Racing()) {
      bike = entry->m_bike;
      matrix = bike->m_matp;
      surface = bike->RearSurface() & COLL_SURFACE_MASK;
      if (entry->m_crashStart) {
        int particle;

        point.Set(0, ONE, 0);
        // m_motorKind tested twice: the original's second test (bnez) after
        // the 5
        particle = bike->m_motorKind ? 5 : 6;
        if (bike->m_motorKind || surface == CollFace::SURFACE_LOW_GRIP) {
          gParticles.Emit(particle, &bike->m_pos, &bike->m_pos, &point,
                          METRES_PER_SECOND(1));
        }
      }
      if (entry->m_crashing) {
        continue;
      }
      onGround = bike->m_onGround;
      direction.Set(0, 0, FIXED(1.5));
      matrix->Rotate(&direction, &point);
      point += *matrix->Trans();
      {
        Matrix r;
        SVector angles;

        angles.vx = DEGREES(30); // about x
        angles.vy = 0;
        angles.vz = 0;
        r.ForwardOf(&angles, &forward);
      }
      direction.Set(forward);
      matrix->Rotate(&direction, &direction);
      speed = bike->m_forwardSpeed;
      // The address in a local declared after `rearPos` and `lastRearPos`, set
      // here: its spill slot (0xBC) then comes before `matrix->t`'s (0xC0), as
      // the original's.
      forwardAxis = &bike->m_forwardAxis;
      // speedChange before the call, as the original (its subu in the call's
      // delay slot)
      speedChange = speed - bike->m_lastForwardSpeed;
      forward.SetNeg(*forwardAxis);
      direction.Set(forward);
      rearPos = &bike->m_rearPos;
      lastRearPos = &bike->m_lastRearPos;
      if (bike->m_braking && (onGround & MotoBase::GROUND_BACK)) {
        switch (m_race->m_settings->m_discipline) {
        case RaceSettings::DISCIPLINE_MOTOCROSS:
        case RaceSettings::DISCIPLINE_SUPERCROSS:
        case RaceSettings::DISCIPLINE_FREESTYLE:
          // A workaround: the do { } while (0) weighs this use of speedChange
          // as a loop's, so its priority (3 * 10 / 73) beats entry's (4 * 29 /
          // 327) and speedChange takes $s5 before entry, as the original.
          // Without it entry takes $s5 (11 off).
          do {
            if (speedChange < -METRES_PER_SECOND(0.5)) {
              gParticles.Emit(4, rearPos, lastRearPos, &direction,
                              speed + METRES_PER_SECOND(0.2));
            }
          } while (0);
          break;
        case RaceSettings::DISCIPLINE_SPEED:
        case 4: // the unnamed discipline
        case RaceSettings::DISCIPLINE_DRAGSTER:
        case RaceSettings::DISCIPLINE_TRAFFIC:
          if (speedChange < -METRES_PER_SECOND(1) && !surface) {
            int particle = gSkidSounds[0];

            // The original's dead `andi $v0, $v0, 0x3` after the call: two
            // identical arms that jump2 cross-jumps (a workaround; the source's
            // arms presumably differed).
            if (rand() & 3) {
              gParticles.Emit(particle, rearPos, lastRearPos, &direction,
                              speed);
            } else {
              gParticles.Emit(particle, rearPos, lastRearPos, &direction,
                              speed);
            }
          }
          break;
        }
      }
      {
        SkidMarks *skidMarks = Singleton<SkidMarks>::Get();

        if (skidMarks->m_nodes) { // allocated
          if (!bike->m_braking) {
            entry->m_smoke = -1;
          } else if (!(onGround & MotoBase::GROUND_BACK) ||
                     !(speedChange < -METRES_PER_SECOND(0.2))) {
            entry->m_smoke = -1;
          } else {
            int skidWidth = entry->m_skidWidth;
            Matrix *bikeMatrix = bike->m_matp;

            if (bike->m_wasBraking && entry->m_smoke != -1) {
              // the wheel moved up or down by 0x334 (FIXED(0.2) + 1) or more
              if (Abs(rearPos->vy - lastRearPos->vy) >= 0x334) {
                entry->m_smoke = -1;
              } else {
                entry->m_smoke = skidMarks->Add(entry->m_smoke, bikeMatrix,
                                                rearPos, skidWidth);
              }
            } else {
              entry->m_smoke = skidMarks->Start(bikeMatrix, rearPos, skidWidth);
            }
          }
        }
      }
      if (onGround & MotoBase::GROUND_BACK) {
        int groundSpeed;
        int wheelSlip;
        int spray;
        Vector3 sprayDirection; // 0x48
        Vector3 sprayForward;   // 0x58
        int wheelSpeed;

        // m_wheelSpeed read before groundSpeed's clamp into its own value: the
        // subtraction on both sides of the branch (one in the delay slot),
        // wheelSlip in $s3
        groundSpeed = bike->m_forwardSpeed;
        wheelSpeed = bike->m_wheelSpeed;
        if (groundSpeed < 0) {
          groundSpeed = 0;
        }
        wheelSlip = wheelSpeed - groundSpeed;
        spray = wheelSlip < 0 ? 0 : wheelSlip;
        if (bike->m_motorKind) {
          if (spray < groundSpeed) {
            spray = groundSpeed;
          }
        } else {
          spray >>= 2;
        }
        spray >>= 4;
        if (!(u8)bike->m_motorKind && !surface) {
          spray >>= 9;
        }
        if (spray <= 0) {
          continue;
        }
        sprayDirection.Set(0, 0, FIXED(1.5));
        matrix->Apply(&sprayDirection, &forward);
        {
          SVector angles;

          angles.vx = DEGREES(30); // about x
          angles.vy = 0;
          angles.vz = 0;
          angles.Forward(&sprayForward);
        }
        sprayDirection.Set(sprayForward);
        matrix->Rotate(&sprayDirection, &sprayDirection);
        switch (m_race->m_settings->m_discipline) {
        case RaceSettings::DISCIPLINE_MOTOCROSS:
        case RaceSettings::DISCIPLINE_SUPERCROSS:
        case RaceSettings::DISCIPLINE_FREESTYLE:
          sprayForward.SetNeg(*forwardAxis);
          sprayDirection.Set(sprayForward);
          if (wheelSlip > METRES_PER_SECOND(2)) {
            gParticles.Emit(4, rearPos, lastRearPos, &sprayDirection,
                            groundSpeed);
          }
          gParticles.Emit(9, rearPos, lastRearPos, &sprayDirection,
                          groundSpeed);
          break;
        case RaceSettings::DISCIPLINE_SPEED:
        case 4: // the unnamed discipline
        case RaceSettings::DISCIPLINE_DRAGSTER:
        case RaceSettings::DISCIPLINE_TRAFFIC: {
          int particle = gEngineSounds[surface];

          if (particle < 0) {
            continue;
          }
          // 0.5 to 1.5 m/s
          groundSpeed = (rand() & 0xFFF) + METRES_PER_SECOND(0.5);
          gParticles.Emit(particle, rearPos, lastRearPos, &sprayDirection,
                          groundSpeed);
          break;
        }
        }
      }
    }
  }
}

/* The race's frame: the camera, then the bikes' updates in turn, several on the
 * scratchpad's stack. */
int CModuleMr3::BikesFrame() {
  int player = m_race->m_humanEntries[0];

  SPAD_STACK(SPAD_STACK_TOP);
  m_track->Update((CModuleMr3 *)this);
  SPAD_STACK_END();
  {
    int i;
    RaceEntry *entry;

    for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
      if (entry->Racing()) {
        entry->m_crashStart = 0;
        entry->m_putBack = 0;
        if (entry->m_crashDone) {
          entry->m_crashDone = 0;
          entry->m_putBack = 1;
          entry->CrashEnd();
        }
      }
    }
  }
  if (!(m_race->m_mode & (Race::MODES_STUNTS | Race::MODE_TRAINING))) {
    UpdatePlaces();
  }
  SPAD_STACK(SPAD_STACK_TOP);
  AiFrame();
  SPAD_STACK_END();
  {
    int i;
    RaceEntry *entry;

    for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
      if (entry->Racing() && !entry->m_crashing) {
        SPAD_STACK(SPAD_STACK_TOP);
        RaceEntryStep(entry);
        SPAD_STACK_END();
      }
    }
  }
  {
    Race *race = m_race;

    if (!(race->m_mode & Race::MODES_STUNTS)) {
      {
        int i;
        RaceEntry *entry;

        for (i = 0, entry = race->m_entries; i < RACE_MAX_ENTRIES;
             entry++, i++) {
          if (entry->Racing()) {
            EntryFollowTrack(i, entry);
          }
        }
      }
    }
  }
  {
    int i;
    RaceEntry *entry;

    for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
      if (entry->Racing()) {
        int speed = entry->m_bike->Speed();

        if (entry->m_topSpeed < speed) {
          entry->m_topSpeed = speed;
          if (entry->m_index != -1) {
            m_race->m_topSpeedTime[entry->m_index] = gTimer.m_now.m_t;
            m_race->m_topSpeedShown[entry->m_index] = -1;
          }
        }
        EntryAddTime(i);
      }
    }
  }
  {
    Race *race = m_race;

    if (!(race->m_mode & Race::MODES_STUNTS)) {
      {
        int i;
        RaceEntry *entry;

        for (i = 0, entry = race->m_entries; i < RACE_MAX_ENTRIES;
             entry++, i++) {
          if (entry->Racing() &&
              (entry->m_flagBytes[1] < RaceEntry::MODE_ARRIVED ||
               entry->m_flagBytes[1] > RaceEntry::MODE_ELIMINATED)) {
            EntryPassGate(i, entry);
          }
        }
      }
    }
  }
  {
    int i;
    RaceEntry *entry;

    for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
      if (entry->Racing()) {
        SPAD_STACK(SPAD_STACK_TOP);
        entry->Animate(m_lods->m_poses);
        SPAD_STACK_END();
        if (i == player && !m_replaying) {
          if (entry->m_trickState) {
            m_replayInput->AddEvent(ReplayInput::EVENT_TRICK, entry->m_trick);
          } else if (entry->m_trickPoints > 0) {
            m_replayInput->AddEvent(ReplayInput::EVENT_TRICK_POINTS,
                                    entry->m_trickPoints);
          }
        }
        // the points counted up into m_points, faster the more there are
        entry->m_pointsToAdd += entry->m_trickPoints;
        entry->m_trickPoints = 0;
        if (entry->m_pointsToAdd > 0) {
          if (entry->m_pointsToAdd > 100) {
            entry->m_points += 10;
            entry->m_pointsToAdd -= 10;
          } else if (entry->m_pointsToAdd > 50) {
            entry->m_points += 5;
            entry->m_pointsToAdd -= 5;
          } else if (entry->m_pointsToAdd > 30) {
            entry->m_points += 2;
            entry->m_pointsToAdd -= 2;
          } else {
            entry->m_points += 1;
            entry->m_pointsToAdd -= 1;
          }
        }
      }
    }
  }
  {
    int i;
    RaceEntry *entry;

    for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
      if (entry->Racing()) {
        if (i == player && gForcePlayerCrash) {
          gForcePlayerCrash = 0;
          entry->m_crashStart = 1;
        }
        if (entry->m_crashing && entry->m_bike->m_human) {
          ((CobjetMotoHumain *)entry->m_bike)->CrashedStep();
        }
        if (entry->m_crashStart && i == player && !m_replaying) {
          m_replayInput->AddEvent(ReplayInput::EVENT_CRASH, 0);
        }
        SPAD_STACK(SPAD_STACK_TOP);
        entry->CrashStep(m_coll);
        SPAD_STACK_END();
      }
    }
  }
  SPAD_STACK(SPAD_STACK_TOP);
  BikeEffects();
  SPAD_STACK_END();
  {
    int i;
    RaceEntry *entry;

    for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES; entry++, i++) {
      if (entry->Racing()) {
        SPAD_STACK(SPAD_STACK_TOP);
        entry->UpdateCockpit();
        SPAD_STACK_END();
      }
    }
  }
  SPAD_STACK(SPAD_STACK_TOP);
  Collide();
  SPAD_STACK_END();
  {
    int pad = 0;

    {
      int i;
      RaceEntry *entry;

      for (i = 0, entry = m_race->m_entries; i < RACE_MAX_ENTRIES;
           entry++, i++) {
        if (entry->m_bits.m_racing &&
            entry->m_bits.m_kind == RaceEntry::KIND_PLAYER) {
          m_rumble.Update(pad, entry);
          pad++;
        }
      }
    }
  }
  StartIdle();
  return 1;
}

int CModuleMr3::AiFrame() {
  Track *track = m_track;

  if (track->m_enabled) {
    RaceEntry *entry = track->m_ringFirst->m_bike->m_racePos.m_next;

    if (entry && entry->Kind() == RaceEntry::KIND_AI) {
      MotoAi *ai = (MotoAi *)entry->m_bike;
      int state, speedMask;

      MotoAi::PickLane(ai, track);
      MotoBase::AvoidBikes(track->m_ringFirst->m_bike, this);
      if (((Traffic *)m_traffic)->m_enabled) {
        int i;
        RaceEntry *other = m_race->m_entries;

        for (i = 0; i < RACE_MAX_ENTRIES; i++, other++) {
          if (other->m_bits.m_racing &&
              other->m_bits.m_kind == RaceEntry::KIND_AI) {
            ((Traffic *)m_traffic)->Avoid(other->m_bike, track);
          }
        }
      }
      MotoAi::Behave(ai, entry, this, m_race->m_settings, track);
      state = m_race->m_kind;
      if (state == Race::STATE_OVER || state == Race::STATE_FINISHED ||
          state == Race::STATE_RACING || state == Race::STATE_REPLAYING) {
        speedMask = 0xFF; // all of them
      } else {
        speedMask = 0;
      }
      switch (entry->m_flagBytes[1]) {
      case RaceEntry::MODE_NOT_STARTED:
        MotoAi::Speeds(ai, 0, track);
        break;
      case RaceEntry::MODE_RUNNING:
        MotoAi::Speeds(ai, speedMask, track);
        break;
      case RaceEntry::MODE_ARRIVED:
      case RaceEntry::MODE_ELIMINATED:
        MotoAi::Speeds(ai, speedMask, track);
        break;
      default:
        break;
      }
      MotoAi::Steer(ai, this);
      MotoAi::Ground(ai, m_coll, this);
      MotoAi::Turn(ai, this);
      MotoAi::Wheels(ai);
      MotoAi::Lean(ai, track);
    }
  }
  return 1;
}

/* The places after a step, and the text when the player's changes. */
void CModuleMr3::UpdatePlaces() {
  CModuleMr3 *module = this;
  int playerEntry = -1;
  int place = -1;
  // first whether the player's place is followed, then the entry the replay's
  // caption is for
  int captionEntry = 0;

  if (!module->m_replaying) {
    if (module->m_race->m_mode & Race::MODES_ONE_PLAYER) {
      captionEntry = 1;
    }
  } else {
    module->m_lastPlace[0] =
        module->m_race->m_placeOf[module->m_playerEntry[0]];
  }
  if (captionEntry) {
    playerEntry = module->m_race->m_humanEntries[0];
    place = module->m_race->m_placeOf[playerEntry];
  }
  module->m_race->SortPlaces(module->m_replaying);
  if (place != -1 && captionEntry &&
      module->m_race->m_placeOf[playerEntry] != place) {
    module->m_replayInput->AddEvent(ReplayInput::EVENT_PLACE,
                                    module->m_race->m_placeOf[playerEntry]);
  }
  if (module->m_replaying) {
    Race *race = module->m_race;

    // in the replay's first five sixths
    if ((u32)race->m_clock < (u32)(race->m_endClock * 5) / 6) {
      int i = module->m_playerEntry[0];
      int lastPlace = module->m_lastPlace[0];
      int newPlace = race->m_placeOf[i];

      if (lastPlace >= 0 && newPlace >= 0 && newPlace != lastPlace) {
        if (lastPlace < newPlace) {
          captionEntry = race->m_byPlace[lastPlace];
        } else {
          captionEntry = i;
        }
        if (gReplayCaptionEntry != captionEntry) {
          int captionFlag = 0;

          // motocross, supercross and speed, but for tracks 14 and 15
          if ((u32)(race->m_settings->m_discipline -
                    RaceSettings::DISCIPLINE_MOTOCROSS) < 3 &&
              gGameState.m_track != 14) {
            captionFlag = gGameState.m_track != 15;
          }
          module->m_gameMenu->ShowCaption("Replay_Pilote", SECONDS(3), 0,
                                          captionEntry, 0, captionFlag);
          gReplayCaptionEntry = captionEntry;
        }
      }
    }
  }
}
