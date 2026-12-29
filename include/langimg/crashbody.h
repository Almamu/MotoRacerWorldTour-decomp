#ifndef LANGIMG_CRASHBODY_H
#define LANGIMG_CRASHBODY_H

// chunk_17b's crash body: when a racer falls, its rider flies off as a rigid
// body of a few points (RaceEntry's m_crash, chunk_38). CrashBodyStart places
// it at the bike's matrix, hooks its matrix to the rider's model's channel 2
// and gives it a speed and a spin by the kind of fall (m_fall); each frame
// CrashBodyStep moves it (CrashBodyMove), pushes its points out of the ground
// (CrashBodyCollide), turns it about the points that touch (CrashBodyContact)
// and places the points again (CrashBodyPlace); CrashBodyEnd unhooks it and
// puts the bike back on the ground. Plain names: no class is known.

#include "common.h"
#include "langimg/vector.h"
#include "psyq.h"

#ifdef __cplusplus
extern "C" {
#endif

// What it points at, declared so race.h can embed it (race.h includes it)
struct RaceEntry;
struct CollFace;
struct CollPos;

// Where a point is on the ground: a CollPos's face and position (collision.h;
// CollPosMove keeps those), then the ground's normal under it
struct CrashGround {
  CollFace *m_face;
  int m_04; // only written, never read
  Vector3 m_pos;
  Vector3 m_normal; // 0x14: CollFaceHeight's
};

// A point of the body (0x54 bytes)
struct CrashPoint {
  int m_touches;    // touches the ground
  Vector3 m_body;   // in the body
  Vector3 m_placed; // placed
  Vector3 m_groundNormal;
  int m_28; // only read (a divisor of the crash's spin); nothing sets it by
            // name
  u8 m_2C[4];
  int m_flags;          // flags: 1 touches at the start
  CrashGround m_ground; // 0x34
};

// The body (0x174 bytes)
struct CrashBody {
  CrashPoint *m_points;  // its points
  s8 m_count;            // how many
  u8 m_05;               // no use as a field (only its place in the struct)
  s8 m_lastTouching;     // how many touched last frame
  u8 m_still;            // moved under 1000 in the frame
  SVECTOR m_spin;        // its spin
  SVECTOR m_riderAngles; // the rider's angles in m_riderFrame (CrashBodyMove
                         // eases x and z)
  Vector3 m_centre;      // its centre in the body
  Vector3 m_startPos;    // the bike's position and angles at the start
  SVECTOR m_startAngles;
  Vector3 m_lastPos;      // last frame's position
  Vector3 m_centrePlaced; // its centre placed
  Vector3 m_velocity;     // its speed (CrashBodyContact adds gravity to it)
  int m_startY;           // its height at the start
  MATRIX m_matrix;        // where it is
  MATRIX m_riderFrame; // the bike's heading at the start (its matrix's y turn)
  u8 m_A0[0x20];
  u8 m_C0;                    // cleared at the start, never read
  s8 m_startTouching;         // its points touched at the start
  s8 m_touching;              // touching
  s8 m_touchingMore;          // touching more points than last frame
  int m_fallTrack;            // the rider's fall animation (gCrashFallTrack's)
  Vector3 m_lastMoveVelocity; // m_moveVelocity and m_speed in the last frame
  Vector3 m_moveVelocity;     // CrashBodyMove's speed, m_velocity at the start
  int m_lastSpeed;
  int m_speed;            // m_moveVelocity's length
  Vector3 m_riderPos;     // 0xE8: the rider's (its pose's part 2), flying apart
                          // from the bike
  MATRIX m_channelMatrix; // the rider's model's channel 2's
  MATRIX m_riderMatrix; // 0x114: the rider's, m_riderAngles in m_riderFrame at
                        // m_riderPos
  CrashGround m_ground; // 0x134: the rider's ground
  RaceEntry *m_owner;   // 0x154: the racer
  CollPos *m_ownerGround; // 0x158: its bike's ground
  Vector3 m_riderPosFree; // 0x15C: m_riderPos before the ground pushed it
                          // (never read)
  // 0x168: the rider's next fall animations, a -1-ended list in chunk_38's
  // gFallRows (a row per kind of fall: its first half on landing, its second
  // on hitting an edge), which chunk_38 plays one by one
  s8 *m_nextTracks;
  s8 m_fall;        // the kind of fall
  s8 m_hit;         // set on a hit (chunk_17b): chunk_38 moves to the next step
  u8 m_16E;         // no use as a field (only its place in the struct)
  u8 m_touchSpeedY; // m_velocity.vy's low byte when more points touched (never
                    // read)
  u8 m_bounces;     // its landings on the ground
  u8 m_landed;      // landed this frame
  u8 m_lastGroundFrames; // m_groundFrames in the last frame
  u8 m_groundFrames;     // frames on the ground (to 0xFF)
};

// The rider's fall animation (RaceEntry::m_3E0's track) by the kind of fall
// (chunk_38's data)
extern s8 gCrashFallTrack[];

void CrashBodyStart(CrashBody *o, int unused, CollPos *ground, int touch,
                    RaceEntry *owner, SVECTOR *rot);
void CrashBodyStep(CrashBody *o, int a);
// Its matrix (the first 0x20 bytes) copied out, to the bike's model's
void CrashBodyMatrix(CrashBody *o, MATRIX *out);
// dt (the step's time) is passed on but not used
void CrashBodyCollide(CrashBody *o, int dt);
void CrashBodyContact(CrashBody *o);
void CrashBodyPlace(CrashBody *o);
void CrashBodyEnd(CrashBody *o);
void CrashBodyMove(CrashBody *o);

#ifdef __cplusplus
}
#endif

#endif
