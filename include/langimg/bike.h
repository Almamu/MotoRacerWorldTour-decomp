#ifndef LANGIMG_BIKE_H
#define LANGIMG_BIKE_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/collision.h"
#include "langimg/ease.h"
#include "langimg/gamestate.h"
#include "langimg/motobase.h"
#include "langimg/motor.h"
#include "langimg/mr3.h"

/* The human player's bike, CobjetMotoHumain (chunks 09-16; its name from the
 * game's class table, chunk_28), generated field by field from what the code
 * reads, so the padding has no meaning. Each frame RaceEntryStep (chunk_38)
 * puts the pad's buttons in its state (RaceEntryControls), then steps its
 * physics: the engine and drive, gravity, steering, drag, springs and
 * forces into its velocity, MotoMove (the next state's position from it),
 * the ground's contacts and the gearbox; MotoFrameEnd makes the next state
 * the current one. Positions and velocities are in 1/32 units, speeds m/s in
 * 4.12. */

extern "C" {
// The bike's state in a frame (0x24 bytes): the bike keeps the last, this
// frame's and the next (built by the physics)
struct MotoState {
  union {
    int m_00; // the buttons: 1 throttle, 2 brake, 4/8 steer, 0x10/0x20 shift
              // up/down
    u8 m_bytes[4];
  };
  Vector3 m_pos;
  int m_onGround, m_frontDown, m_backDown; // a wheel down, the front, the back
  int m_frontTravel, m_backTravel;         // the suspension's travel
};

// CobjetMotoHumain (0x5D4 bytes), on motobase.h's MotoBase (MotoBaseInit's
// class)
struct CobjetMotoHumain : MotoBase {
  Vector3 m_frontWheel;
  Vector3 m_rearWheel;
  int m_frontGroundY;
  int m_rearGroundY;
  Vector3 m_frontNormal;
  Vector3 m_rearNormal;
  MATRIX m_mat; // its rotation and position
  short
      m_driveShare; // the drive's share left after MotoLimitDrive's cut (4.12)
  short m_clutchIn;
  int m_dt;                // the frame's length in s (4.12)
  int m_dt2;               // and twice it
  short m_frameMs;         // in ms
  short m_looseGroundTime; // ms on loose ground (m_offRoad & 2), 0-300: the
                           // grip's blend
  int m_speed;             // its speed
  Vector3 m_velocity; // (1/32 units; MotoBase::m_baseVelocity is it in units)
  Vector3
      m_lastVelocity;  // m_velocity in the last step (m_accel from the change)
  int m_gearTopSpeed;  // the wheel speed at full revs in the gear, at most
                       // m_topSpeed
  short m_engineSpeed; // the engine speed
  short
      m_clutchRevs; // the engine speed the clutch slips from (m_clutchIn by it)
  int m_drive;
  int m_tractionLimit;
  int m_shift;        // gears to change by
  int m_clutch;       // the gearbox's state
  int m_sinceShift;   // ms since a gear change began
  int m_sinceUpshift; // ms since the last upshift (the automatic box downshifts
                      // after 1 s)
  int m_sinceShiftPress; // ms since the last shift button (the manual box: over
                         // 50 ms)
  s8 m_lastThrottleHeld; // m_throttleHeld, m_braking and m_boost in the last
                         // frame
  s8 m_lastBraking;
  s8 m_boostButton; // the 0x80 button without the boost, in mode 3: the front
                    // steps up higher
  s8 m_boost;   // the boost: the 0x80 button ("BOOST" in the menus' controls)
                // with the throttle
  s8 m_wheelie; // the boost lifting the front wheel
  s8 m_lastBoost;
  s8 m_brakeThrottle; // the throttle pressed with the brake held: full throttle
                      // at once
  u8 m_wheelspin; // the clutch slipping at high revs in the throttle's first 3
                  // s: a drift
  int m_heat; // the engine's heat, 0x333-0x1000, up with the boost and the revs
              // (the dashboard's bar, chunk_57)
  int m_overheated; // from 0x1000 until under 0xCCC: the torque / 8, the boost
                    // off, the alarm
  int m_throttleTime; // ms the throttle has been held
  int m_torqueBoost;  // the torque's factor (4.12): 2 with the boost, less at
                      // speed
  Vector3 m_force;    // the force on it
  Vector3 m_drag;     // x across, z along
  Vector3 m_pitchTorque;  // x: the torque on its pitch (springs, weight,
                          // acceleration)
  Vector3 m_pitchDamping; // x: the springs' damping's
  int m_fwdSpeedValid;
  int m_fwdSpeed;
  int m_groundLoad;  // its weight on the ground (MotoGroundForce; the grip's
                     // drag)
  Vector3 m_heading; // its heading
  Vector3 m_forward; // its forward axis (2.26): m_heading, or its angles' z
  Vector3 m_up;      // and its up axis
  Vector3
      m_steerHeading; // the heading turned by the steering (MotoSteerHeading)
  Vector3 m_moveDir;
  Vector3 m_step;
  Ease m_steerChan;
  int m_yaw; // its heading's angle (radians, 16 fraction bits; m_ry from it)
  int m_lastYaw;
  int m_lean;
  int m_lastLean;    // m_lean in the last frame
  s8 m_airBraked;    // braked in the air: a landing soon after loses speed
  s8 m_briefOffRoad; // the front off road (surfaces 1-3) within 300 ms of the
                     // road
  u8 m_pad3A6[0x2];
  int m_sinceRoad; // ms since the front was last on the road (MotoLanding, mode
                   // 0)
  int m_yawStep; // this frame's turn (MotoTurnMove turns a slow bike's move by
                 // it)
  int m_pitch;
  int m_lastPitch;          // m_pitch in the last frame
  Vector3 m_groundNormal;   // the ground's normal under the higher wheel
  Vector3 m_lastFrontWheel; // the wheels before this frame's move
  Vector3 m_lastRearWheel;
  Vector3 m_placedFrontWheel; // the wheels as last placed (the next move's
                              // m_lastFrontWheel)
  Vector3 m_placedRearWheel;
  s8 m_placed;  // set when it's placed (MotoPlaceAt, MotoPutBack); chunk_30's
                // camera is reset by it, and clears it
  s8 m_crashed; // set by MotoCrash, cleared when put back
  s8 m_automatic;
  s8 m_steerHeld; // a steering button held
  short m_throttleRamp;
  short m_gear;     // the gear
  int m_steerEased; // m_steerAngle eased (m_barAngle from it)
  int m_pitchRate;  // with 0x404 and 0x408, zeroed as a vector
  int m_404;        // only cleared
  int m_408;        // no use as a field (only its place in the struct)
  s8 m_holdStill; // braked to a stop (or placed): the brakes held on until the
                  // throttle
  s8 m_frontOnSurface1;     // the front on surface 1 (MotoBaseFrontSurface): no
                            // turned move
  u8 m_lastFrontOnSurface1; // in the last frame (never read)
  s8 m_frontOnSurface4; // the front on surface 4 (MotoSurfaceGrip): flat, its
                        // speed held
  s8 m_flatTakeoff; // left the ground with no crouch rate, in mode 2: its drag
                    // changed
  s8 m_crouchReleased; // the 0x200 button let go since the ground: the air
                       // pitch follows it
  s8 m_leanStepHeld;   // the steering held since m_cheatLean's last step
  u8 m_pad413[0x1];
  s8 m_shiftHeld;      // a shift button held since m_sideLook's last toggle
  s8 m_crouchForced;   // braking on a slope (modes 1 and 2): m_crouch held on
  u8 m_sideSlopeOn;    // m_sideSlope pushed the front this frame
  s8 m_leanStepped;    // cheat 8's lean stepped (chunk_30's camera swings while
                       // it's set)
  int m_cheatLean;     // the lean stepped by the steering (cheat 8, slow)
  int m_sideLook;      // mode 3: +-0x2AA, set and cleared by the shift buttons
                       // (chunk_30's camera)
  int m_surface4Speed; // the speed along that surface 4 holds it to (-1 off it)
  int m_sideSlope; // the ground's slope across the front wheel's move, past its
                   // limit
  short m_throttle;
  short m_landingLoss; // the speed a landing takes (4.12; below 0 it gains;
                       // MotoShowLandingSpeed)
  int m_brakeTime;
  int m_airTime;       // ms in the air
  int m_groundTime;    // ms since it landed
  int m_touchdownTime; // ms since the first wheel touched down, while m_inAir
  s8 m_inAir;          // in the air, until both wheels land
  s8 m_airPitch;       // the pitch left to follow the flight (MotoAirPitch)
  short m_slipstream;  // the slipstream's build-up (0-0x1000; MotoSlipstream,
                       // less air drag)
  int m_slide;         // its turned velocity across the heading (MotoTurn)
  int m_leanExtra; // added to the lean in m_rz (chunk_08 crouches by it); only
                   // cleared here
  int m_448;       // m_448-m_450 and m_458: only cleared (MotoReset)
  int m_44C;       // only written, never read
  int m_450;       // only written, never read
  int m_drifting;  // m_drift's target is up (off road, a spin, a slide, ...)
  int m_458;       // only written, never read
  Vector3 m_turnDir; // where the steering turns the velocity (MotoTurn)
  int m_steerRate;
  int m_steer;
  int m_moveScale;   // the frame's move scaled by it (MotoMove), 0x1000 whole
  int m_474;         // only cleared (MotoTurnReset)
  int m_randomDrift; // a random drift above the top speed (a motor with m_20 &
                     // 4)
  int m_randomDriftTimer; // ms until m_randomDrift is drawn again
  int m_offRoadTime;      // ms off the road (m_offRoad & 3): a drift past 0x97
  int m_offWheelsTime;    // ms not on both wheels
  int m_dragScale;        // m_drag.vx's scale (MotoTurn)
  s8 m_leanState; // MotoLeanStep (a motor with m_20 & 1): 0, 1 kicked out, 2
                  // back, 3 off road
  s8 m_lastLeanState;      // the last one
  short m_leanStateFrames; // the frames in it
  int m_leanStateTime;     // ms in it
  int m_leanDriftRange; // the drift's range in a lean state (MotoDrift: m_20 &
                        // 1, mode 0)
  int m_leanKick;       // the lean added at full m_leanKickEase
  Ease m_leanKickEase;
  Ease m_drift; // the drift: MotoTurn slides along m_turnDir by it (MotoDrift)
  int m_boostSlideTime; // ms in m_boostSlide
  u8 m_boostSlide;      // the boost held leaned at speed
  s8 m_brakeSlide;      // a braking slide, until the velocity lines up with the
                        // heading
  u8 m_highside; // a slide ended at speed: thrown to the side over 11 frames,
                 // then a fall
  u8 m_4DB;      // only set (1, MotoReset)
  int m_sidewaysTime; // ms at speed with the velocity well off the heading (a
                      // fall past it)
  Ease m_wobble;
  int m_wobbleTime;
  int m_tyreGrip; // -0x1000 to 0x1000, by the tyres and the time (MotoTyreWear)
  int m_tyreTime; // ms ridden faster than 3 m/s
  int m_takeoffPitch; // m_lastPitch at the take-off
  int m_takeoffSlope; // the velocity's slope at the take-off
  int m_landingJolt;  // a hard landing's loss, twice: shakes the wobble for 600
                      // ms
  int m_landingBoost; // a landing's gain, twice
  int m_highsideFrame;   // the frame in m_highside (0-10)
  Vector3 m_highsideDir; // the side it's thrown to
  s8 m_faceHeight; // the wheels take their face's height (chunk_38; else pushed
                   // out of it)
  s8 m_onSurface6; // mode 3: a wheel on surface 6, low (under 0x1000): put back
                   // after a while
  s8 m_surface6Armed; // set once off surface 6, cleared when chunk_32 puts the
                      // bike back
  s8 m_inSlipstream;  // behind another bike (MotoSlipstream; chunk_35 clears it
                      // each frame)
  s8 m_52C[4];        // 0x52C/0x52D: a fall on the front/back wheel's landing;
                      // 0x52E/0x52F: held at a wall
  int m_surface6Time; // ms on surface 6 (chunk_32: put back past 2.2 s, or 0.5
                      // s)
  // The crouch, by the 0x200 button: 0x1000 up, eased down to 0 while it's held
  // (or m_crouchForced) and back up; chunk_08's rider crouches by it, and
  // chunk_33 reads it, its rate and the rate at the take-off
  Ease m_crouch;
  int m_crouchState; // 0 up, 1 going down, 2 coming back, 3 coming back slowly
  int m_crouchRate;  // its speed
  int m_takeoffCrouchRate;
  int m_lastCrouchRate;    // m_crouchRate in the last frame
  CollPos m_lastFrontColl; // m_frontColl and m_rearColl as the frame starts
  CollPos m_lastRearColl;
  Motor *m_motor;
  int m_lastKmh;
  int m_time100;
  int m_timer100;
  int m_done100;
  int m_distance;
  int m_time400m;
  int m_timer400m;
  int m_speed400m;
  int m_done400m;
  MotoState *m_lastState; // the last frame's state, this one's and the next
  MotoState *m_state;
  MotoState *m_nextState;
};

// CobjetMotoHumain's vtable, constructor and destructor, written as plain
// functions on a struct under their mangled names (docs/decomp.md, "Headers")
extern u8 gMotoHumainVtable[] __asm__("_vt.16CobjetMotoHumain");

CobjetMotoHumain *
MotoHumainInit(CobjetMotoHumain *b) __asm__("__16CobjetMotoHumain");
void MotoSetMotor(CobjetMotoHumain *b);
void MotoHumainDelete(CobjetMotoHumain *b,
                      int flags) __asm__("_._16CobjetMotoHumain");
void MotoPlace(CobjetMotoHumain *b);
void MotoReset(CobjetMotoHumain *b);
void MotoStateClear(CobjetMotoHumain *b, MotoState *m);
void MotoSaveWheelColl(CobjetMotoHumain *b);
void MotoYawFromHeading(CobjetMotoHumain *b);
void MotoFrameEnd(CobjetMotoHumain *b);
void MotoGravity(CobjetMotoHumain *b);
// The wheels placed about a state's position, half the wheelbase each way
void MotoPlaceWheels(CobjetMotoHumain *b, MotoState *m);
// The rider's parts posed on the bike (its entry's channels 1, 21 to 24)
void MotoPoseParts(CobjetMotoHumain *b, struct RaceEntry *r, int draw);
// chunk_17: the object's fields from the frame's physics: its position, speeds,
// gear and revs shown, its angles (wrapped to +-pi) and its model's matrix
void MotoUpdateObject(CobjetMotoHumain *b);
// chunk_09: off the road (RumbleUpdate shakes the pad by the speed there)
int MotoOffRoad(CobjetMotoHumain *b);

// The rest of the bike file's functions (chunk_09), in their order
void MotoMatrixFromAngles(CobjetMotoHumain *b);
void MotoUpdateAngles(CobjetMotoHumain *b);
void MotoFrameStart(CobjetMotoHumain *b);
int MotoHitWall(CobjetMotoHumain *b, int front, int back, Vector3 n0,
                Vector3 n1, Vector3 p0, Vector3 p1, int k);
void MotoImpactSpin(CobjetMotoHumain *b, Vector3 *dir, int turn);
void MotoSpinStep(CobjetMotoHumain *b);
void MotoCrash(CobjetMotoHumain *b, SVECTOR *v);
void MotoCrashedStep(CobjetMotoHumain *b);
void MotoPutBack(CobjetMotoHumain *b);
int MotoDriveForce(CobjetMotoHumain *b);
int MotoEngineTorque(CobjetMotoHumain *b, int x);
int MotoEngineSpeedAt(CobjetMotoHumain *b, int x);
int MotoWheelSpeedAt(CobjetMotoHumain *b, int x);
void MotoClutchStep(CobjetMotoHumain *b);
void MotoEngineSpeedStep(CobjetMotoHumain *b);
void MotoGearboxStep(CobjetMotoHumain *b);
int MotoShiftUp(CobjetMotoHumain *b);
int MotoShiftDown(CobjetMotoHumain *b);
int MotoInNeutral(CobjetMotoHumain *b);
void MotoEngageClutch(CobjetMotoHumain *b);
void MotoMatchEngineSpeed(CobjetMotoHumain *b);
void MotoLimitDrive(CobjetMotoHumain *b, short *ratio);
void MotoGearbox(CobjetMotoHumain *b);
void MotoSpeedTimers(CobjetMotoHumain *b);
void MotoControlsStep(CobjetMotoHumain *b);
void MotoDriveStep(CobjetMotoHumain *b, int x, int y);
void MotoSimpleDrive(CobjetMotoHumain *b, int x, int y);
void MotoAirDrag(CobjetMotoHumain *b);
void MotoSlipstream(CobjetMotoHumain *b, CobjetMotoHumain *o, int again);
void MotoGroundDrag(CobjetMotoHumain *b);
// Empty, a step of the frame's physics (after MotoSteerHeading, RaceEntryStep)
void func_8002A260(CobjetMotoHumain *b);
void MotoTurnMove(CobjetMotoHumain *b, Vector3 *v);
// The steering (RaceEntryStep): the stick's or the buttons' (x, f), then the
// turn it makes
void MotoSteer(CobjetMotoHumain *b, int x, int f);
void MotoMove(CobjetMotoHumain *b);
void MotoAirPitch(CobjetMotoHumain *b, int steer, int f);
void MotoGroundForce(CobjetMotoHumain *b);
void MotoResetSuspension(CobjetMotoHumain *b);
void MotoSprings(CobjetMotoHumain *b);
void MotoSuspensionTravel(CobjetMotoHumain *b, int front);
int MotoGroundAt(CobjetMotoHumain *b, CollPos *g, Vector3 *p, Vector3 *n, int y,
                 int f);
void MotoGroundContacts(CobjetMotoHumain *b, Vector3 *p0, Vector3 *n0,
                        Vector3 *p1, Vector3 *n1);
int MotoFollowGround(CobjetMotoHumain *b, Vector3 *v, Vector3 n, int k, int f);
int MotoFollowGround1(CobjetMotoHumain *b, Vector3 *v, Vector3 n);
// m_crouch stepped by the 0x200 button (not in mode 0), its state and rate
// (MotoLanding)
void MotoCrouchStep(CobjetMotoHumain *b, int a, int c);
void MotoShowLandingSpeed(CobjetMotoHumain *b, int v);
void MotoLanding(CobjetMotoHumain *b, int a1, int a2);
void MotoUpdateSpeed(CobjetMotoHumain *b);
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
void MotoSetForwardSpeed(CobjetMotoHumain *b, int v);
// m_steerHeading: the heading, turned by the steering in modes 1 and 2
// (RaceEntryStep)
void MotoSteerHeading(CobjetMotoHumain *b);
void MotoGroundAxes(CobjetMotoHumain *b, Vector3 *a, Vector3 *c);
// *p brought towards 0 by |k|, scaled by the ground's side slope
// (MotoVelocityStep, modes 1-3)
void MotoSlopeDamp(CobjetMotoHumain *b, int *p, int k);
void MotoVelocityStep(CobjetMotoHumain *b);
void MotoAccelPitch(CobjetMotoHumain *b);
void MotoSuspensionPitch(CobjetMotoHumain *b);
void MotoLeanStep(CobjetMotoHumain *b);
// Empty, a step of the frame's physics (before MotoPitchStep, RaceEntryStep)
void func_8002FF34(CobjetMotoHumain *b);
void MotoPitchStep(CobjetMotoHumain *b);
void MotoLimitStep(CobjetMotoHumain *b);
void MotoSurfaceGrip(CobjetMotoHumain *b);
void MotoSetHitVelocity(CobjetMotoHumain *b, Vector3 *p, int f);
void MotoSetFrameTime(CobjetMotoHumain *b, short v);
void MotoTurnReset(CobjetMotoHumain *b);
int MotoWobble(CobjetMotoHumain *b);
void MotoSteerAnalog(CobjetMotoHumain *b, int x, int f);
void MotoSteerDigital(CobjetMotoHumain *b, int x, int f);
void MotoTurn(CobjetMotoHumain *b);
int MotoDrift(CobjetMotoHumain *b);
void MotoTyreWear(CobjetMotoHumain *b);
void MotoPlaceAt(CobjetMotoHumain *b, Vector3 *p, SVECTOR *r);
int MotoShouldShiftUp(CobjetMotoHumain *b);
void MotoPlaceFrom(CobjetMotoHumain *b, CobjetMotoHumain *s);

// The bike file's vector helpers (chunk_09's head): a perpendicular in the
// ground's plane, turns to the side, a vector's length set, a plane's y
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
void VecTurnSide(Vector3 *v, int shift, int a, int b);
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs, int c,
                    int cs);
int VecCrossYShift(Vector3 *a, Vector3 *b, int s);
void PlaneY(Vector3 *v, Vector3 n);
void PlaneY26(Vector3 *v, Vector3 n);
void VecScaleToLength(Vector3 *v, int len, int shift);
}

#endif
