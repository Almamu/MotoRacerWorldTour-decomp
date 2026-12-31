#ifndef LANGIMG_MOTOBASE_H
#define LANGIMG_MOTOBASE_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/collision.h"
#include "langimg/matrix.h"
#include "langimg/race.h"
#include "langimg/svector.h"
#include "langimg/vector.h"

/* A bike's base class (chunk_41, from its constructor to Matrix::Rotation
 * (0x80064310); docs/source_files.md), MotoBase being a placeholder name: the
 * game's class table names only CobjetMotoHumain (bike.h), one of the two
 * classes on it. The other is the AI's bike, MotoAi (chunk_42's class, kind 2
 * in Race::MakeBike, 0x49C bytes). It is a Cobjet (0x54 bytes with its
 * vtable pointer at 0x50); the fields are those both classes share
 * (0x54-0x234), generated from what the code reads, so the padding has no
 * meaning. Positions are in 4.12 metres (units.h's METRES), speeds m/s in
 * 4.12. */

// How far ahead and behind PlaceColl places m_aheadColl and m_behindColl
// (and the wheels' positions)
#define MOTO_BASE_COLL_REACH 0x147A
// m_groundHistory's entries (two bits each: its 32 bits)
#define MOTO_BASE_GROUND_HISTORY_MAX 16

class MotoBase : public Cobjet {
public:
  // m_onGround: the wheels on the ground
  enum {
    GROUND_FRONT = 0x1,
    GROUND_BACK = 0x2,
    GROUND_BOTH = GROUND_FRONT | GROUND_BACK
  };
  // m_offRoad: the ground's kind off the road (CobjetMotoHumain::SurfaceGrip)
  enum {
    OFF_ROAD_LOW_GRIP =
        0x1,             // the grip cut to 0x4CC (CollFace::SURFACE_LOW_GRIP)
    OFF_ROAD_LOOSE = 0x2 // loose ground: the grip cut to 0x333
  };
  // m_motorKind (its motor's Motor::m_kind; MotoAi::Reset's from the race's
  // RaceInfo::m_category). The data's motors have them: the menus' three
  // classes of 16 (CModuleMenu's TrackClassTable) are the speed class's
  // (kind 0, 6 gears), the supercross class's (kind 2, 5 gears, 101 km/h at
  // the top) and the motocross class's (kind 1, 5 gears); the race data's
  // trial bikes (4 gears, 72 km/h) are kind 3
  enum {
    MOTOR_ROAD,       // the road bikes' (categories 5 and 6)
    MOTOR_DIRT,       // the dirt bikes' (categories 1 to 4): motocross
    MOTOR_SUPERCROSS, // the supercross bikes'
    MOTOR_TRIAL       // the trial bikes': no gears to change (CobjetMotoHumain:
                // its gear's top speed is the bike's, its engine speed the
                // wheel's)
  };

