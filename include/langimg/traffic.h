#ifndef LANGIMG_TRAFFIC_H
#define LANGIMG_TRAFFIC_H

// The Traffic mode's cars (chunk_48): a pool of cars (the scene's data, the
// race module's m_traffic) that run along the track's lanes ahead of and behind
// the racers. Each car follows a script, a chain of steps by distance (cruise,
// change lanes, brake: the tables below), and spawns in patterns of one or two
// cars near a racer when the stretch is clear. A car has a body and three
// lights (two indicators that blink, a brake light), its colour picked at
// random, its shade by the ground under it; it pushes a bike that runs into it,
// moves aside when a racer behind it presses its button 0x100 (the horn?) and
// brakes for a racer close behind. TrafficCar and Traffic are placeholder
// names.

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/collision.h"
#include "langimg/matrix.h"
#include "langimg/motobase.h"
#include "langimg/race.h"
#include "langimg/vector.h"

// A vector with its padding, 16 bytes (an SDK VECTOR's stack slot)
struct Vec4Padded : Vector3 {
  long pad;
};

struct Traffic;

// Traffic::s_patternScripts: a pattern's entry with no car
#define TRAFFIC_NO_SCRIPT 0xFFFF

#define TRAFFIC_CAR_SCRIPT_COUNT 6 // the scripts (TrafficCar::SCRIPT_*)

// A car (0xCC bytes)
struct TrafficCar {
  // Its script's steps (m_step; s_scriptNext says which follows which)
  enum {
    STEP_CRUISE,         // at its lane's speed, no lights
    STEP_LEAD_IN,        // a script's first step, no lights
    STEP_SIGNAL_NEXT,    // m_signal1 lit, before moving to the next lane
    STEP_TO_NEXT_LANE,   // moving across to the next lane (m_signal1 lit)
    STEP_IN_NEXT_LANE,   // arrived, m_signal1 still lit
    STEP_SIGNAL_BEFORE,  // m_signal2 lit, before moving to the lane before
    STEP_TO_LANE_BEFORE, // moving across to the lane before (m_signal2 lit)
    STEP_BRAKE = 8,      // its brake light lit
    STEP_PULL_IN,        // both indicators lit, moving to the lane before
    STEP_STOP            // both indicators and the brake light, slowing to 0
  };
  // Its scripts (m_script; the s_script tables' rows)
  enum {
    SCRIPT_CRUISE,
    SCRIPT_TO_LANE_BEFORE,
    SCRIPT_TO_NEXT_LANE,
    SCRIPT_OVERTAKE,       // to the next lane and back
    SCRIPT_BRAKE_OVERTAKE, // braking first, then to the next lane and back
    SCRIPT_PULL_IN,
    SCRIPT_NONE = 7 // a free car's
  };
  // m_flags
  enum {
    FLAG_IN_USE = 1,
    FLAG_OUT_OF_REACH = 2, // of every racer's (freed at the frame's end)
    FLAG_MOVED_ASIDE = 4,
    FLAG_MOVE_ASIDE = 8 // start moving aside on its next update
  };

  int m_point;         // the track's point it's at (Track::Seek's hint)
  int m_lane;          // 0x04
  Vector3 m_pos;       // 0x08
  Matrix m_mat;        // 0x14
  int m_speed;         // 0x34
  int m_dist;          // 0x38: along the track
  int m_shift;         // 0x3C: changing lanes, how far across (4.12)
  int m_wave;          // 0x40: the pattern spawn it came with (Traffic::m_wave)
  int m_stepStart;     // 0x44: when its step started
  int m_stepEnd;       // 0x48: when its step ends (-1: never)
  int m_stepTimes[11]; // 0x4C: each step's length (ms; -1 the last)
  int m_step;          // 0x78: its script's step (STEP_*)
  int m_script;        // 0x7C: SCRIPT_*
  int m_flags;         // 0x80: FLAG_*
  Cobjet *m_body;      // 0x84
  Cobjet *m_signal1;   // its indicators (or 0), lit by the steps and blinking
  Cobjet *m_signal2;   // 0x8C
  Cobjet *m_brakeLight; // 0x90
  int m_maxX, m_maxY,
      m_maxZ; // 0x94: its box, the largest x, y and z (z: its length ahead;
              // ints, not a Vector3's longs, for Traffic::Collide's code)
  int m_minX, m_minY, m_minZ; // 0xA0: and the smallest
  CollPos m_coll;             // 0xAC: where it is on the collision surface

