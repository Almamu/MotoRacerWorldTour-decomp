#ifndef LANGIMG_BIKE_H
#define LANGIMG_BIKE_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/collision.h"
#include "langimg/ease.h"
#include "langimg/gamestate.h"
#include "langimg/matrix.h"
#include "langimg/motobase.h"
#include "langimg/motor.h"
#include "langimg/mr3.h"
#include "langimg/svector.h"
#include <libgte.h>

// CobjetMotoHumain's vtable is GCC's, in bike.cpp's data (docs/decomp.md,
// "Vtables").

/* The human player's bike, CobjetMotoHumain (chunks 09-16; its name from the
 * game's class table, chunk_28), generated field by field from what the code
 * reads, so the padding has no meaning. Each frame CModuleMr3::RaceEntryStep
 * (chunk_38) puts the pad's buttons in its state
 * (CModuleMr3::RaceEntryControls), then steps its physics: the engine and
 * drive, gravity, steering, drag, springs and forces into its velocity,
 * CobjetMotoHumain::Move (the next state's position from it), the ground's
 * contacts and the gearbox; CobjetMotoHumain::FrameEnd makes the next state the
 * current one. The states' positions and velocities are in 1/32 of a 4.12
 * metre (units.h's POSITION, VELOCITY; MotoBase::m_pos is theirs >> 5, in
 * METRES), speeds m/s in 4.12.
 */

// The bike's state in a frame (0x24 bytes): the bike keeps the last, this
// frame's and the next (built by the physics)
struct MotoState {
  // m_buttons: the buttons held (RaceEntry::m_held, set by the pad's events)
  enum {
    BUTTON_THROTTLE = 0x1,
    BUTTON_BRAKE = 0x2,
    BUTTON_LEFT = 0x4,
    BUTTON_RIGHT = 0x8,
    BUTTON_GEAR_UP = 0x10,
    BUTTON_GEAR_DOWN = 0x20,
    BUTTON_BOOST = 0x80,
    BUTTON_UP = 0x100,
    BUTTON_DOWN = 0x200 // the crouch
  };

  union {
    int m_buttons; // the buttons (BUTTON_*)
    u8 m_bytes[4];
  };
  Vector3 m_pos;
  int m_onGround, m_frontDown, m_backDown; // a wheel down, the front, the back
  int m_frontTravel, m_backTravel;         // the suspension's travel
};

// CobjetMotoHumain::AirPitch: a stick's pitch under this leaves the pitch to
// the flight
#define BIKE_PITCH_DEAD_ZONE 15
// and the turns of m_halfPi it takes off (or adds to) a runaway pitch at most
// before it zeroes it
#define BIKE_PITCH_WRAPS 100
// The highside's frames (CobjetMotoHumain::m_highsideFrame, Turn): the bike
// turned to m_highsideDir over them, then thrown off
#define BIKE_HIGHSIDE_FRAMES 11
// The most turns of 2 pi each wrap of m_yaw and m_angles.vy to +-pi takes
// (CobjetMotoHumain::PitchStep, UpdateObject), each way
#define BIKE_ANGLE_WRAPS 100

// CobjetMotoHumain (0x5D4 bytes), on motobase.h's MotoBase
class CobjetMotoHumain : public MotoBase {
public:
  // m_clutch
  enum {
    CLUTCH_IN,        // driving
    CLUTCH_ENGAGING,  // the drive coming back after a change
    CLUTCH_NEUTRAL,   // in neutral (the shift dropped)
    CLUTCH_SHIFT_UP,  // a gear change up under way
    CLUTCH_SHIFT_DOWN // and down
  };
  // m_leanState
  enum {
    LEAN_NONE,
    LEAN_KICKED, // kicked out
    LEAN_BACK,   // coming back
    LEAN_OFF_ROAD
  };
  // m_crouchState
  enum {
    CROUCH_UP,
    CROUCH_GOING_DOWN,
    CROUCH_RISING,     // coming back up
    CROUCH_RISING_SLOW // coming back up slowly
  };
  // m_falls' entries
  enum {
    FALL_FRONT_LANDING, // a fall asked as the front wheel lands
    FALL_BACK_LANDING,  // and the back
    FALL_FRONT_WALL,    // the front wheel held back at a wall (the trial bikes)
    FALL_BACK_WALL      // and the back
  };