  RaceEntry *m_entry; // its race entry
  s8 m_motorKind;     // the motor's kind (MOTOR_*)
  s8 m_human; // the human player's bike, CobjetMotoHumain (its constructor sets
              // it), not the AI's
  u8 m_unused5A;       // set by MotoBase::MotoBase, cleared by both classes'
                       // constructors; never read
  s8 m_landed;         // landed (chunk_44)
  u8 m_wallHitVolume;  // an impact's sound volume (0-255; chunk_46 plays and
                       // clears it), from the wall hit's speed
  u8 m_bumpVolume;     // a bump's volume (CobjetMotoHumain::SetHitVelocity: the
                       // speed lost)
  u8 m_landVolume;     // a landing's volume (CobjetMotoHumain::Landing, by the
                       // takeoff slope); chunk_46 only clears it
  u8 m_unusedFlag;     // only cleared, and copied to m_lastUnusedFlag
  u8 m_lastUnusedFlag; // only written, never read
  s8 m_justPlaced;     // just put back or placed (chunk_38): its collision
                   // positions placed again before the walls' test; cleared by
                   // MotoBase::PlaceColl
  Vector3 m_pos;
  SVector m_angles; // its angles (its pad unused)
  Vector3 m_lastPos;
  Vector3 m_moveVel; // the last frame's move by the frame rate
                     // (MotoBase::UpdateVelocity)
  u8 m_pad90[0xC];
  Vector3 m_rearPos; // the rear wheel (CobjetMotoHumain::m_rearWheel in units)
  Vector3 m_lastRearPos; // in the last frame (MotoBase::KeepLast)
  Vector3 m_frontPos;    // the front wheel
  Vector3 m_lastFrontPos;
  int m_steerAngle; // the handlebar's angle (radians, 4.12): the motor's
                    // m_maxSteer at full lock
  int m_barAngle; // and as the model shows it, eased after it (its channel, the
                  // cockpit's bar)
  int m_frontWheelAngle; // the wheels' turns, the model's wheels spun by them
                         // (CobjetMotoHumain::PoseParts)
  int m_frontWheelRate;  // the forward speed over the front wheel's radius
  int m_rearWheelAngle;
  int m_rearWheelRate; // m_wheelSpeed over the back wheel's radius
  int m_wheelSpeed;    // the drive wheel's speed
                       // (CobjetMotoHumain::MatchEngineSpeed takes the engine's
                       // from it)
  int m_sinceCrash;    // ms since it crashed or was put back (no crash in the
                       // first 2-3 s)
  int m_sinceHit;      // ms since its last impact (CobjetMotoHumain::HitWall)
  short m_spinTime; // an impact's spin (CobjetMotoHumain::ImpactSpin): the ms
                    // left, from 1000
  short m_spin;     // and the turn left, spent into m_yaw
                    // (CobjetMotoHumain::SpinStep)
  int m_accel;
  int m_yawOffset; // added to m_angles.vy (the human's lean kick, the AI's
                   // lean), spent into its yaw by a wall hit
  Vector3 m_floorNormal; // the ground's normal
                         // (CobjetMotoHumain::m_groundNormal kept at landing)
  int m_stepped;   // set after each physics step, cleared by the resets; never
                   // read
  int m_moveSpeed; // its speed (CobjetMotoHumain::m_speed; the pad's vibration,
                   // chunk_44)
  int m_forwardSpeed;     // its speed along its heading (the engine's sound)
  int m_lastForwardSpeed; // in the last frame (m_accel from the change)
  int m_topSpeed;         // the top speed (the motor's, higher in a mode)
  Vector3 m_baseVelocity; // its velocity
  int m_frontRiseSpeed;   // the front wheel's vertical speed (a hard landing's
                          // sound, chunk_46)
  s8 m_gearShown;         // its gear, as the dashboard shows it (chunk_57)
  u8 m_lastGearShown;     // m_gearShown in the last frame
  short m_idleRevs;       // the lowest revs (0x199), the needle's rest
  short m_revsShown;      // the revs on the dashboard and the cockpit's needle
                          // (4.12), eased
  short m_revs;           // the revs (4.12; the engine's sound)
  int m_hudSpeed; // the speed the HUD shows (MotoBase::Speed): m_forwardSpeed
                  // or m_moveSpeed in the motor's units, eased to 0 when
                  // stopped
  Vector3 m_forwardAxis; // its heading (or forward axis), shifted down to 4.12
  int m_unused144;       // only cleared
  u8 m_throttleOn; // the engine pulling (the throttle held, or with the brake;
                   // off when overheated): the engine's sound
  s8 m_throttleHeld; // the throttle held, without the brake (chunk_11)
  s8 m_braking;
  s8 m_wasBraking; // m_braking in the last frame (a skid's smoke)
  s8 m_steerDir;   // the steering: -1 (button 4), 1 (button 8), 0 none
  s8 m_far; // far from the player's bike, ahead or behind (MotoAi::PickLane):
            // the AI's passes skip it
  // counted near whatever m_far (IsFar); only cleared. m_far without it holds
  // the rider's pose (chunk_38)
  s8 m_keepNear;
  s8 m_offRoad; // the ground under it by its grip (OFF_ROAD_*; 0 the road)
  u8 m_lastRearSurface; // the surface under the back wheel in the last frame
  int m_groundPitch;    // the ground's slope between the wheels (radians, 4.12)
  s8 m_onGround;        // the wheels on the ground (GROUND_*)
  u8 m_lastOnGround;    // m_onGround in the last frame
  short m_cockpitPitch; // the cockpit view's pitch, smoothed (cockpit.h's
                        // Cockpit::Angles)
  u32 m_groundCount;    // m_groundHistory's entries, up to 16
                        // (MotoBase::KeepGround)
  int m_groundHistory;  // m_onGround's two bits shifted in each time
  Vector3 m_avoidEased; // m_avoidPush eased (the AI's aim moved by it)
  int m_sideOffset; // the AI's offset across its line, eased (MotoAi::Steer)
  Vector3
      m_avoidPush; // the push away from the bikes close by (MotoBase::Avoid)
  // The pushes to either side (MotoBase::Avoid by the side the push is on;
  // MotoAi::Steer's walls: m_sidePush from the gate's m_room, m_sidePushOther
  // from its m_roomOther); no reader tells left from right
  Vector3 m_sidePushOther;
  Vector3 m_sidePush;
  int m_avoidSpeed;   // the speed's scale behind a bike close ahead
                      // (MotoBase::Avoid, 4.12)
  Vector3 m_avoidVel; // a velocity behind a bike close ahead (MotoBase::Avoid),
                      // added to the AI's move
  Vector3 m_avoidVelDecay; // what m_avoidVel loses each frame
  RacePos m_racePos;       // its place on the track
  CollPos *m_bodyColl;  // where its body is on the collision surface (chunk_38)
  CollPos *m_aheadColl; // and 0x147A ahead and behind it (MotoBase::PlaceColl)
  CollPos *m_behindColl;
  CollPos *m_frontColl; // where its wheels are
  CollPos *m_rearColl;

