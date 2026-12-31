#ifndef LANGIMG_MOTOR_H
#define LANGIMG_MOTOR_H

#include "common.h"

struct Motor;

// The gearbox's gears (MotorParts::m_gearbox, the setups')
#define MOTOR_PARTS_MAX_GEARS 6

// Two scales of the motor's values, in 4096ths
struct MotorScale {
  u16 a, b;
};
// The power curve's points (MotorParts::m_curve: CURVE_*)
#define MOTOR_CURVE_POINTS 3

#define MOTOR_PARTS_PART_COUNT 8 // the parts (MotorParts::m_choices)

// The parts' table: how many choices each part has, and per choice the factors
// of the gears' ratios (a fraction: [0] / [1]) and the scales of the engine's
// power curve
struct MotorParts {
  enum {
    PART_FINAL_DRIVE = 6, // m_choices' entries after the gears'
    PART_WHEEL
  };
  // m_curve's points
  enum { CURVE_IDLE, CURVE_PEAK, CURVE_REDLINE };

  int m_choices[MOTOR_PARTS_PART_COUNT]; // per part: the gearbox's per gear,
                                         // the final drive, the wheel
  u8 m_gearbox[6][6][2];                 // 0x20: per gear, per gearbox choice
  u8 m_finalDrive[4][2];                 // 0x68: per final drive choice
  u8 m_wheel[40][2];                     // 0x70: per wheel choice
  int m_engines; // 0xC0: how many engine choices (the CURVE page's)
  // 0xC4: the engine's power curve's scales, per point and engine choice:
  // [0] at idle (m_power0's, m_idle's), [1] at the peak (m_peakPower's,
  // m_peakRpm's), [2] at the redline (m_powerRedline's)
  MotorScale m_curve[MOTOR_CURVE_POINTS][5];
};
// A setup: each part's choice in the parts' table (11 bytes, copied as a block)
struct MotorSetup {
  // m_tyres (CobjetMotoHumain::TyreWear: the soft ones grip best new and wear
  // out, the hard ones grip once warm)
  enum { TYRES_SOFT, TYRES_MEDIUM, TYRES_HARD };
  // m_suspension: the menus' SOFT, MEDIUM and HARD (Menu_*.Sdf's
  // SusPensionType), the springs' stiffness and damping raised by each step
  // (CobjetMotoHumain::Springs, SuspensionPitch)
  enum { SUSPENSION_SOFT, SUSPENSION_MEDIUM, SUSPENSION_HARD };

  u8 m_gearbox[6]; // per gear
  u8 m_finalDrive;
  u8 m_wheel;
  u8 m_engine;
  u8 m_tyres;      // 0-2 (the menus' TiresType): grip while new or once warm
                   // (CobjetMotoHumain::TyreWear)
  u8 m_suspension; // SUSPENSION_*: the springs' stiffness and damping raised
                   // (CobjetMotoHumain::Springs)
};
// What ApplySetup builds a motor from (the motor's tail, at 0x174)
struct MotorConfig {
  // m_setups' two (Motor::m_setup)
  enum { SETUP_DEFAULT, SETUP_PLAYER };

  int m_gearCount;        // how many gears the setups have
  int m_unused04;         // never read
  MotorSetup m_setups[2]; // 0x08: the default, and the player's
  MotorParts *m_parts;    // 0x20

  // The gears' ratios, the gear count and the power curve of motor from setup's
  // parts, then its Init (this is motor's m_config: a method of the config, as
  // the code passes it first)
  void ApplySetup(int setup, Motor *motor);
};

