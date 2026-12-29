#ifndef LANGIMG_MOTOBASE_H
#define LANGIMG_MOTOBASE_H

#include "common.h"
#include "langimg/collision.h"
#include "langimg/race.h"
#include "langimg/vector.h"
#include "psyq.h"

/* A bike's base class (chunk_41, from its constructor MotoBaseInit to
 * MatRotationSV_41; docs/source_files.md), MotoBase being a placeholder name:
 * the game's class table names only CobjetMotoHumain (bike.h), one of the two
 * classes on it. The other is the AI's bike (chunk_42's class, kind 2 in
 * chunk_31's RaceMakeBike, 0x49C bytes). The object starts as a Cobjet (0x50
 * bytes, its vtable at 0x50), written here as its bytes, as bike.h always has;
 * the fields are those both classes share (0x54-0x234), generated from what the
 * code reads, so the padding has no meaning. Positions are in 1/32 units,
 * speeds m/s in 4.12. */

extern "C" {
struct MotoBase {
  u8 m_pad0[0x4];
  int m_flags;         // Cobjet's (cobjet.h's CNamed::m_flags)
  Vector3 m_cobjetPos; // Cobjet's m_pos
  u8 m_pad14[0x20];
  MATRIX *m_matp; // its model's matrix (Cobjet's m_matp)
  u8 m_pad38[0xB];
  s8 m_index; // its index in the race
  u8 m_44;    // Cobjet bytes; only set (1, chunk_31)
  u8 m_pad45[0xB];
  void *m_vtable;
  RaceEntry *m_entry; // its race entry
  s8 m_motorKind;     // the motor's kind
  s8 m_human; // the human player's bike, CobjetMotoHumain (its constructor sets
              // it), not the AI's
  u8 m_5A; // set by MotoBaseInit, cleared by both classes' constructors; never
           // read
  s8 m_landed;        // landed (chunk_44)
  u8 m_wallHitVolume; // an impact's sound volume (0-255; chunk_46 plays and
                      // clears it), from the wall hit's speed
  u8 m_bumpVolume;    // a bump's volume (MotoSetHitVelocity: the speed lost)
  u8 m_landVolume;    // a landing's volume (MotoLanding, by the takeoff slope);
                      // chunk_46 only clears it
  u8 m_5F;            // m_5F and m_60: only cleared, and m_5F copied to m_60
  u8 m_60;            // only written, never read
  s8 m_justPlaced;    // just put back or placed (chunk_38): its collision
                   // positions placed again before the walls' test; cleared by
                   // MotoBasePlaceColl
  u8 m_pad62[0x2];
  Vector3 m_pos;
  short m_rx;
  short m_ry;
  short m_rz; // its angles
  u8 m_pad76[0x2];
  Vector3 m_lastPos;
  Vector3 m_moveVel; // the last frame's move by the frame rate
                     // (MotoBaseUpdateVelocity)
  u8 m_pad90[0xC];
  Vector3 m_rearPos; // the rear wheel (CobjetMotoHumain::m_rearWheel in units)
  Vector3 m_lastRearPos; // in the last frame (MotoBaseKeepLast)
  Vector3 m_frontPos;    // the front wheel
  Vector3 m_lastFrontPos;
  int m_steerAngle; // the handlebar's angle (radians, 4.12): the motor's
                    // m_maxSteer at full lock
  int m_barAngle; // and as the model shows it, eased after it (its channel, the
                  // cockpit's bar)
  int m_frontWheelAngle; // the wheels' turns, the model's wheels spun by them
                         // (MotoPoseParts)
  int m_frontWheelRate;  // the forward speed over the front wheel's radius
  int m_rearWheelAngle;
  int m_rearWheelRate; // m_wheelSpeed over the back wheel's radius
  int m_wheelSpeed; // the drive wheel's speed (MotoMatchEngineSpeed takes the
                    // engine's from it)
  int m_sinceCrash; // ms since it crashed or was put back (no crash in the
                    // first 2-3 s)
  int m_sinceHit;   // ms since its last impact (MotoHitWall)
  short m_spinTime; // an impact's spin (MotoImpactSpin): the ms left, from 1000
  short m_spin;     // and the turn left, spent into m_yaw (MotoSpinStep)
  int m_accel;
  int m_yawOffset; // added to m_ry (the human's lean kick, the AI's lean),
                   // spent into its yaw by a wall hit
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
  int m_hudSpeed; // the speed the HUD shows (MotoBaseSpeed): m_forwardSpeed or
                  // m_moveSpeed in the motor's units, eased to 0 when stopped
  Vector3 m_forwardAxis; // its heading (or forward axis), shifted down to 4.12
  int m_144;             // only cleared
  u8 m_throttleOn; // the engine pulling (the throttle held, or with the brake;
                   // off when overheated): the engine's sound
  s8 m_throttleHeld; // the throttle held, without the brake (chunk_11)
  s8 m_braking;
  s8 m_wasBraking; // m_braking in the last frame (a skid's smoke)
  s8 m_steerDir;   // the steering: -1 (button 4), 1 (button 8), 0 none
  s8 m_far; // far from the player's bike, ahead or behind (MotoAiPickLane): the
            // AI's passes skip it
  s8 m_14E; // only cleared; m_far without it holds the rider's pose (chunk_38)
  s8 m_offRoad; // the ground under it by its grip (MotoSurfaceGrip): 0 the
                // road, 1-3 off it
  u8 m_lastRearSurface; // the surface under the back wheel in the last frame
  u8 m_pad151[0x3];
  int m_groundPitch;    // the ground's slope between the wheels (radians, 4.12)
  s8 m_onGround;        // on the ground (chunk_42)
  u8 m_lastOnGround;    // m_onGround in the last frame
  short m_cockpitPitch; // the cockpit view's pitch, smoothed (cockpit.h's
                        // CockpitAngles)
  u32 m_groundCount; // m_groundHistory's entries, up to 16 (MotoBaseKeepGround)
  int m_groundHistory;  // m_onGround's two bits shifted in each time
  Vector3 m_avoidEased; // m_avoidPush eased (the AI's aim moved by it)
  int m_sideOffset;     // the AI's offset across its line, eased (MotoAiSteer)
  Vector3 m_avoidPush;  // the push away from the bikes close by (MotoBaseAvoid)
  Vector3 m_180; // m_180, m_18C: the pushes to either side (MotoBaseAvoid,
                 // the walls' in MotoAiSteer); no reader tells which side
  Vector3 m_18C;
  int m_avoidSpeed;   // the speed's scale behind a bike close ahead
                      // (MotoBaseAvoid, 4.12)
  Vector3 m_avoidVel; // a velocity behind a bike close ahead (MotoBaseAvoid),
                      // added to the AI's move
  Vector3 m_avoidVelDecay; // what m_avoidVel loses each frame
  RacePos m_racePos;       // its place on the track
  CollPos *m_bodyColl;  // where its body is on the collision surface (chunk_38)
  CollPos *m_aheadColl; // and 0x147A ahead and behind it (MotoBasePlaceColl)
  CollPos *m_behindColl;
  CollPos *m_frontColl; // where its wheels are
  CollPos *m_rearColl;
};

struct CModuleMr3;

// Its functions (chunk_41), plain names on the struct as the class isn't known:
// the constructor and destructor (the five collision positions freed),
// everything moving reset, its speeds, wheels, revs and gear reset, the current
// values kept as the last ones, its gear and revs from its speed (the speeds'
// tables by its motor's kind), m_moveVel (the last frame's move by the frame
// rate)
MotoBase *MotoBaseInit(MotoBase *o);
void MotoBaseDelete(MotoBase *o, int f);
void MotoBaseReset(MotoBase *o);
void MotoBaseResetDrive(MotoBase *o);
void MotoBaseKeepLast(MotoBase *o);
void MotoBaseRevsFromSpeed(MotoBase *o);
void MotoBaseUpdateVelocity(MotoBase *o);
int MotoBaseGetSteerAngle(MotoBase *o);
void MotoBaseSetSteerAngle(MotoBase *o, int v);
int MotoBaseGetBarAngle(MotoBase *o);
void MotoBaseSetBarAngle(MotoBase *o, int v);
int MotoBaseBarTurn(
    MotoBase *o); // m_barAngle in 4096ths of a turn (the cockpit's handlebar)
// Vtable entry 2, empty here: the AI's (MotoAiBounce) turns its velocity off a
// wall's normal
void MotoBaseBounce(MotoBase *o, Vector3 v);
void MotoBaseGetPlace(MotoBase *o, int *sec,
                      int *pt); // its place's section and point
// The faces under it and 0x147A ahead and behind, into its five collision
// positions
void MotoBasePlaceColl(MotoBase *o, CollSurface *s);
void MotoBaseCopyColl(MotoBase *d, MotoBase *s);
int MotoBaseFrontSurface(MotoBase *o); // the surface under the front wheel
int MotoBaseRearSurface(MotoBase *o);  // and the back
int MotoBaseSpeed(MotoBase *o);        // m_hudSpeed, the speed the HUD shows
// Each AI bike from o in turn: the bikes close ahead and behind avoided
// (MotoBaseAvoid: its push away from one and its speed behind it)
void MotoBaseAvoidBikes(MotoBase *o, CModuleMr3 *g);
void MotoBaseAvoid(MotoBase *o, int *p, u8 *q, int a, int k, MotoBase *other,
                   int d);
void MotoBaseKeepGround(MotoBase *o); // m_onGround shifted into m_groundHistory
                                      // (m_groundCount counts)

// The AI's bike (chunk_42's class, 0x49C bytes; its vtable gMotoAiVtable): its
// model's motion along the track's racing lines, its wheels on the floor, its
// lean
struct MotoAi : MotoBase {
  Vector3 m_rearPt; // its wheels' points, 0xCF5 behind and ahead (MotoAiGround)
  Vector3 m_frontPt;
  int m_rearFloorY; // and their floors' heights
  int m_frontFloorY;
  u8 m_pad254[0x18];
  Vector3 m_prevLastPos; // m_lastPos in the last frame; never read
  int m_speed;           // its speed
  Vector3 m_velocity;    // its velocity
  Vector3 m_288; // m_288's y, m_294: a bounce off the floor (MotoAiTurn,
                 // MotoAiGround); not clear
  int m_294;
  int m_pitch; // its angles, as ints (m_rx, m_ry, m_rz from them)
  int m_yaw;
  int m_lean;
  MATRIX m_rot;      // its matrix, from its angles and direction
  MATRIX m_driftRot; // m_rot turned by m_driftYaw (the model's, when drifting)
  Vector3 m_dir;     // its direction
  Vector3 m_lastDir; // m_dir at MotoAiSteer's start
  Vector3
      m_lastTurnDir; // and at MotoAiTurn's end: what the next turn eases from
  int m_hit; // its velocity set by a hit (MotoAiSetHitVelocity): it slides off
             // until the sideways speed is spent
  Vector3
      m_30C; // m_30C, m_318, m_338, m_344, m_350, m_354, m_428: only cleared
  Vector3 m_318;     // only zeroed, never read
  int m_floorY;      // the floor's height
  Vector3 m_floorUp; // and its normal
  int m_334;      // 700 or 350 by the race's category (MotoAiSetup); never read
  int m_338;      // only written, never read
  int m_accelNow; // the acceleration at its speed (MotoAiAccel)
  int m_slopeAccel; // the slope's, eased (MotoAiSlope)
  int m_344;        // only written, never read
  int m_laneOffset; // its racing line's offset across, eased
  int m_takeoff;    // it just left the floor: its flight is set from the
                    // velocity history (MotoAiTurn)
  int m_350;
  int m_354;          // only written, never read
  int m_justLanded;   // it landed this frame
  short m_landFrames; // frames left blending m_landDir into its aim
  short m_hitFrames;  // frames left of a hit's slow pitch (25)
  Vector3 m_landDir;  // its direction when it landed
  int m_36C;          // set at a jump's end, cleared on the floor; never read
  int m_launchVy;     // the flight's vertical speed at takeoff (not 0)
  int m_airPitch;     // the flight's pitch and yaw
  int m_airYaw;
  int m_easeAirPitch; // set at a jump: the pitch eased in the air
  int m_easeAirYaw;   // and the yaw, until it's reached
  int m_starting; // at the start: m_behaviour 6 until it has run m_startDist
  Vector3 m_velHistory[8]; // its velocity in the last frames on the floor (a
                           // ring): the takeoff's is the highest
  int m_velNext;           // the ring's next entry
  int m_velCount;          // and how many it has had
  int m_raceState; // the race's state (RaceSettings::m_state, at its setup)
  int m_pitchMove; // eased from its pitch's change (MotoAiWheels): its model's
                   // channel's z position
  int m_pitchTurn; // its channel's x angle
  int m_jump;      // 1 in a jump (MotoAiSteer, the line's gates with bit 7),
                   // -2 at its end, 0 none
  int m_jumpGate;  // the gate it jumped at (-1 none)
  Vector3 m_aim;   // the point it steers to (MotoAiSteer)
  int m_playerGap; // how far it is ahead of the player's bike; never read
  u8 m_pad414[0xC];
  int m_pitchDrop; // the model's drop by its pitch's change
  int m_driftYaw;  // the model turned by a sharp turn (MotoAiLean, when
                   // drifting)
  int m_428;
  int m_surface;     // the surface under it (MotoAiBehave)
  int m_pressure;    // how close it is to the player's bike, one place apart
                     // (4.12)
  int m_targetSpeed; // the speed it aims for (MotoAiSpeeds)
  int m_breakTime;   // ms left of its break away ahead of the player (state 1)
  int m_pressTime;   // ms left pressing the player (state 7)
  int m_groundLevel; // 0x1000 on the floor, 0 in the air, by m_groundEvent
  int m_groundRate;  // its change (4.12 a s); only kept in m_lastGroundRate
  int m_lastGroundRate; // never read
  int m_groundEvent;    // 1 landed, 2 jumped
  int m_settings;       // its index in the race module's AI settings (m_390)
  int m_dt;             // the frame's length (s, 4.12)
  int m_frameMs;        // and in ms; never read
  // Its settings (MotoAiSetup, from the module's table by m_settings, scaled by
  // the difficulty)
  int m_accel0;      // the acceleration from a stop (MotoAiAccel)
  int m_decel;       // added to the slope's when it's at its speed
  int m_maxSpeed;    // its top speed
  int m_lineBase;    // the racing lines' speeds above it are scaled
  int m_lineScale;   // by it (MotoAiLineSpeed)
  int m_launchScale; // the takeoff's vertical speed scaled by it
  int m_group;       // its group (Track's m_groups)
  int m_breakSecs;   // m_breakTime and m_pressTime in seconds
  int m_pressSecs;
  int m_behindBoost; // added to the player's speed when it presses from behind
  int m_aheadBoost;  // and from ahead
  int m_startAccel;  // the acceleration at the start (m_behaviour 6)
  int m_startDist;   // the start's distance
  // What it does (MotoAiBehave): 0 its line, 1 break away ahead of the
  // player, 2 follow m_target, 3 held behind m_target at a stop, 4 the race
  // over, 5 follow m_target closely, 6 the start, 7 press the player, 8 set by
  // the traffic (chunk_48)
  int m_behaviour;
  // And how (by m_behaviour and the surface): 1 half the lines' speeds, 2 the
  // slow settings' speeds, 4 no faster than m_target, 8 stopped, 0x20
  // m_target's speed plus a margin, 0x40 no turning (the start), 0x100 no lean,
  // 0x200 the player's pace, 0x400 slowed to 0x19000 (bits 0x10, 0x80 also set)
  int m_driveFlags;
  MotoAi *m_target; // the bike it follows or presses
};

// Its functions (chunk_42), plain names: the constructor and destructor, its
// matrix from its angles, its reset (its lane from the race's kind), its
// settings by the race's difficulty, a racing line's speed at a gate, the slope
// between its two gates; the passes over the ring of AI bikes from m
// (chunk_35's frame: their speeds, steering along the lanes, turn and matrix);
// its velocity history cleared (m_velHistory), its velocity set by a
// hit, its motion reset, its crash asked for (its entry's m_crashStart), put
// back, its bounce off a normal (vtable entry 2), its state copied from
// another; the passes again (lean, the lane picked, the floor under it, the
// wheels' and lean's easing), its acceleration at its speed, and whether its
// line's gate is a stop
MotoAi *MotoAiInit(MotoAi *o);
void MotoAiDelete(MotoAi *o, int f);
void MotoAiUpdateMatrix(MotoAi *o);
void MotoAiReset(MotoAi *o, CModuleMr3 *g);
void MotoAiSetup(MotoAi *o, CModuleMr3 *g, RaceEntry *b, int k);
int MotoAiLineSpeed(MotoAi *o, int i, int j, int k, int s, int max, Track *t);
void MotoAiSlope(MotoAi *o, int *out, Track *t);
void MotoAiSpeeds(MotoAi *m, int mask, Track *t);
void MotoAiSteer(MotoAi *m, CModuleMr3 *g);
void MotoAiTurn(MotoAi *m, CModuleMr3 *g);
void MotoAiClearPoints(MotoAi *o);
void MotoAiSetHitVelocity(MotoAi *m, Vector3 *v, int f);
void MotoAiResetMotion(MotoAi *m);
void MotoAiCrash(MotoAi *m);
void MotoAiPutBack(MotoAi *m);
void MotoAiBounce(MotoAi *m, Vector3 n);
void MotoAiCopy(MotoAi *d, MotoAi *s, CModuleMr3 *g);
// Each AI bike from m round the ring of racers: its behaviour by the race's
// state (h's m_state) and the bikes around it
void MotoAiBehave(MotoAi *m, RaceEntry *b, CModuleMr3 *o, RaceSettings *h,
                  Track *c);
void MotoAiLean(MotoAi *m, Track *c);
void MotoAiAccel(MotoAi *m, int max);
void MotoAiPickLane(MotoAi *m, Track *c);
void MotoAiGround(MotoAi *m, CollSurface *g, CModuleMr3 *o);
int MotoAiAtStop(MotoAi *m, Track *t);
void MotoAiWheels(MotoAi *b);
}

#endif