  // Its methods (chunk_41): the constructor and destructor (the five collision
  // positions freed), everything moving reset, its speeds, wheels, revs and
  // gear reset, the current values kept as the last ones, its gear and revs
  // from its speed (the speeds' tables by its motor's kind), m_moveVel (the
  // last frame's move by the frame rate)
  MotoBase();
  virtual ~MotoBase();
  void Reset();
  static void ResetDrive(MotoBase *o);
  void KeepLast();
  void RevsFromSpeed();
  void UpdateVelocity();
  int GetSteerAngle();
  void SetSteerAngle(int angle);
  int GetBarAngle();
  void SetBarAngle(int angle);
  int BarTurn(); // m_barAngle in 4096ths of a turn (the cockpit's handlebar)
  // Vtable entry 2, empty here: the AI's turns its velocity off a wall's
  // normal (the AI's call passes k, 0x666, which neither reads)
  virtual void Bounce(Vector3 normal, int k);
  void GetPlace(int *sec, int *pt); // its place's section and point
  // The faces under it and MOTO_BASE_COLL_REACH ahead and behind, into its five
  // collision positions
  void PlaceColl(CollSurface *surface);
  void CopyColl(MotoBase *source);
  int FrontSurface(); // the surface under the front wheel
  int RearSurface();  // and the back
  int Speed();        // m_hudSpeed, the speed the HUD shows
  // Far from the player's bike, and m_keepNear clear (racebikes.cpp's inline,
  // defined there so motobase.cpp, the vtable's file, doesn't write it out)
  int IsFar();
  // Each AI bike from this one in turn: the bikes close ahead and behind
  // avoided (Avoid: its push away from one and its speed behind it)
  static void AvoidBikes(MotoBase *bike, CModuleMr3 *module);
  // The other's position, velocity and speed, the push's limit, the other
  // bike (0 a traffic car) and how far ahead along the track it is
  void Avoid(Vector3 *pos, Vector3 *vel, int otherSpeed, int pushMax,
             MotoBase *other, int gap);
  void KeepGround(); // m_onGround shifted into m_groundHistory (m_groundCount
                     // counts)
};