// A run's measures (0x3C bytes; Motor::RunStats): the times to two speeds and
// two distances, the time spent between two speeds, and the top speed. Speeds
// are in the units chosen (gGameState.m_settings.m_speedUnits) except the ones
// measured (m/s, 4.12), distances in m, times in ms.
struct MotorStats {
  int m_speed1;     // a speed
  int m_speed1Time; // the time to it
  int m_speed2;
  int m_speed2Time;
  int m_rangeLo, m_rangeHi; // a range of speeds
  int m_rangeTime;          // the time spent in it
  int m_dist1;              // a distance
  int m_dist1Time;          // the time to it
  int m_dist1Speed;         // the speed there
  int m_dist2;
  int m_dist2Time;
  int m_dist2Speed;
  int m_topSpeed;     // the top speed
  int m_topSpeedTime; // when
};
// A bike's motor (0x198 bytes): its power curve, gears, mass and setup.
// Road speeds are m/s in 4.12 (the physics state's positions are in 1/32 of a
// 4.12 metre: units.h's POSITION); an engine speed ("rpm")
// is a fraction of the redline in 4.12, 0x1000 at m_redline. Motor::Init
// derives the constants from the definition, MotorConfig::ApplySetup from the
// setup chosen. Motor is a placeholder name.
struct Motor {
  int m_invCircumference; // ONE * ONE / the wheel's circumference
  int m_speedPerRpm; // the road speed per rpm at a ratio of 1 (from the wheel's
                     // radius)
  int m_rearWheelInertia; // the rear wheel's (4/3 of m_rearRadius squared)
  int m_massInertia; // the mass's at the wheel (m_mass by the radius squared)
  int m_powerLo, m_powerLoSlope; // 0x10: the power below m_peakRpm: a line, lo
                                 // + rpm * slope
  int m_powerHi, m_powerHiSlope; // 0x18: and above it
  // m_flags
  enum {
    // the lean kick (CobjetMotoHumain::Turn) and the turn slowed
    // while leaning
    FLAG_LEAN_KICK = 0x1,
    FLAG_ANALOG_STEER = 0x2, // steered by the stick (CobjetMotoHumain::Steer)
    FLAG_RANDOM_DRIFT = 0x4, // drifts at random times (CobjetMotoHumain::Drift)
    // turns as the dirt bikes do: the side's speed turned with the yaw too
    // (CobjetMotoHumain::VelocityStep), no grip limit (Turn)
    FLAG_DIRT_TURN = 0x8,
    // the steering reverses at once on kind 1 too
    // (CobjetMotoHumain::SteerDigital)
    FLAG_QUICK_REVERSE = 0x10
  };