  Vector3 m_frontWheel;
  Vector3 m_rearWheel;
  int m_frontGroundY;
  int m_rearGroundY;
  Vector3 m_frontNormal;
  Vector3 m_rearNormal;
  Matrix m_mat;       // its rotation and position
  short m_driveShare; // the drive's share left after
                      // CobjetMotoHumain::LimitDrive's cut (4.12)
  short m_clutchIn;
  int m_dt;                // the frame's length in s (4.12)
  int m_dt2;               // and twice it
  short m_frameMs;         // in ms
  short m_looseGroundTime; // ms on loose ground (m_offRoad & OFF_ROAD_LOOSE),
                           // 0-300: the grip's blend
  int m_speed;             // its speed
  Vector3 m_velocity;      // (VELOCITY; MotoBase::m_baseVelocity is it >> 5)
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
  int m_clutch;       // the gearbox's state (CLUTCH_*)
  int m_sinceShift;   // ms since a gear change began
  int m_sinceUpshift; // ms since the last upshift (the automatic box downshifts
                      // after 1 s)
  int m_sinceShiftPress; // ms since the last shift button (the manual box: over
                         // 50 ms)
  s8 m_lastThrottleHeld; // m_throttleHeld, m_braking and m_boost in the last
                         // frame
  s8 m_lastBraking;
  s8 m_boostButton; // BUTTON_BOOST without the boost, on the trial bikes: the
                    // front steps up higher
  s8 m_boost;       // the boost: BUTTON_BOOST ("BOOST" in the menus' controls)
                    // with the throttle
  s8 m_wheelie;     // the boost lifting the front wheel
  s8 m_lastBoost;
  s8 m_brakeThrottle; // the throttle pressed with the brake held: full throttle
                      // at once
  s8 m_wheelspin; // the clutch slipping at high revs in the throttle's first 3
                  // s: a drift
  int m_heat; // the engine's heat, 0.2 to 1 (4.12), up with the boost and the
              // revs (the dashboard's bar, chunk_57)
  int m_overheated;   // from 1 until under 0.8: the torque / 8, the boost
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
  int m_groundLoad;  // its weight on the ground (CobjetMotoHumain::GroundForce;
                     // the grip's drag)
  Vector3 m_heading; // its heading
  Vector3 m_forward; // its forward axis (2.26): m_heading, or its angles' z
  Vector3 m_up;      // and its up axis
  Vector3 m_steerHeading; // the heading turned by the steering
                          // (CobjetMotoHumain::SteerHeading)
  Vector3 m_moveDir;
  Vector3 m_step;
  Ease m_steerChan;
  int m_yaw; // its heading's angle (radians, 16 fraction bits; m_angles.vy from
             // it)
  int m_lastYaw;
  int m_lean;
  int m_lastLean;    // m_lean in the last frame
  s8 m_airBraked;    // braked in the air: a landing soon after loses speed
  s8 m_briefOffRoad; // the front off road (CollFace::SURFACE_LOW_GRIP to
                     // SURFACE_ROUGH) within 300 ms of the road
  int m_sinceRoad;   // ms since the front was last on the road
                     // (CobjetMotoHumain::Landing, the road bikes)
  int m_yawStep; // this frame's turn (CobjetMotoHumain::TurnMove turns a slow
                 // bike's move by it)
  int m_pitch;
  int m_lastPitch;          // m_pitch in the last frame
  Vector3 m_groundNormal;   // the ground's normal under the higher wheel
  Vector3 m_lastFrontWheel; // the wheels before this frame's move
  Vector3 m_lastRearWheel;
  Vector3 m_placedFrontWheel; // the wheels as last placed (the next move's
                              // m_lastFrontWheel)
  Vector3 m_placedRearWheel;
  s8 m_placed;  // set when it's placed (CobjetMotoHumain::PlaceAt,
                // CobjetMotoHumain::PutBack); chunk_30's camera is reset by it,
                // and clears it
  s8 m_crashed; // set by CobjetMotoHumain::Crash, cleared when put back
  s8 m_automatic;
  s8 m_steerHeld; // a steering button held
  short m_throttleRamp;
  short m_gear;     // the gear
  int m_steerEased; // m_steerAngle eased (m_barAngle from it)
  int m_pitchRate;  // with 0x404 and 0x408, zeroed as a vector
  int m_unused404;  // only cleared
  int m_unused408;  // no use as a field (only its place in the struct)
  s8 m_holdStill; // braked to a stop (or placed): the brakes held on until the
                  // throttle
  s8 m_frontOnLowGrip;     // the front on CollFace::SURFACE_LOW_GRIP
                           // (MotoBase::FrontSurface): no turned move
  u8 m_lastFrontOnLowGrip; // in the last frame (never read)
  s8 m_frontOnKerb;        // the front on CollFace::SURFACE_KERB
                    // (CobjetMotoHumain::SurfaceGrip): flat, its speed held
  s8 m_flatTakeoff;    // left the ground with no crouch rate, on the supercross
                       // bikes: its drag changed
  s8 m_crouchReleased; // BUTTON_DOWN let go since the ground: the air
                       // pitch follows it
  s8 m_leanStepHeld;   // the steering held since m_cheatLean's last step
  u8 m_unused413[0x1];
  s8 m_shiftHeld;    // a shift button held since m_sideLook's last toggle
  s8 m_crouchForced; // braking on a slope (the dirt bikes): m_crouch held on
  s8 m_sideSlopeOn;  // m_sideSlope pushed the front this frame
  s8 m_leanStepped;  // cheat 8's lean stepped (chunk_30's camera swings while
                     // it's set)
  int m_cheatLean;   // the lean stepped by the steering (GameState::CHEAT_LEAN,
                     // slow)
  int m_sideLook;    // the trial bikes: +-DEGREES(60), set and cleared by the
                     // shift buttons (chunk_30's camera)
  int m_kerbSpeed;   // the speed along that the kerb holds it to (-1 off it)
  int m_sideSlope; // the ground's slope across the front wheel's move, past its
                   // limit
  short m_throttle;
  short m_landingLoss; // the speed a landing takes (4.12; below 0 it gains;
                       // RaceEntry::ShowLandingSpeed)
  int m_brakeTime;
  int m_airTime;       // ms in the air
  int m_groundTime;    // ms since it landed
  int m_touchdownTime; // ms since the first wheel touched down, while m_inAir
  s8 m_inAir;          // in the air, until both wheels land
  s8 m_airPitch;       // the pitch left to follow the flight
                       // (CobjetMotoHumain::AirPitch)
  short m_slipstream;  // the slipstream's build-up (0 to ONE;
                       // CobjetMotoHumain::Slipstream, less air drag)
  int m_slide;         // its turned velocity across the heading
                       // (CobjetMotoHumain::Turn)
  int m_leanExtra;     // added to the lean in m_angles.vz (chunk_08 crouches by
                       // it); only cleared here
  int m_unused448;     // m_unused448-450 and m_unused458: only cleared
                       // (CobjetMotoHumain::Reset)
  int m_unused44C;     // only written, never read
  int m_unused450;     // only written, never read
  int m_drifting;    // m_drift's target is up (off road, a spin, a slide, ...)
  int m_unused458;   // only written, never read
  Vector3 m_turnDir; // where the steering turns the velocity
                     // (CobjetMotoHumain::Turn)
  int m_steerRate;
  int m_steer;
  int m_moveScale;   // the frame's move scaled by it (CobjetMotoHumain::Move),
                     // 0x1000 whole
  int m_unused474;   // only cleared (CobjetMotoHumain::TurnReset)
  int m_randomDrift; // a random drift above the top speed (a motor with
                     // Motor::FLAG_RANDOM_DRIFT)
  int m_randomDriftTimer; // ms until m_randomDrift is drawn again
  int m_offRoadTime;   // ms off the road (any m_offRoad): a drift past 0.15 s
  int m_offWheelsTime; // ms not on both wheels
  int m_dragScale;     // m_drag.vx's scale (CobjetMotoHumain::Turn)
  s8 m_leanState;      // CobjetMotoHumain::LeanStep (Motor::FLAG_LEAN_KICK):
                       // LEAN_*
  s8 m_lastLeanState;  // the last one
  short m_leanStateFrames; // the frames in it
  int m_leanStateTime;     // ms in it
  int m_leanDriftRange;    // the drift's range in a lean state
                           // (CobjetMotoHumain::Drift: FLAG_LEAN_KICK, the road
                           // bikes)
  int m_leanKick;          // the lean added at full m_leanKickEase
  Ease m_leanKickEase;
  Ease m_drift; // the drift: CobjetMotoHumain::Turn slides along m_turnDir by
                // it (CobjetMotoHumain::Drift)
  int m_boostSlideTime; // ms in m_boostSlide
  s8 m_boostSlide;      // the boost held leaned at speed
  s8 m_brakeSlide;      // a braking slide, until the velocity lines up with the
                        // heading
  s8 m_highside;  // a slide ended at speed: thrown to the side over 11 frames,
                  // then a fall
  u8 m_unused4DB; // only set (1, CobjetMotoHumain::Reset)
  int m_sidewaysTime; // ms at speed with the velocity well off the heading (a
                      // fall past it)
  Ease m_wobble;
  int m_wobbleTime;
  int m_tyreGrip;     // -ONE to ONE, by the tyres and the time
                      // (CobjetMotoHumain::TyreWear)
  int m_tyreTime;     // ms ridden faster than 3 m/s
  int m_takeoffPitch; // m_lastPitch at the take-off
  int m_takeoffSlope; // the velocity's slope at the take-off
  int m_landingJolt;  // a hard landing's loss, twice: shakes the wobble for 600
                      // ms
  int m_landingBoost; // a landing's gain, twice
  int m_highsideFrame;   // the frame in m_highside (0-10)
  Vector3 m_highsideDir; // the side it's thrown to
  s8 m_faceHeight; // the wheels take their face's height (chunk_38; else pushed
                   // out of it)
  s8 m_onRunEnd;   // the trial bikes: a wheel on the ground ending a run
                 // (SURFACE_SHADED), low (under 0x1000): put back after a while
  s8 m_runEndArmed;  // set once off it, cleared when chunk_32 puts the
                     // bike back
  s8 m_inSlipstream; // behind another bike (CobjetMotoHumain::Slipstream;
                     // chunk_35 clears it each frame)
  union {
    s8 m_falls[4]; // 0x52C/0x52D: a fall on the front/back wheel's landing;
                   // 0x52E/0x52F: held at a wall
    u16 m_landingFalls; // the two landing falls, tested together
    int m_fallsWord;    // all four, tested together
  };
  int m_runEndTime; // ms on it (chunk_32: put back past 2.2 s, or 0.5
                    // s)
  // The crouch, by BUTTON_DOWN: ONE up, eased down to 0 while it's held
  // (or m_crouchForced) and back up; chunk_08's rider crouches by it, and
  // chunk_33 reads it, its rate and the rate at the take-off
  Ease m_crouch;
  int m_crouchState; // CROUCH_*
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