// m_velHistory's entries
#define MOTO_AI_VEL_HISTORY 8
// m_hitFrames' start: the frames of a hit's slow pitch
#define MOTO_AI_HIT_FRAMES 25

// The AI's bike (chunk_42's class, 0x49C bytes; its vtable _vt.6MotoAi): its
// model's motion along the track's racing lines, its wheels on the floor, its
// lean
class MotoAi : public MotoBase {
public:
  // What it does (m_behaviour, MotoAi::Behave)
  enum {
    BEHAVIOUR_LINE,         // its racing line
    BEHAVIOUR_BREAK_AWAY,   // break away ahead of the player
    BEHAVIOUR_FOLLOW,       // follow m_target
    BEHAVIOUR_HELD,         // held behind m_target at a stop
    BEHAVIOUR_FINISHED,     // the race is over
    BEHAVIOUR_FOLLOW_CLOSE, // follow m_target closely
    BEHAVIOUR_START,        // the start, until it has run m_startDist
    BEHAVIOUR_PRESS,        // press the player
    BEHAVIOUR_TRAFFIC_STOP  // a traffic car ahead (Traffic::Collide): stop
  };
  // How it drives (m_driveFlags, by m_behaviour and the surface)
  enum {
    DRIVE_HALF_LINE = 1,        // half the racing lines' speeds
    DRIVE_SLOW = 2,             // the slow settings' speeds and acceleration
    DRIVE_CAP_TARGET = 4,       // no faster than m_target
    DRIVE_STOP = 8,             // a target speed of 0
    DRIVE_CLOSE = 0x10,         // following m_target closely; never read
    DRIVE_TARGET_MARGIN = 0x20, // no faster than m_target plus a margin
    DRIVE_NO_TURN = 0x40,       // the start
    DRIVE_NO_JUMP = 0x80,       // kept on the floor at the line's jumps
    DRIVE_NO_LEAN = 0x100,
    DRIVE_PLAYER_PACE = 0x200, // the player's speed, plus a boost
    DRIVE_SLOWED = 0x400       // slowed to 0x19000
  };
  // m_jump
  enum { JUMP_ENDED = -2, JUMP_NONE = 0, JUMP_FLYING = 1 };
  // m_groundEvent
  enum { GROUND_NONE, GROUND_LANDED, GROUND_JUMPED };