  int m_flags;         // 0x20: FLAG_*
  s8 m_kind;           // 0x24: its kind (MotoBase::MOTOR_*)
  s8 m_gears;          // 0x25
  short m_idle;        // 0x26: the idle engine speed (the torque's lowest)
  int m_topSpeed;      // 0x28: the top road speed
  int m_power0;        // 0x2C: the power curve's points: at 0 rpm,
  int m_engineInertia; // the engine's (CobjetMotoHumain::EngineSpeedStep), more
                       // through the clutch
  int m_redline;       // the redline, in rpm
  int m_powerRedline;  // at the redline
  int m_peakRpm;       // and at its peak, in rpm (between them, the two lines)
  int m_peakPower;
  int m_driveInertia; // the drive's at the wheel: the wheel's speed changes by
                      // the drive over it; through the clutch, the engine's
  int m_boostPitch;   // added to the acceleration pitching the bike while it
                      // boosts (up to it; CobjetMotoHumain::AccelPitch)
  // 0x4C: CobjetMotoHumain::SimpleDrive's forward force (m_boostForce's while
  // boosting); kind 1 also reads it as the sideways speed past which a turn
  // makes it slide (CobjetMotoHumain::Turn)
  int m_force;
  int m_boostForce; // 0x50: CobjetMotoHumain::SimpleDrive's forward force while
                    // boosting
  int m_horsepower; // the peak power in hp (x 736 for watts)
  int m_tractionMargin; // 0x58: the drive let through over the traction limit
  int m_tractionCut;    // and the share of the rest cut
  u8 m_unused60[2];
  short m_wheelRadius; // the forces at the wheel divide by it
  int m_frontRadius;   // the wheels' radii (their turns from the speed)
  int m_rearRadius;
  // 0x6C: the gears' ratios; 0x84: the road speed to shift up at, per gear
  int m_ratio[MOTOR_PARTS_MAX_GEARS];
  int m_upshift[MOTOR_PARTS_MAX_GEARS];
  int m_gravityG;                          // the gravity in g
  int m_gravity;                           // and in m/s/s (x 9.8)
  int m_frontRestTravel, m_rearRestTravel; // the suspension's travel at rest
  // The suspension: each wheel's travel range, its half (the travel's zero is
  // the wheel at half of it: CobjetMotoHumain::SuspensionTravel), and how far
  // under the range's top the travel stops
  int m_frontTravelRange;
  int m_rearTravelRange;
  int m_frontTravelHalf;
  int m_rearTravelHalf;
  int m_frontTravelMin; // 0xBC: the front wheel's lowest travel (the highest:
                        // m_frontTravelRange - m_frontTravelTopGap)
  int m_frontTravelTopGap;
  int m_rearTravelMin; // the rear's (the highest: m_rearTravelRange -
                       // m_rearTravelTopGap)
  int m_rearTravelTopGap;
  int m_extendRate;   // the travel's speed limits, extending
  int m_compressRate; // and compressing
  // The rider's pose (CobjetMotoHumain::PoseParts): the rear travel its swing
  // arm turns from, the front travel its body moves from, and the arm's turn
  // per travel
  int m_rearPoseTravel;
  int m_frontPoseTravel;
  int m_rearPoseScale;
  int m_frontStiffness, m_rearStiffness; // the springs' stiffness
  int m_frontDamping, m_rearDamping;     // and damping
  int m_pitchInertiaBase; // m_pitchInertia without m_cogHeight's share; never
                          // read
  int m_pitchInertia; // the body's: a rod of m_bodyLength, m_cogOffset off its
                      // axis, and m_cogHeight (Motor::Init)
  int m_bodyLength;
  int m_cogOffset;
  int m_maxSteer; // the handlebar's angle at full lock
  int m_grip; // the grip's factor on the road (CobjetMotoHumain::SurfaceGrip)
  int m_gripFadeSpeed; // the speed it fades to 0 at (0: it doesn't)
  int m_looseGrip;     // and on loose ground (or braking fast, kind 1)
  short m_maxLean;     // the lean at full turn, and its limit
                       // (CobjetMotoHumain::Turn)
  short m_hudTopSpeed; // the HUD's speed scaled to it (when set)
  // CobjetMotoHumain::SteerDigital: the steering rate's gain per 10 ms, its
  // limit, and the lowest rate it centres at (all in 1/256ths)
  int m_steerAccel;
  int m_steerRateMax;
  int m_steerReturn;
  int m_steerScale; // the steering's input scaled by it
  // CobjetMotoHumain::Turn: the turn rate (per s) at the top speed and at a
  // stop, eased by the speed
  short m_turnRateTop;
  short m_turnRateLow;
  // CobjetMotoHumain::Turn: the share of the velocity turned into the heading
  // each frame: between lo and hi by the speed (m_turnGripMid's share of the
  // way at m_turnGripSpeed, when that is set), and while drifting
  int m_turnGripLo;
  int m_turnGripHi;
  short m_turnGripSpeed;
  short m_turnGripMid;
  int m_driftGrip;
  short m_yawDamp;           // the yaw step cut by it (CobjetMotoHumain::Turn)
  short m_pitchLow;          // the engine pitch's low end
  short m_pitchHigh;         // and its high end
  int m_brakeYawLoss;        // the brakes' force lost by turning
  int m_leanSlowScale;       // the lean scaled up by it at low speed
                             // (CobjetMotoHumain::Turn)
  short m_mass;              // the forces divide by it
  short m_cogHeight;         // the mass's height: the pitch's lever
                             // (CobjetMotoHumain::AccelPitch) and its share of
                             // m_pitchInertia
  short m_wheelbase;         // the wheels' distance
  short m_halfWheelbase;     // and its half
  int m_traction;            // the traction limit by the weight (m_mass x 10)
  int m_brakeTop;            // the brakes' force at the top speed
  short m_brakeLow;          // and at a stop
  short m_rollingResistance; // 0x15A: a force against the motion
  int m_halfPi; // pi / 2, truncated (Motor::Init): the pitch is kept within it
  int m_drag;   // the air's: times the speed squared
  u8 m_unused164[4];
  short m_dropLoss; // a big drop to the ground slows the bike by the drop over
                    // it (CobjetMotoHumain::FollowGround)
  int m_usesSetup;  // the setup's tyres and suspension change the physics
  int m_setup; // which of m_config's two setups: 0 the default, 1 the player's
  MotorConfig m_config; // 0x174

  // The derived constants (the curve's lines, inertias, ...), then
  // SetUpshifts
  void Init();
  // The force at the wheel of a torque in a gear (90% of it through the drive)
  int WheelForce(int torque, int gear);
  // The torque at an engine speed: the power curve's over the angular speed
  u32 Torque(int revs);
  // The engine speed of a road speed in a gear (0 when stopped), and back
  int SpeedToRpm(int speed, int gear);
  int RpmToSpeed(int revs, int gear);
  // Each of the MOTOR_PARTS_MAX_GEARS gears' road speed at the redline, 0 for
  // those it doesn't have
  void GearTopSpeeds(int *out);
  // The road speeds to shift up at: the gear's redline, or where the next
  // pulls harder
  void SetUpshifts();
  // The speed after each of count steps of dt ms from a standstill, full
  // throttle and shifting up at m_upshift; returns the last
  int SimAccel(int *speeds, int dt, int count);
  // The run of count speeds dt ms apart measured into stats (the targets in
  // stats set first)
  int RunStats(int *speeds, int dt, int count, MotorStats *stats);
};

#endif
