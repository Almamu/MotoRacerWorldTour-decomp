#ifndef LANGIMG_TRAFFIC_H
#define LANGIMG_TRAFFIC_H

// The Traffic mode's cars (chunk_48): a pool of cars (the scene's data, the
// race module's m_3F4) that run along the track's lanes ahead of and behind the
// racers. Each car follows a script, a chain of steps by distance (cruise,
// change lanes, brake: the tables below), and spawns in patterns of one or two
// cars near a racer when the stretch is clear. A car has a body and three
// lights (two indicators that blink, a brake light), its colour picked at
// random, its shade by the ground under it; it pushes a bike that runs into it,
// moves aside when a racer behind it presses its button 0x100 (the horn?) and
// brakes for a racer close behind. Plain names: no class is known.

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/collision.h"
#include "langimg/motobase.h"
#include "langimg/race.h"
#include "langimg/vector.h"
#include "psyq.h"

extern "C" {

// A car (0xCC bytes)
struct TrafficCar {
  int m_point;         // the track's point it's at (TrackSeek's hint)
  int m_lane;          // 0x04
  Vector3 m_pos;       // 0x08
  MATRIX m_mat;        // 0x14
  int m_speed;         // 0x34
  int m_dist;          // 0x38: along the track
  int m_shift;         // 0x3C: changing lanes, how far across (4.12)
  int m_wave;          // 0x40: the pattern spawn it came with (Traffic::m_wave)
  int m_stepStart;     // 0x44: when its step started
  int m_stepEnd;       // 0x48: when its step ends (-1: never)
  int m_stepTimes[11]; // 0x4C: each step's length (ms; -1 the last)
  int m_step;   // 0x78: its script's step (3: to the next lane, 6 and 9: to the
                // one before, 8 and 10: braking, 0: cruising)
  int m_script; // 0x7C
  int m_flags;  // 0x80: 1 in use, 2 out of every racer's reach (freed), 4 has
                // moved aside, 8 to move aside
  Cobjet *m_body;       // 0x84
  Cobjet *m_signal1;    // its indicators (or 0), lit by the steps and blinking
  Cobjet *m_signal2;    // 0x8C
  Cobjet *m_brakeLight; // 0x90
  int m_maxX, m_maxY,
      m_maxZ; // 0x94: its box, the largest x, y and z (z: its length ahead;
              // ints, not a Vector3's longs, for TrafficCollide's code)
  int m_minX, m_minY, m_minZ; // 0xA0: and the smallest
  CollPos m_coll;             // 0xAC: where it is on the collision surface
};

// The pool and its racers (0x54 bytes)
struct Traffic {
  int m_dt;               // the frame's time (4.12 seconds)
  int m_seed;             // 0x04: the random seed
  int m_08;               // only written, never read
  int m_racerCount;       // 0x0C
  int m_pattern;          // 0x10: the pattern to spawn next (6: none chosen)
  RaceEntry *m_racers[5]; // 0x14
  int m_wave;             // 0x28: counts the spawns
  int m_enabled;          // 0x2C
  int m_carCount;         // 0x30
  TrafficCar *m_cars;     // 0x34
  int m_laneCount;        // 0x38: the lanes cars run in
  int m_firstLane;        // 0x3C
  int m_gap;              // 0x40: the room a spawn needs around it
  int m_reachAhead;       // 0x44: a car this far from a racer is kept
  int m_reachBehind;      // 0x48
  int m_nearest;          // 0x4C: the nearest a car moves aside from
  int m_spawnAt;          // 0x50: where the last spawn was, from its racer
};

// A car: cleared, moved each frame, spawned on a pattern's script near racer t
// (n of the pattern's cars before it in prev), its script started (its steps
// timed by the distances and its speed, placed on the track, a random colour),
// its parts hidden, made to brake
void TrafficCarReset(TrafficCar *o);
void TrafficCarUpdate(TrafficCar *o, Traffic *g, Track *t);
void TrafficCarSpawn(TrafficCar *o, Traffic *g, int pattern, int script,
                     MotoBase *t, int speed, int n, TrafficCar **prev, int lane,
                     int wave, Track *tr);
void TrafficCarStart(TrafficCar *o, int script, int unused, int n,
                     TrafficCar **prev, Traffic *g, Track *t);
void TrafficCarHide(TrafficCar *o);
void TrafficCarBrake(TrafficCar *o, int unused);

// The pool: set up at the race's start (its racers, its cars cleared), each
// frame (a pattern spawned near a racer at random, the cars moved, those out of
// reach freed), a pattern spawned near t if there's room (behind it with side),
// a free car at random, how many are free
void TrafficReset(Traffic *g, Race *r);
void TrafficUpdate(Traffic *g, Track *t);
int TrafficSpawn(Traffic *g, int pattern, MotoBase *t, Track *tr, int side);
TrafficCar *TrafficFreeCar(Traffic *g,
                           Traffic *rng); // rng: the pool again, for its seed
int TrafficFreeCount(Traffic *g, int unused);

// The racers and the cars: the AI's bike steered around the cars ahead, a bike
// pushed by the cars it runs into (and told to brake, 0x490, for one ahead),
// the pattern's stretch along the track, whether a stretch is clear (of the
// cars but skip, and with racers of the racers), the car ahead moving aside,
// the car nearest ahead, the cars close ahead braking (4 or more of them: 1)
void TrafficAvoid(Traffic *g, MotoBase *w, Track *t);
void TrafficCollide(Traffic *g, RaceEntry *w);
void TrafficPatternSpan(Traffic *g, int pattern, int *lo, int *hi);
int TrafficIsClear(Traffic *g, int lo, int hi, Track *t, int m, int racers,
                   TrafficCar *skip, int skipWave, int lane);
void TrafficMakeWay(Traffic *g, RaceEntry *w, Track *t);
TrafficCar *TrafficNearestAhead(Traffic *g, int *best, RaceEntry *w, Track *t);
int TrafficBrakeBehind(Traffic *g, RaceEntry *w, Track *t);
}

#endif
