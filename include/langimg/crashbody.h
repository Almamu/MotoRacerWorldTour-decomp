#ifndef LANGIMG_CRASHBODY_H
#define LANGIMG_CRASHBODY_H

// chunk_17b's crash body: when a racer falls, its rider flies off as a rigid
// body of a few points (RaceEntry's m_crash, chunk_38). CrashBody::Start places
// it at the bike's matrix, hooks its matrix to the rider's model's channel 2
// and gives it a speed and a spin by the kind of fall (m_fall); each frame
// CrashBody::Step moves it (CrashBody::Move), pushes its points out of the
// ground (CrashBody::Collide), turns it about the points that touch
// (CrashBody::Contact) and places the points again (CrashBody::Place);
// CrashBody::End unhooks it and puts the bike back on the ground. CrashBody is
// a placeholder name.

#include "common.h"
#include "langimg/matrix.h"
#include "langimg/svector.h"
#include "langimg/vector.h"
#include <libgte.h>

// What it points at, declared so race.h can embed it (race.h includes it)
struct RaceEntry;
struct CollFace;
struct CollPos;
struct CollSurface;
struct Quaternion;
struct Pose;

// Where a point is on the ground: a CollPos's face and position (collision.h;
// CollPos::Move keeps those), then the ground's normal under it
struct CrashGround {
  CollFace *m_face;
  CollFace *m_lastFace; // its CollPos's (only written, never read)
  Vector3 m_pos;
  Vector3 m_normal; // 0x14: CollFace::Height's
};

// A point of the body (0x54 bytes)
struct CrashPoint {
  // m_flags
  enum {
    FLAG_START_TOUCHING = 1 // it touches the ground when the crash starts
  };

  int m_touches;    // touches the ground
  Vector3 m_body;   // in the body
  Vector3 m_placed; // placed
  Vector3 m_groundNormal;
  int m_inertia;    // what the crash's spin is divided by at a contact (only
                    // read; where the points are set isn't known)
  u8 m_unused2C[4]; // nothing reads or writes them
  int m_flags;      // FLAG_*
  CrashGround m_ground; // 0x34
};

#define CRASH_BODY_MAX_POINTS 20 // the points CrashBody::Contact gathers
#define CRASH_BODY_PUSH_STEPS 50 // Collide's moves of a point onto its ground
#define CRASH_BODY_PUSH_PASSES 3 // and its passes over the points

// The body (0x174 bytes)
struct CrashBody {
  // m_fall, chosen by RaceEntry from m_crashAsk
  enum {
    FALL_GROUND,       // on the ground (one of two, at random)
    FALL_GROUND_OTHER, // the other
    FALL_AIR,          // in the air
    FALL_THROWN,       // thrown off (a hit, a wheelie, a hard landing)
    FALL_SLIDE, // sliding sideways, the bike rolled one way (m_angles.vz > 0)
    FALL_SLIDE_OTHER // or the other
  };
  // What a point or the rider met (Collide's and Move's; m_hit is set to it)
  enum {
    HIT_NONE,
    HIT_EDGE,  // an edge of its ground's face (CollPos::Move's)
    HIT_GROUND // the ground under it: a landing
  };

  CrashPoint *m_points;  // its points
  s8 m_count;            // how many
  u8 m_unused05;         // no use as a field (only its place in the struct)
  s8 m_lastTouching;     // how many touched last frame
  u8 m_still;            // moved under 1000 in the frame
  SVector m_spin;        // its spin
  SVector m_riderAngles; // the rider's angles in m_riderFrame (CrashBody::Move
                         // eases x and z)
  Vector3 m_centre;      // its centre in the body
  Vector3 m_startPos;    // the bike's position and angles at the start
  SVector m_startAngles;
  Vector3 m_lastPos;      // last frame's position
  Vector3 m_centrePlaced; // its centre placed
  Vector3 m_velocity;     // its speed (CrashBody::Contact adds gravity to it)
  int m_startY;           // its height at the start
  Matrix m_matrix;        // where it is
  Matrix m_riderFrame; // the bike's heading at the start (its matrix's y turn)
  u8 m_unusedA0[0x20]; // nothing reads or writes them
  u8 m_unusedC0;       // cleared at the start, never read
  s8 m_startTouching;  // its points touched at the start
  s8 m_touching;       // touching
  s8 m_touchingMore;   // touching more points than last frame
  int m_fallTrack;     // the rider's fall animation (gCrashFallTrack's)
  Vector3 m_lastMoveVelocity; // m_moveVelocity and m_speed in the last frame
  Vector3 m_moveVelocity; // CrashBody::Move's speed, m_velocity at the start
  int m_lastSpeed;
  int m_speed;            // m_moveVelocity's length
  Vector3 m_riderPos;     // 0xE8: the rider's (its pose's part 2), flying apart
                          // from the bike
  Matrix m_channelMatrix; // the rider's model's channel 2's
  Matrix m_riderMatrix; // 0x114: the rider's, m_riderAngles in m_riderFrame at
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
  s8 m_fall;        // the kind of fall (FALL_*)
  s8 m_hit;         // set on a hit (chunk_17b): chunk_38 moves to the next step
  u8 m_unused16E;   // no use as a field (only its place in the struct)
  u8 m_touchSpeedY; // m_velocity.vy's low byte when more points touched (never
                    // read)
  u8 m_bounces;     // its landings on the ground
  u8 m_landed;      // landed this frame
  u8 m_lastGroundFrames; // m_groundFrames in the last frame
  u8 m_groundFrames;     // frames on the ground (to 0xFF)

  // Set up on its bike (the bike's velocity given isn't read)
  void Start(Vector3 *velocity, CollPos *ground, int touching, RaceEntry *owner,
             SVector *spin);
  void Step(CollSurface *surface);
  // Its matrix (the first 0x20 bytes) copied out, to the bike's model's
  void GetMatrix(Matrix *out);
  // The race's surface is passed on but not used
  void Collide(CollSurface *surface);
  void Contact();
  void Place();
  void End();
  void Move();

private:
  // crashbody.cpp's inlines (Move's and Contact's steps, described there)
  void SpinRotation(Matrix *rot);
  void TurnBySpin(Matrix *rot, Vector3 *shift, Vector3 *turned,
                  Vector3 *shiftRef);
  void SpinMatrix(Matrix *out);
  void KickSpin(Quaternion *kick, Matrix *kickMatrix);
  void PivotApply(Matrix *rot, Matrix *product, Vector3 *trans);
  void AddRiderFrame(Vector3 *productTrans, Vector3 *riderTrans);
  void FallStep(Vector3 *velocity, Vector3 **deltaRef);
  void AimRider(Vector3 *pos, Vector3 *aim, Vector3 *joint3Pos,
                SVector *joint2Angles, Vector3 *joint2Pos, Vector3 *part3Pos,
                Vector3 *part2Pos, Pose *pose, Matrix *jointMatrix,
                Vector3 *riderPos);
};

// The kinds of fall (CrashBody::FALL_*: gFallRows' rows) and the end of a row's
// list of tracks
#define CRASH_FALL_KINDS 6
#define CRASH_TRACKS_END (-1)

// The rider's fall animation (RaceEntry::m_riderTracks' track) by the kind of
// fall (chunk_38's data)
extern s8 gCrashFallTrack[];

#endif