  Vector3
      m_rearPt; // its wheels' points, 0xCF5 behind and ahead (MotoAi::Ground)
  Vector3 m_frontPt;
  int m_rearFloorY; // and their floors' heights
  int m_frontFloorY;
  u8 m_pad254[0x18];
  Vector3 m_prevLastPos; // m_lastPos in the last frame; never read
  int m_speed;           // its speed
  Vector3 m_velocity;    // its velocity
  Vector3 m_takeoffVel;  // the velocity at takeoff (MotoAi::Turn): its y
                         // bounced back after landing, cut down each time
  int m_touchedFloor;    // pushed up to the floor this frame (MotoAi::Ground)
  int m_pitch; // its angles, as ints (m_angles.vx, m_angles.vy, m_angles.vz
               // from them)
  int m_yaw;
  int m_lean;
  Matrix m_rot;      // its matrix, from its angles and direction
  Matrix m_driftRot; // m_rot turned by m_driftYaw (the model's, when drifting)
  Vector3 m_dir;     // its direction
  Vector3 m_lastDir; // m_dir at MotoAi::Steer's start
  Vector3
      m_lastTurnDir; // and at MotoAi::Turn's end: what the next turn eases from
  int m_hit; // its velocity set by a hit (MotoAi::SetHitVelocity): it slides
             // off until the sideways speed is spent
  Vector3 m_unused30C; // the m_unused fields are only cleared or written
  Vector3 m_unused318; // only zeroed, never read
  int m_floorY;        // the floor's height
  Vector3 m_floorUp;   // and its normal
  int m_unused334;  // 700 or 350 by the race's category (MotoAi::Setup); never
                    // read
  int m_unused338;  // only written, never read
  int m_accelNow;   // the acceleration at its speed (MotoAi::Accel)
  int m_slopeAccel; // the slope's, eased (MotoAi::Slope)
  int m_unused344;  // only written, never read
  int m_laneOffset; // its racing line's offset across, eased
  int m_takeoff;    // it just left the floor: its flight is set from the
                    // velocity history (MotoAi::Turn)
  int m_unused350;
  int m_unused354;    // only written, never read
  int m_justLanded;   // it landed this frame
  short m_landFrames; // frames left blending m_landDir into its aim
  short m_hitFrames;  // frames left of a hit's slow pitch (MOTO_AI_HIT_FRAMES)
  Vector3 m_landDir;  // its direction when it landed
  int m_unused36C;    // set at a jump's end, cleared on the floor; never read
  int m_launchVy;     // the flight's vertical speed at takeoff (not 0)
  int m_airPitch;     // the flight's pitch and yaw
  int m_airYaw;
  int m_easeAirPitch; // set at a jump: the pitch eased in the air
  int m_easeAirYaw;   // and the yaw, until it's reached
  int m_starting; // at the start: BEHAVIOUR_START until it has run m_startDist
  Vector3 m_velHistory[MOTO_AI_VEL_HISTORY]; // its velocity in the last frames
                                             // on the floor (a ring): the
                                             // takeoff's is the highest
  int m_velNext;                             // the ring's next entry
  int m_velCount;                            // and how many it has had
  int m_discipline; // the race's discipline (RaceSettings::DISCIPLINE_*, at
                    // its setup)
  int m_pitchMove;  // eased from its pitch's change (MotoAi::Wheels): its
                    // model's channel's z position
  int m_pitchTurn;  // its channel's x angle
  int m_jump;       // JUMP_*: at the line's gates with bit 7 (MotoAi::Steer)
  int m_jumpGate;   // the gate it jumped at (-1 none)
  Vector3 m_aim;    // the point it steers to (MotoAi::Steer)
  int m_playerGap;  // how far it is ahead of the player's bike; never read
  u8 m_pad414[0xC];
  int m_pitchDrop; // the model's drop by its pitch's change
  int m_driftYaw;  // the model turned by a sharp turn (MotoAi::Lean, when
                   // drifting)
  int m_unused428;
  int m_surface;        // the surface under it (MotoAi::Behave)
  int m_pressure;       // how close it is to the player's bike, one place apart
                        // (4.12)
  int m_targetSpeed;    // the speed it aims for (MotoAi::Speeds)
  int m_breakTime;      // ms left of its break away ahead of the player
  int m_pressTime;      // ms left pressing the player
  int m_groundLevel;    // ONE on the floor, 0 in the air, by m_groundEvent
  int m_groundRate;     // its change (4.12 a s); only kept in m_lastGroundRate
  int m_lastGroundRate; // never read
  int m_groundEvent;    // GROUND_*
  int m_settings; // its index in the race module's AI settings (m_aiTunings)
  int m_dt;       // the frame's length (s, 4.12)
  int m_frameMs;  // and in ms; never read
  // Its settings (MotoAi::Setup, from the module's table by m_settings, scaled
  // by the difficulty)
  int m_accel0;      // the acceleration from a stop (MotoAi::Accel)
  int m_decel;       // added to the slope's when it's at its speed
  int m_maxSpeed;    // its top speed
  int m_lineBase;    // the racing lines' speeds above it are scaled
  int m_lineScale;   // by it (MotoAi::LineSpeed)
  int m_launchScale; // the takeoff's vertical speed scaled by it
  int m_group;       // its group (Track's m_groups)
  int m_breakSecs;   // m_breakTime and m_pressTime in seconds
  int m_pressSecs;
  int m_behindBoost; // added to the player's speed when it presses from behind
  int m_aheadBoost;  // and from ahead
  int m_startAccel;  // the acceleration at the start (BEHAVIOUR_START)
  int m_startDist;   // the start's distance
  int m_behaviour;   // BEHAVIOUR_*
  int m_driveFlags;  // DRIVE_*
  MotoAi *m_target;  // the bike it follows or presses