  // A car: cleared, moved each frame, spawned on a pattern's script near racer
  // (index of the pattern's cars before it in prev), its script started (its
  // steps timed by the distances and its speed, placed on the track, a random
  // colour), its parts hidden, made to brake
  void Reset();
  void Update(Traffic *pool, Track *track);
  void Spawn(Traffic *pool, int pattern, int script, MotoBase *racer, int speed,
             int index, TrafficCar **prev, int lane, int wave, Track *track);
  void Start(int script, int unused, int index, TrafficCar **prev,
             Traffic *pool, Track *track);
  void Hide();
  inline int EnterLane(); // the next lane taken (STEP_TO_NEXT_LANE)
  void Brake(int unused);

  // The scripts (traffic.cpp's .data), by SCRIPT_*: their lane (from the
  // pattern's first), the step each starts at, the step following each step,
  // each step's distance from the script's start, and their speed
  static int s_scriptLane[TRAFFIC_CAR_SCRIPT_COUNT];
  static int s_scriptFirst[TRAFFIC_CAR_SCRIPT_COUNT];
  static int s_scriptNext[TRAFFIC_CAR_SCRIPT_COUNT][11];
  static int s_scriptDist[TRAFFIC_CAR_SCRIPT_COUNT][11];
  static int s_scriptSpeed[TRAFFIC_CAR_SCRIPT_COUNT];
};

#define TRAFFIC_PATTERN_COUNT 5 // the patterns of cars (s_pattern*)
#define TRAFFIC_PATTERN_NONE 6  // m_pattern: none chosen yet

// The pool and its racers (0x54 bytes)
struct Traffic {
  int m_dt;         // the frame's time (4.12 seconds)
  int m_seed;       // 0x04: the random seed
  int m_unused08;   // only written, never read
  int m_racerCount; // 0x0C
  int m_pattern;    // 0x10: the pattern to spawn next (or PATTERN_NONE)
  RaceEntry *m_racers[RACE_MAX_ENTRIES]; // 0x14
  int m_wave;                            // 0x28: counts the spawns
  int m_enabled;                         // 0x2C
  int m_carCount;                        // 0x30
  TrafficCar *m_cars;                    // 0x34
  int m_laneCount;                       // 0x38: the lanes cars run in
  int m_firstLane;                       // 0x3C
  int m_gap;         // 0x40: the room a spawn needs around it
  int m_reachAhead;  // 0x44: a car this far from a racer is kept
  int m_reachBehind; // 0x48
  int m_nearest;     // 0x4C: the nearest a car moves aside from
  int m_spawnAt;     // 0x50: where the last spawn was, from its racer

  // The pool: set up at the race's start (its racers, its cars cleared), each
  // frame (a pattern spawned near a racer at random, the cars moved, those out
  // of reach freed), a pattern spawned near racer if there's room (behind it
  // with behind), a free car at random, how many are free
  void Reset(Race *race);
  void Update(Track *track);
  int Spawn(int pattern, MotoBase *racer, Track *track, int behind);
  TrafficCar *FreeCar(Traffic *rng); // rng: the pool again, for its seed
  int FreeCount(int unused);
  // The racers and the cars: the AI's bike steered around the cars ahead, a
  // bike pushed by the cars it runs into (and an AI bike told to stop,
  // MotoAi::BEHAVIOUR_TRAFFIC_STOP, for one ahead), the pattern's stretch along
  // the track, whether a stretch is clear (of the cars but skip, and with
  // racers of the racers), the car ahead moving aside, the car nearest ahead,
  // the cars close ahead braking (4 or more of them: 1)
  void Avoid(MotoBase *bike, Track *track);
  void Collide(RaceEntry *entry);
  void PatternSpan(int pattern, int *minDist, int *maxDist);
  int IsClear(int from, int to, Track *track, int margin, int racers,
              TrafficCar *skip, int skipWave, int lane);
  void MakeWay(RaceEntry *entry, Track *track);
  TrafficCar *NearestAhead(int *best, RaceEntry *entry, Track *track);
  int BrakeBehind(RaceEntry *entry, Track *track);

  // The patterns (traffic.cpp's .data), by pattern: how many cars, how many
  // lanes, each car's script (TrafficCar::SCRIPT_*, TRAFFIC_NO_SCRIPT none);
  // and each lane's speed
  static const int s_patternCars[TRAFFIC_PATTERN_COUNT]; // only read
  static int s_patternLanes[TRAFFIC_PATTERN_COUNT];
  static int s_patternScripts[TRAFFIC_PATTERN_COUNT][4];
  static int s_laneSpeed[4];
};

#endif