  // Its methods (bike.cpp, chunks 09-17); Reset hides MotoBase's, which it
  // calls first
  void SetMotor();
  void Place();
  void Reset();
  void StateClear(MotoState *state);
  void SaveWheelColl();
  void YawFromHeading();
  void FrameEnd();
  void Gravity();
  // The wheels placed about a state's position, half the wheelbase each way
  void PlaceWheels(MotoState *state);
  // The rider's parts posed on the bike (its entry's RaceEntry::CHAN_*)
  void PoseParts(struct RaceEntry *entry, int draw);
  // chunk_17: the object's fields from the frame's physics: its position,
  // speeds, gear and revs shown, its angles (wrapped to +-pi) and its model's
  // matrix
  void UpdateObject();
  // chunk_09: off the road (Rumble::Update shakes the pad by the speed there)
  int OffRoad();
  // The rest of the bike file's functions (chunk_09), in their order
  void MatrixFromAngles();
  void UpdateAngles();
  void FrameStart();
  int HitWall(int front, int back, Vector3 frontNormal, Vector3 backNormal,
              Vector3 frontPoint, Vector3 backPoint, int bounce);
  void ImpactSpin(Vector3 *dir, int turn);
  void SpinStep();
  void Crash(SVector *angles);
  void CrashedStep();
  void PutBack();
  int DriveForce();
  int EngineTorque(int revs);
  int EngineSpeedAt(int speed);
  int WheelSpeedAt(int revs);
  void ClutchStep();
  void EngineSpeedStep();
  void GearboxStep();
  int ShiftUp();
  int ShiftDown();
  int InNeutral();
  void EngageClutch();
  void MatchEngineSpeed();
  void LimitDrive(short *ratio);
  void Gearbox();
  void SpeedTimers();
  void ControlsStep();
  void DriveStep(int stick, int analog);
  void SimpleDrive(int stick, int analog);
  void AirDrag();
  void Slipstream(CobjetMotoHumain *ahead, int again);
  void GroundDrag();
  // Empty, a step of the frame's physics (after CobjetMotoHumain::SteerHeading,
  // CModuleMr3::RaceEntryStep)
  void StepAfterHeading();
  void TurnMove(Vector3 *move);
  // The steering (CModuleMr3::RaceEntryStep): the stick's or the buttons' (x,
  // f), then the turn it makes
  void Steer(int x, int f);
  void Move();
  // The pitch in the air from the stick's pitch (pitchInput, the stick's
  // when analog) or the buttons
  void AirPitch(int pitchInput, int analog);
  void GroundForce();
  void ResetSuspension();
  void Springs();
  void SuspensionTravel(int front);
  int GroundAt(CollPos *coll, Vector3 *pos, Vector3 *normal, int groundY,
               int faceHeight);
  void GroundContacts(Vector3 *frontPos, Vector3 *frontFaceNormal,
                      Vector3 *rearPos, Vector3 *rearFaceNormal);
  int FollowGround(Vector3 *velocity, Vector3 normal, int share,
                   int keepLength);
  int FollowGround1(Vector3 *velocity, Vector3 normal);
  // m_crouch stepped by BUTTON_DOWN (not on the road bikes), its state and rate
  // (CobjetMotoHumain::Landing; a small stick's pitch doesn't crouch)
  void CrouchStep(int pitchInput, int analog);
  void Landing(int pitchInput, int analog);
  void UpdateSpeed();
  int ForwardSpeed(MotoState *state);
  void SetForwardSpeed(int speed);
  // m_steerHeading: the heading, turned by the steering on the dirt bikes
  // (CModuleMr3::RaceEntryStep)
  void SteerHeading();
  void GroundAxes(Vector3 *forward, Vector3 *up);
  // *value brought towards 0 by |drag|, scaled by the ground's side slope
  // (CobjetMotoHumain::VelocityStep, not the road bikes)
  void SlopeDamp(int *value, int drag);
  void VelocityStep();
  void AccelPitch();
  void SuspensionPitch();
  void LeanStep();
  // Empty, a step of the frame's physics (before CobjetMotoHumain::PitchStep,
  // CModuleMr3::RaceEntryStep)
  void StepBeforePitch();
  void PitchStep();
  void LimitStep();
  void SurfaceGrip();
  void SetHitVelocity(Vector3 *velocity, int crash);
  void SetFrameTime(short ms);
  void TurnReset();
  int Wobble();
  void SteerAnalog(int steer, int axis);
  void SteerDigital(int steer, int axis);
  void Turn();
  int Drift();
  void TyreWear();
  void PlaceAt(Vector3 *pos, SVector *angles);
  int ShouldShiftUp();
  void PlaceFrom(CobjetMotoHumain *other);
  // The ground's normal (m_floorNormal) turned back by its heading, into v
  // (m and rr the caller's; rider.cpp's inline, defined there so bike.cpp,
  // the vtable's file, doesn't write it out)
  void FloorNormalTurned(Vector3 *v, Matrix *m, Vector3 *rr);

  CobjetMotoHumain();
  virtual ~CobjetMotoHumain();
};

#endif