  // Its methods (chunk_42): the constructor and destructor, its matrix from
  // its angles, its reset (its lane from the race's kind), its settings by the
  // race's difficulty, a racing line's speed at a gate, the slope between its
  // two gates; the passes over the ring of AI bikes from this one (chunk_35's
  // frame: their speeds, steering along the lanes, turn and matrix); its
  // velocity history cleared (m_velHistory), its velocity set by a hit, its
  // motion reset, its crash asked for (its entry's m_crashStart), put back,
  // its bounce off a normal (vtable entry 2), its state copied from another;
  // the passes again (lean, the lane picked, the floor under it, the wheels'
  // and lean's easing), its acceleration at its speed, and whether its line's
  // gate is a stop
  MotoAi();
  virtual ~MotoAi();
  void UpdateMatrix();
  void Reset(CModuleMr3 *module);
  void Setup(CModuleMr3 *module, RaceEntry *entry, int tuning);
  int LineSpeed(int sec, int gate, int lane, int scale, int max, Track *track);
  void Slope(int *out, Track *track);
  static void Speeds(MotoAi *bike, int mask, Track *track);
  static void Steer(MotoAi *bike, CModuleMr3 *module);
  static void Turn(MotoAi *bike, CModuleMr3 *module);
  void ClearPoints();
  void SetHitVelocity(Vector3 *vel, int crash);
  void ResetMotion();
  void Crash();
  void PutBack();
  virtual void Bounce(Vector3 normal, int k);
  void Copy(MotoAi *source, CModuleMr3 *module);
  // Each AI bike from this one round the ring of racers: its behaviour by the
  // race's settings and the bikes around it
  static void Behave(MotoAi *bike, RaceEntry *entry, CModuleMr3 *module,
                     RaceSettings *settings, Track *track);
  static void Lean(MotoAi *bike, Track *track);
  void Accel(int max);
  static void PickLane(MotoAi *bike, Track *track);
  static void Ground(MotoAi *bike, CollSurface *surface, CModuleMr3 *module);
  int AtStop(Track *track);
  static void Wheels(MotoAi *bike);

  // The AI's state (motoai.cpp's .sbss, 0x800CB428-0x800CB478). Declared
  // from the last word to the first: GCC 2.91 writes a class's static members
  // in the reverse of their declarations. The highest m_pressure on the player
  // this frame (cleared by the frame, track.cpp) and, from s_followCapGap
  // on, the Track's m_ai settings as Setup scaled them
  static int s_slowLineScale;
  static int s_800CB470, s_800CB46C; // 800 and 1500 whatever the category,
                                     // never read
  static int s_groupCount;           // Track::m_groupCount, never read
  static int s_track170;             // Track::m_aiUnused170 scaled, never read
  static int s_closeFollowGap, s_closeStopGap, s_breakGap, s_followMargin;
  static int s_slowMaxSpeed;
  static int s_drifts; // the race's category is 1 to 4 (RaceInfo::m_category):
                       // the AI bikes' model follows their drift (Lean)
  static int s_slowAccel, s_pressMax, s_pressMin, s_nearMax;
  static int s_followSlowGap, s_nearMin, s_followCapGap;
  static int s_pressureMax;
  static int s_track15C; // Track::m_aiUnused15C's copy, never read
};

#endif
