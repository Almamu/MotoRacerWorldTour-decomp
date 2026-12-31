#include "langimg/bike.h"
#include "common.h"
#include "langimg/anim.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/cockpit.h"
#include "langimg/collision.h"
#include "langimg/controls.h"
#include "langimg/font.h"
#include "langimg/gamestate.h"
#include "langimg/hud.h"
#include "langimg/motobase.h"
#include "langimg/motor.h"
#include "langimg/race.h"
#include "langimg/racepanel.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/trackvis.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <libgte.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The bike file (docs/source_files.md), GCC 2.91.66, -G8, split addresses,
 * -fmove-all-movables -fwritable-strings: from VecPerpY (after the rider's
 * animation's deferred inlines) to MatRotationSV (0x80033D1C), its deferred
 * inline. First the vectors and the motor (the old chunk_08b, chunk_08's tail),
 * whose functions go on across the old 8 KB cut (Motor::Torque, then
 * Motor::SpeedToRpm), then the old chunk_09 to chunk_12, chunk_12b, and
 * chunk_12c to chunk_17's head (docs/matching/issue-9-langimg-chunk08.md,
 * issue-10-langimg-chunk09.md).
 */

/* The vector turned a quarter about y, in the plane. */
Vector3 Vector3::PerpY() const return out {
  int z = vz;

  out.vy = 0;
  out.vx = z;
  out.vz = -vx;
}

void Vector3::TurnSide(int shift, int angle, int angleShift) {
  Vector3 side = PerpY();
  int unit;

  unit = 1 << shift;
  side.ScaleToLength(unit, shift);
  side.MulShift(angle << (shift - angleShift), shift);
  *this += side;
  ScaleToLength(unit, shift);
}

/* Turns v by up to 0.3 radians (as 4.12) about its side and about y, each
 * angle clamped and with its own fraction bits; v renormalized if it turned.
 * The clamped yaw is also kept in the parameter, which the test reads. The
 * bike passes a third angle and its fraction bits (the roll), unused. */
void Vector3::TurnLimited(int shift, int pitch, int pitchShift, int yaw,
                          int yawShift, int roll, int rollShift) {
  int yawLimit = FIXED(0.3);
  int pitchLimit;
  int unturned;
  int clampedYaw, clampedPitch;

  if (yawShift > 12) {
    yawLimit <<= yawShift - 12;
  } else if (yawShift < 12) {
    yawLimit >>= 12 - yawShift;
  }
  pitchLimit = FIXED(0.3);
  if (pitchShift > 12) {
    pitchLimit <<= pitchShift - 12;
  } else if (pitchShift < 12) {
    pitchLimit >>= 12 - pitchShift;
  }
  if (yaw < -yawLimit) {
    clampedYaw = -yawLimit;
  } else if (yaw <= yawLimit) {
    clampedYaw = yaw;
  } else {
    clampedYaw = yawLimit;
  }
  yaw = clampedYaw;
  if (pitch < -pitchLimit) {
    clampedPitch = -pitchLimit;
  } else if (pitch <= pitchLimit) {
    clampedPitch = pitch;
  } else {
    clampedPitch = pitchLimit;
  }
  unturned = 1;
  if (yaw) {
    Vector3 side = PerpY();

    side.ScaleToLength(1 << shift, shift);
    side.MulShift(clampedYaw << (shift - yawShift), shift);
    *this += side;
    unturned = 0;
  }
  if (clampedPitch) {
    Vector3 side = PerpY();
    Vector3 up = side.CrossShiftCall(*this, shift);

    up.ScaleToLength(1 << shift, shift);
    up.MulShift(clampedPitch << (shift - pitchShift), shift);
    *this += up;
    unturned = 0;
  }
  if (!unturned) {
    ScaleToLength(1 << shift, shift);
  }
}

/* The cross product's y, in fixed point with s fraction bits. */
int Vector3::CrossYShift(Vector3 *other, int shift) {
  return MULSHIFT(vz, other->vx, shift) - MULSHIFT(vx, other->vz, shift);
}

/* v's y on the plane through 0 with normal n, 4.12. */
void Vector3::PlaneY(Vector3 n) {
  int y = 0;

  if (n.vy) {
    int dotX = MULSHIFT(vx, n.vx, 12);

    y = dotX + MULSHIFT(vz, n.vz, 12);
    y = -((y << 12) / n.vy);
  }
  vy = y;
}

/* As Vector3::PlaneY, with 26 fraction bits. */
void Vector3::PlaneY26(Vector3 n) {
  int y = 0;

  if (n.vy) {
    int dotX = MULSHIFT(vx, n.vx, 26);

    y = dotX + MULSHIFT(vz, n.vz, 26);
    y = -MathShlDiv(y, 26, n.vy);
  }
  vy = y;
}

/* v scaled to the length len. */
void Vector3::ScaleToLength(int len, int shift) {
  int length = ExactLength();

  if (length) {
    int scale = MathShlDiv(len, shift, length);

    vx = MULSHIFT(vx, scale, shift);
    vy = MULSHIFT(vy, scale, shift);
    vz = MULSHIFT(vz, scale, shift);
  }
}

/* The motor's derived constants, from its definition: two moments
 * (m_pitchInertia and m_pitchInertiaBase, from m_bodyLength and m_cogOffset by
 * m_mass), halves and tenths of a few others, the wheel's circumference and its
 * inverse (from m_wheelRadius), the inertias, the curve's two lines (from
 * m_power0, m_peakPower at m_peakRpm and m_powerRedline at m_redline); then
 * the gears (Motor::SetUpshifts). */
void Motor::Init() {
  int mass = m_mass;
  int massLength = m_bodyLength * mass;
  int massOffset;
  int radius;
  int circumference;

  m_halfPi = FIXED(1.5707963); // pi / 2
  m_pitchInertia = MULSHIFT(massLength, m_bodyLength, 12) / 12;
  m_pitchInertia += MULSHIFT((int)m_cogHeight, (int)m_cogHeight, 12);
  massOffset = mass * m_cogOffset;
  m_pitchInertia += MULSHIFT(massOffset, m_cogOffset, 12);
  m_pitchInertiaBase = MULSHIFT(massLength, m_bodyLength, 12) / 12;
  m_pitchInertiaBase += MULSHIFT(massOffset, m_cogOffset, 12);
  radius = m_wheelRadius;
  circumference = radius * 25734; // 2 pi (in 4.12, rounded down)
  m_halfWheelbase = m_wheelbase / 2;
  m_gravity = m_gravityG * 98 / 10;
  m_frontTravelHalf = m_frontTravelRange / 2;
  m_rearTravelHalf = m_rearTravelRange / 2;
  m_invCircumference = 0x1000000 / (circumference / 4096);
  // pi in 4.12 (0x3243), shifted, over a minute's seconds
  m_speedPerRpm = MULSHIFT(0x3243000, radius, 12) / 60;
  m_rearWheelInertia = m_rearRadius * m_rearRadius / 4096 * 4 / 3;
  m_massInertia = MULSHIFT(mass, radius * radius, 12);
  m_powerLo = m_power0;
  m_powerLoSlope = ((m_peakPower - m_power0) << 12) / m_peakRpm;
  m_powerHiSlope = (m_powerRedline - m_peakPower) << 12;
  m_powerHiSlope /= m_redline - m_peakRpm;
  m_powerHi = m_powerRedline - MULSHIFT(m_powerHiSlope, m_redline, 12);
  SetUpshifts();
}

int Motor::WheelForce(int torque, int gear) {
  return MULSHIFT(
      torque, MULSHIFT(m_ratio[gear], (FIXED(0.9) << 12) / m_wheelRadius, 12),
      24);
}

/* A motor's torque at an engine speed (clamped to the idle): the revs scaled
 * by the redline (rpm), the power curve's low or high segment at it, then
 * divided by the angular speed. The first multiply's 12 is a literal; the
 * other three share shift, set in both arms of the segment's test: reorg then
 * puts one copy in the test's delay slot, where the original loads its second
 * 12 (group D29). The sum is a variable of its own (power, not base += ...:
 * the original's sum is in the product's register) and the divisor is
 * computed before the last multiply's power << 12. */
u32 Motor::Torque(int revs) {
  int scaled, slope, base, power;
  register int scaledCopy asm(
      "$6"); // the copy of scaled in the original's $a2: scaled then takes $a3
  int shift;

  if (revs < m_idle) {
    revs = m_idle;
  }
  {
    // A register of its own: else combine folds the load into the asm as a
    // (mem) operand, and reload loads it into a register the original doesn't
    // use.
    register int redline asm("$8") = m_redline;

    scaled = MULSHIFT(revs, redline, 12);
  }
  scaledCopy = scaled;
  {
    register int peakRpm asm("$2") =
        m_peakRpm; // the original's $v0 (the slt's output)

    if (scaledCopy < peakRpm) {
      shift = 12;
      slope = m_powerLoSlope;
      base = m_powerLo;
    } else {
      shift = 12;
      slope = m_powerHiSlope;
      base = m_powerHi;
    }
  }
  power = base + MULSHIFT(scaledCopy, slope, shift);
  {
    // the rpm in radians per second: 2 pi / 60 (0x1AC in 4.12)
    register u32 angularSpeed asm("$6") =
        MULSHIFT(scaled << 12, 0x1AC, shift); // the original's $a2
    u32 inverse = 0x80000000u / angularSpeed;

    return (u32)MULSHIFT(power << 12, inverse, shift) >> 7;
  }
}

/* The old chunk_09, from Motor::SpeedToRpm: the motor's last functions, then
 * the bike (CobjetMotoHumain; docs/matching/issue-10-langimg-chunk09.md). */

// chunk_15's CobjetMotoHumain::SetFrameTime: the speed and its fractions
static inline void SetFrameMs(CobjetMotoHumain *bike, short ms) {
  bike->m_frameMs = ms;
  bike->m_dt = (bike->m_frameMs << 12) / SECONDS(1);
  bike->m_dt2 = (bike->m_frameMs << 13) / SECONDS(1);
}

inline void CollPos::CopyPosition(CollPos *from) {
  m_face = from->m_face;
  m_lastFace = from->m_lastFace;
  m_pos.Set(from->m_pos);
}

/* The engine speed (of the redline, 4.12) at a road speed in a gear (0 when
 * stopped): the speed becomes the wheel's turns, the engine's, then its rpm's
 * share of the redline. */
int Motor::SpeedToRpm(int speed, int gear) {
  if (speed <= 0) {
    return 0;
  }
  speed = MULSHIFT(speed, m_invCircumference, 12);
  speed = MULSHIFT(speed, m_ratio[gear], 12);
  return speed * 60 / m_redline;
}

int Motor::RpmToSpeed(int revs, int gear) {
  int revsRpm = revs * m_redline;
  int speedPerRev = (m_speedPerRpm << 12) / m_ratio[gear];

  return MULSHIFT(revsRpm, speedPerRev, 23);
}

/* Each of the 6 gears' road speed at the redline, 0 for the gears it doesn't
 * have. */
void Motor::GearTopSpeeds(int *out) {
  int i;

  for (i = 0; i < MotorParts::MAX_GEARS; i++) {
    int speed = 0;

    if (i < m_gears) {
      speed = RpmToSpeed(REVS(1.0), i);
    }
    out[i] = speed;
  }
}

/* The road speeds to shift up at: stepping the speed up, the point where
 * the next gear pulls harder than this one, or where this one reaches the
 * redline (0xFF0 of it at most). The top speed is higher in a mode. */
void Motor::SetUpshifts() {
  int topSpeed, i, speed, prevSpeed, gear;

  if (m_gears < 2 || !m_ratio[0]) {
    return;
  }
  topSpeed = m_topSpeed;
  if (gGameState.m_cheats & (1 << GameState::CHEAT_TURBO)) {
    topSpeed += METRES_PER_SECOND(14);
  }
  for (i = 0; i < MotorParts::MAX_GEARS; i++) {
    m_upshift[i] = topSpeed;
  }
  prevSpeed = 0;
  gear = 0;
  for (speed = 0; speed < topSpeed;
       prevSpeed = speed, speed += METRES_PER_SECOND(0.3)) {
    int revs = SpeedToRpm(speed, gear);
    int found = 0;
    int shiftAt = 0;

    if (revs >= REVS(1.0)) {
      found = 1;
      shiftAt = prevSpeed;
      // just under the redline (0xFF0 of 0x1000)
      if (SpeedToRpm(shiftAt, gear) > 0xFF0) {
        shiftAt = RpmToSpeed(0xFF0, gear);
      }
    } else if (WheelForce(Torque(revs), gear) <
               WheelForce(Torque(SpeedToRpm(speed, gear + 1)), gear + 1)) {
      found = 1;
      shiftAt = prevSpeed;
    }
    if (found) {
      m_upshift[gear] = shiftAt;
      if (++gear >= m_gears - 1) {
        return;
      }
    }
  }
}

/* The run's measures from its speeds (Motor::SimAccel's, every dt ms): when it
 * reached each speed and distance (between two steps, at the acceleration),
 * the time spent in the range, and its top speed. The motor isn't read. */
int Motor::RunStats(int *speeds, int dt, int count, MotorStats *stats) {
  int prevSpeed = 0;
  int time = 0;
  int distance = 0;
  int prevDistance = 0;
  int i;

  stats->m_speed1Time = 0;
  stats->m_speed2Time = 0;
  stats->m_dist1Time = 0;
  stats->m_dist1Speed = 0;
  stats->m_dist2Time = 0;
  stats->m_dist2Speed = 0;
  stats->m_rangeTime = 0;
  stats->m_topSpeedTime = 0;
  stats->m_topSpeed = 0;
  for (i = 0; i < count; i++) {
    int speed = speeds[i];
    int shown, inKmh;

    distance += speed * dt / 1000;
    shown = SpeedInUnits(speed);
    inKmh = gGameState.m_settings.m_speedUnits;
    if (!stats->m_speed1Time && shown >= stats->m_speed1) {
      int rate = (speed - prevSpeed) * 1000 / dt;
      int target;

      stats->m_speed1Time = time;
      if (inKmh) {
        target = KMH(stats->m_speed1);
      } else {
        target = MPH(stats->m_speed1);
      }
      stats->m_speed1Time -= (speed - target) * 1000 / rate;
    }
    if (!stats->m_speed2Time && shown >= stats->m_speed2) {
      int rate = (speed - prevSpeed) * 1000 / dt;
      int target;

      stats->m_speed2Time = time;
      if (inKmh) {
        target = KMH(stats->m_speed2);
      } else {
        target = MPH(stats->m_speed2);
      }
      stats->m_speed2Time -= (speed - target) * 1000 / rate;
    }
    if (shown >= stats->m_rangeLo && shown < stats->m_rangeHi) {
      stats->m_rangeTime += dt;
    }
    if (stats->m_dist1Time <= 0 && distance / 4096 >= stats->m_dist1) {
      int rate = (distance - prevDistance) * 1000 / dt;

      stats->m_dist1Time = time;
      stats->m_dist1Speed = speed;
      stats->m_dist1Time =
          time - (distance - (stats->m_dist1 << 12)) * 1000 / rate;
    }
    if (stats->m_dist2 && stats->m_dist2Time <= 0 &&
        distance / 4096 >= stats->m_dist2) {
      int rate = (distance - prevDistance) * 1000 / dt;

      stats->m_dist2Time = time;
      stats->m_dist2Speed = speed;
      stats->m_dist2Time =
          time - (distance - (stats->m_dist2 << 12)) * 1000 / rate;
    }
    if (stats->m_topSpeed < speed) {
      stats->m_topSpeed = speed;
      stats->m_topSpeedTime = time;
    }
    time += dt;
    prevSpeed = speed;
    prevDistance = distance;
  }
  return 1;
}

/* The speed after each of n steps of dt from a standstill, full throttle
 * and shifting up at the upshift points: the motor's force less the drag
 * (the speed squared) and rolling resistance, over the mass. Returns the
 * last. */
int Motor::SimAccel(int *speeds, int dt, int count) {
  int topSpeed = m_topSpeed;
  int i, gear, rpm, speed;

  if (gGameState.m_cheats & (1 << GameState::CHEAT_TURBO)) {
    topSpeed += METRES_PER_SECOND(14);
  }
  i = 0;
  gear = 0;
  rpm = 0;
  speed = 0;
  for (; i < count; i++) {
    int force = WheelForce(Torque(rpm), gear);
    int resistance = MULSHIFT(MULSHIFT(speed, speed, 12), m_drag, 12) / 4096 +
                     m_rollingResistance;

    speed += ((((force - resistance) * dt) << 12) / SECONDS(1)) / m_mass;
    if (speed > topSpeed) {
      speed = topSpeed;
    }
    rpm = SpeedToRpm(speed, gear);
    if (rpm > REVS(1.0) || speed >= m_upshift[gear]) {
      if (gear >= m_gears - 1) {
        if (rpm > REVS(1.0)) {
          rpm = REVS(1.0);
          speed = RpmToSpeed(REVS(1.0), gear);
        }
      } else {
        gear++;
        rpm = SpeedToRpm(speed, gear);
      }
    }
    speeds[i] = speed;
  }
  return speed;
}

/* The constructor: MotoBase's, the vtable, the members' (the eases, the wheels'
 * collision positions), its fields. */
CobjetMotoHumain::CobjetMotoHumain() {
  m_human = 1;
  m_unused5A = 0;
  m_yaw = 0;
  m_lastState = new MotoState;
  m_state = new MotoState;
  m_nextState = new MotoState;
  m_motor = 0;
  this->StateClear(m_lastState);
  this->StateClear(m_state);
  this->StateClear(m_nextState);
  m_automatic = 1;
  m_spinTime = 0;
  m_topSpeed = KMH(36);
  m_leanStepped = 0;
  m_cheatLean = 0;
  m_leanStepHeld = 0;
  m_sideLook = 0;
  m_shiftHeld = 0;
  m_crouchForced = 0;
  m_time100 = 0;
  m_time400m = 0;
  m_speed400m = 0;
}

/* The bike's top speed (higher with the turbo cheat, higher again on the
 * dragster) and gearing from its motor. */
void CobjetMotoHumain::SetMotor() {
  Motor *motor = m_motor;

  m_topSpeed = motor->m_topSpeed;
  if (gGameState.m_cheats & (1 << GameState::CHEAT_TURBO)) {
    m_topSpeed = motor->m_topSpeed + METRES_PER_SECOND(14);
    if (gRace && gRace->m_race->m_settings->m_discipline ==
                     RaceSettings::DISCIPLINE_DRAGSTER) {
      m_topSpeed = motor->m_topSpeed + METRES_PER_SECOND(30);
    }
  }
  m_motorKind = m_motor->m_kind;
  if (m_motorKind == MOTOR_TRIAL) {
    m_gearTopSpeed = m_topSpeed;
  } else {
    m_gearTopSpeed = m_motor->RpmToSpeed(REVS(1.0), m_motor->m_gears - 1);
  }
  m_gearTopSpeed = m_topSpeed;
  // the weight: the mass by 10 m/s/s
  m_tractionLimit = MULSHIFT(m_motor->m_traction, m_motor->m_mass * 10, 12);
  m_gear = 0;
  m_engineSpeed = m_clutchRevs = m_motor->m_idle;
}

/* The destructor: the vtable, the three states freed, then the members' and
 * MotoBase's. */
CobjetMotoHumain::~CobjetMotoHumain() {
  if (m_lastState) {
    delete m_lastState;
    m_lastState = 0;
  }
  if (m_state) {
    delete m_state;
    m_state = 0;
  }
  if (m_nextState) {
    delete m_nextState;
    m_nextState = 0;
  }
}

/* The matrix as an inline function (its locals recomputed), the angles
 * through int parameters, the transform through an inline taking &w, the
 * copies all loads first, the up vector built in place by PerpY and
 * CrossShiftCall (returned by value), and Matrix::Rotate
 * declared returning its output, as chunk_67 defines it (the last two
 * registers). */
/* The bike's matrix from its three angles (y, then x, then z) and its
 * position: its heading the matrix's z (4.26), its side and up from it. */

// The bike's matrix from its three angles: an inline function's locals, so
// their addresses are computed anew for each call as in the original
static inline void MatrixOfAngles(CobjetMotoHumain *bike) {
  Matrix result, yawPitch, yawMat;
  SVector yawRot;
  Matrix pitchMat;
  SVector pitchRot;
  Matrix rollMat;
  SVector rollRot;

  yawRot.Set(0, bike->m_angles.vy, 0);
  yawMat.RotationNoTrans(&yawRot);
  pitchRot.Set(bike->m_angles.vx, 0, 0);
  pitchMat.RotationNoTrans(&pitchRot);
  yawMat.Mul(&pitchMat, &yawPitch);
  ((Vector3 *)pitchMat.t)->RotateGte((Vector3 *)yawPitch.t);
  *yawPitch.Trans() += *((Vector3 *)yawMat.t);
  rollRot.Set(0, 0, -bike->m_angles.vz);
  rollMat.RotationNoTrans(&rollRot);
  yawPitch.Mul(&rollMat, &result);
  ((Vector3 *)rollMat.t)->RotateGte((Vector3 *)result.t);
  *((Vector3 *)result.t) += *yawPitch.Trans();
  bike->m_mat = result;
}

void CobjetMotoHumain::MatrixFromAngles() {
  MatrixOfAngles(this);
  {
    Vector3 out, axis;

    axis.Set(0, 0, 0x4000000); // 1.0 in 26 fraction bits
    m_mat.Apply(&axis, &out);
    m_heading.Set(out);
    m_forward.Set(m_heading);
    m_moveDir.Set(m_forward);
    axis.SetPerpY(m_forward);
    out.SetNeg(axis);
    axis.SetCrossShiftCall(out, m_forward, 26);
    m_up.Set(axis);
    m_up.SetExactLength(26);
    m_steerHeading.Set(m_heading);
  }
}
/* The matrix copy's source and destination swap registers (26 off) */
/* The bike placed at its position: its motions there (in 1/32), still;
 * its matrix, ends and contact points; its angles as 4.12 radians; its
 * model's matrix. */
void CobjetMotoHumain::Place() {
  int pitch, yaw, lean;

  m_yawOffset = 0;
  m_velocity.Zero();
  m_lastVelocity.Set(m_velocity);
  m_lastKmh = 0;
  m_heat = FIXED(0.2);
  m_lastPos.Set(m_pos);
  m_state->m_pos.Set(m_pos);
  m_state->m_pos <<= 5;
  m_lastState->m_pos.Set(m_state->m_pos);
  MatrixFromAngles();
  TurnReset();
  PlaceWheels(m_state);
  m_lastFrontWheel.Set(m_frontWheel);
  m_lastRearWheel.Set(m_rearWheel);
  m_rearGroundY = m_rearWheel.vy;
  m_frontGroundY = m_frontWheel.vy;
  m_rearPos.Set(m_rearWheel);
  m_frontPos.Set(m_frontWheel);
  m_rearPos >>= 5;
  m_frontPos >>= 5;
  ResetSuspension();
  // the angles' turns (4096ths) by 2 pi (0x6488 in 4.12): radians
  pitch = MULSHIFT((int)m_angles.vx, 0x6488, 12);
  m_pitch = pitch;
  yaw = MULSHIFT((int)m_angles.vy, 0x6488, 12) << 4;
  m_yaw = yaw;
  lean = MULSHIFT((int)m_angles.vz, 0x6488, 12);
  m_lean = lean;
  m_lastLean = lean;
  m_lastYaw = yaw;
  m_lastPitch = pitch;
  m_lastFrontColl.m_face = 0;
  m_lastRearColl.m_face = 0;
  m_matp->Copy(m_mat);
  m_matp->SetTrans(m_pos);
}

// m_lean and m_lastLean cleared before the speed is set (tools/sweep.py swap):
// with them after it, GCC loads the speed's constants early and interleaves the
// stores.
void CobjetMotoHumain::Reset() {
  MotoBase::Reset();
  m_steerEased = 0;
  m_slide = 0;
  m_yaw = 0;
  m_lastYaw = 0;
  m_pitch = 0;
  m_lastPitch = 0;
  m_lean = 0;
  m_lastLean = 0;
  m_torqueBoost = ONE;
  m_gear = 0;
  m_clutchIn = 0;
  m_gearTopSpeed = m_topSpeed;
  if (m_motor) {
    m_engineSpeed = m_clutchRevs = m_motor->m_idle;
  }
  m_clutch = CLUTCH_NEUTRAL;
  m_sinceShift = SECONDS(10);
  m_sinceUpshift = SECONDS(10);
  m_sinceShiftPress = SECONDS(10);
  m_shift = 0;
  m_steerHeld = 0;
  m_brakeThrottle = 0;
  m_throttleTime = 0;
  m_throttle = 0;
  m_lastThrottleHeld = 0;
  m_lastBraking = 0;
  m_lastBoost = 0;
  m_brakeTime = 0;
  m_airTime = 0;
  m_groundTime = 0;
  m_touchdownTime = 0;
  m_inAir = 0;
  m_crouchReleased = 1;
  m_driveShare = ONE;
  m_moveDir.Zero();
  m_step.Zero();
  m_heading.Zero();
  m_forward.Zero();
  m_up.Set(0, 0x4000000, 0); // 1.0 in 26 fraction bits
  m_steerHeading.Zero();
  m_briefOffRoad = 0;
  m_sinceRoad = 0;
  m_airBraked = 0;
  m_yawStep = 0;
  m_drive = 0;
  m_speed = 0;
  m_force.Zero();
  m_drag.Zero();
  m_pitchTorque.Zero();
  m_pitchDamping.Zero();
  m_velocity.Zero();
  m_lastVelocity.Zero();
  SetForwardSpeed(0);
  m_fwdSpeedValid = 0;
  m_groundLoad = 0;
  m_groundNormal.Set(0, ONE, 0);
  m_frontWheel.Zero();
  m_rearWheel.Zero();
  m_lastFrontWheel.Zero();
  m_lastRearWheel.Zero();
  m_placedFrontWheel.Zero();
  m_placedRearWheel.Zero();
  m_rearGroundY = 0;
  m_frontGroundY = 0;
  SetFrameMs(this, 50);
  m_heat = FIXED(0.2);
  m_overheated = 0;
  m_sinceHit = SECONDS(10);
  m_boostButton = 0;
  m_boost = 0;
  m_wheelie = 0;
  m_steerHeading.Zero();
  ((Vector3 *)&m_pitchRate)->Zero();
  m_placed = 1;
  m_crashed = 0;
  m_frontNormal.Set(0, ONE, 0);
  m_rearNormal.Set(0, ONE, 0);
  m_frontOnSurface1 = 0;
  m_lastFrontOnSurface1 = 0;
  m_frontOnSurface4 = 0;
  m_surface4Speed = 0;
  m_sideSlope = 0;
  m_sideSlopeOn = 0;
  m_holdStill = 0;
  m_throttleRamp = 0;
  m_landingLoss = 0;
  m_looseGroundTime = 0;
  TurnReset();
  m_leanExtra = 0;
  m_unused448 = 0;
  m_unused44C = 0;
  m_unused450 = 0;
  m_drifting = 0;
  m_unused458 = 0;
  m_faceHeight = 1;
  m_onSurface6 = 0;
  m_surface6Armed = 0;
  m_surface6Time = 0;
  m_falls[0] = 0;
  m_falls[1] = 0;
  m_falls[2] = 0;
  m_falls[3] = 0;
  m_crouchState = CROUCH_UP;
  m_crouchRate = 0;
  m_lastCrouchRate = 0;
  m_takeoffCrouchRate = 0;
  m_crouch.Reset(ONE);
  m_airPitch = 0;
  m_steerChan.Reset(0);
  m_leanKickEase.Reset(0);
  m_leanState = LEAN_NONE;
  m_lastLeanState = LEAN_NONE;
  m_leanStateFrames = 0;
  m_leanStateTime = 0;
  m_leanDriftRange = 0;
  m_leanKick = 0;
  m_sidewaysTime = 0;
  m_wobbleTime = 0;
  m_wobble.Reset(0);
  m_takeoffPitch = 0;
  m_takeoffSlope = 0;
  m_landingJolt = 0;
  m_landingBoost = 0;
  m_drift.Reset(0);
  m_boostSlideTime = SECONDS(1);
  m_boostSlide = 0;
  m_brakeSlide = 0;
  m_highside = 0;
  m_flatTakeoff = 0;
  m_highsideFrame = 0;
  m_highsideDir.Zero();
  m_wheelspin = 0;
  m_unused4DB = 1;
  m_slipstream = 0;
  m_inSlipstream = 0;
  m_tyreGrip = 0;
  m_tyreTime = 0;
  m_sideLook = 0;
  m_timer100 = 0;
  m_done100 = 0;
  m_timer400m = 0;
  m_distance = 0;
  m_done400m = 0;
  m_lastKmh = 0;
  StateClear(m_lastState);
  StateClear(m_state);
  StateClear(m_nextState);
}

void CobjetMotoHumain::StateClear(MotoState *state) {
  state->m_buttons = 0;
  state->m_pos.Zero();
  state->m_onGround = 1;
  state->m_frontDown = 1;
  state->m_backDown = 1;
  state->m_backTravel = 0;
  state->m_frontTravel = 0;
}

// The wheels' places on the collision surface kept as the frame starts
void CobjetMotoHumain::SaveWheelColl() {
  m_lastFrontColl.CopyPosition(m_frontColl);
  m_lastRearColl.CopyPosition(m_rearColl);
}

// The z column, read into locals first
inline void Matrix::GetColumnZ(Vector3 *out) {
  int x = m[0][2];
  int y = m[1][2];
  int z = m[2][2];

  out->vx = x;
  out->vy = y;
  out->vz = z;
}

/* The bike's angles from its 4.12 radians; its heading from its matrix,
 * or (on the ground, under way, not turning too far) turned towards its
 * yaw; its side and up from the heading. The matrix columns and the angles
 * through inlines taking pointers and ints, abs() for both absolute values,
 * the turn's subtraction through a local constant (subu), and the up vector as
 * -m_forward.PerpY() crossed with m_forward (by value, built in place). */
void CobjetMotoHumain::UpdateAngles() {
  int yawStep, absStep;

  m_angles.vx = (m_pitch << 12) / 0x6488; // 2 pi in 4.12
  m_angles.vy = (((m_yaw >> 4) + m_yawOffset) << 12) / 0x6488;
  m_angles.vz = (m_lean << 12) / 0x6488;
  if (m_motorKind == MOTOR_ROAD && !m_yawOffset) {
    yawStep = m_yaw - m_lastYaw;
    absStep = abs(yawStep);
    if (absStep > 0x3243F) { // pi, in 16.16 as the yaw: wrapped by 2 pi
      if (yawStep > 0) {
        int twoPi = 0x6487E;

        yawStep -= twoPi;
      } else if (yawStep < 0) {
        yawStep += 0x6487E;
      } else {
        goto same;
      }
      absStep = abs(yawStep);
    }
  same:
    if (m_spinTime > 500 || m_offRoad || m_speed < METRES_PER_SECOND(1) ||
        absStep >= 0x3334 || m_wheelie) {
      m_mat.GetColumnZ(&m_heading);
      m_heading <<= 14;
    } else {
      int pitchStep = m_pitch - m_lastPitch;
      int clamped;

      if (pitchStep < -FIXED(0.3)) {
        clamped = -FIXED(0.3);
      } else if (pitchStep <= FIXED(0.3)) {
        clamped = pitchStep;
      } else {
        clamped = FIXED(0.3);
      }
      m_heading.TurnLimited(26, clamped, 12, yawStep, 16, -m_lean + m_lastLean,
                            12);
    }
    m_forward.Set(m_heading);
    if (absStep > 0x200) {
      YawFromHeading();
    }
  } else {
    Matrix mat;
    struct {
      SVector rot;
      Vector3 trans;
    } rotTrans;

    rotTrans.rot.Set(m_angles.vx, m_angles.vy, -m_angles.vz);
    mat.RotationYXZ(&rotTrans.rot);
    rotTrans.trans.Zero();
    mat.SetTrans(rotTrans.trans);
    m_mat.GetColumnZ(&m_heading);
    m_heading <<= 14;
    mat.GetColumnZ(&m_forward);
    m_forward <<= 14;
  }
  // not the dirt bikes (motocross, supercross)
  if ((u8)(m_motorKind - MOTOR_DIRT) >= 2) {
    Vector3 side = -m_forward.PerpY();

    m_up.Set(side.CrossShiftCall(m_forward, 26));
    m_up.SetExactLength(26);
  }
  m_lastPitch = m_pitch;
  m_lastYaw = m_yaw + (m_yawOffset << 4);
  m_lastLean = m_lean;
}

/* The bike's heading on the ground as an angle (2pi = 0x6488 << 4); kept
 * when it has turned by more than 64 since, the difference wrapped. */
void CobjetMotoHumain::YawFromHeading() {
  Vector3 flat = m_heading;
  int yaw, step;
  int piLimit;

  flat.vy = 0;
  flat.SetExactLength(26);
  flat >>= 14;
  yaw = MULSHIFT(ratan2(flat.vx, flat.vz), 0x6488, 12); // by 2 pi
  yaw <<= 4;
  step = (yaw - m_yaw) >> 4;
  piLimit = 0x3243; // pi; in a local: the original compares with it in a
                    // register (slt, not slti)
  if (ABS(step) > piLimit) {
    if (step > 0) {
      step -= 0x6486; // 2 pi, as the original rounds it here
    } else if (step < 0) {
      step += 0x6486;
    }
  }
  if (ABS(step) >= 0x41) {
    m_yaw = yaw;
    m_lastYaw = yaw;
  }
}

/* The bike's frame: with the lean cheat, the lean (m_cheatLean) stepped by
 * the steering once per press, at low speed with the brake, gear down and
 * boost held; for the trial bikes, m_sideLook set to +-60 degrees by the gear
 * buttons once per press; the forces cleared, the frame's steps run,
 * m_steerDir set from the steering. */
void CobjetMotoHumain::FrameStart() {
  int buttons;

  if (!(gGameState.m_cheats & (1 << GameState::CHEAT_LEAN))) {
    m_cheatLean = 0;
  }
  // the brake, gear down and boost held, not the throttle
  if (m_speed < METRES_PER_SECOND(1) &&
      ((buttons = m_state->m_buttons) &
       (MotoState::BUTTON_THROTTLE | MotoState::BUTTON_BRAKE |
        MotoState::BUTTON_GEAR_DOWN | MotoState::BUTTON_BOOST)) ==
          (MotoState::BUTTON_BRAKE | MotoState::BUTTON_GEAR_DOWN |
           MotoState::BUTTON_BOOST)) {
    if (gGameState.m_cheats & (1 << GameState::CHEAT_LEAN)) {
      if (buttons & MotoState::BUTTON_LEFT) {
        if (!m_leanStepHeld) {
          m_leanStepped = 1;
          if (m_cheatLean < 0x249) {
            m_cheatLean += 0x80;
          }
          m_leanStepHeld = 1;
        }
      } else if (buttons & MotoState::BUTTON_RIGHT) {
        if (!m_leanStepHeld) {
          m_leanStepped = 1;
          if (m_cheatLean >= -0x248) {
            m_cheatLean -= 0x80;
          }
          m_leanStepHeld = 1;
        }
      } else {
        m_leanStepHeld = 0;
      }
      {
        int clamped;
        int lean = m_cheatLean;

        if (lean < -0x2C9) {
          clamped = -0x2C9;
        } else if (lean <= 0x2C9) {
          clamped = lean;
        } else {
          clamped = 0x2C9;
        }
        m_cheatLean = clamped;
      }
    }
  } else {
    m_leanStepHeld = 0;
    if (m_motorKind == MOTOR_TRIAL) {
      int held = m_state->m_buttons;

      if (held & MotoState::BUTTON_GEAR_DOWN) {
        if (!m_shiftHeld) {
          if (m_sideLook < 0) {
            m_sideLook = 0;
          } else if (m_sideLook == 0) {
            m_sideLook = DEGREES(60);
          }
        }
        m_shiftHeld = 1;
      } else if (held & MotoState::BUTTON_GEAR_UP) {
        if (!m_shiftHeld) {
          if (m_sideLook > 0) {
            m_sideLook = 0;
          } else if (m_sideLook == 0) {
            m_sideLook = -DEGREES(60);
          }
        }
        m_shiftHeld = 1;
      } else {
        m_shiftHeld = 0;
      }
    }
  }
  m_force.Zero();
  m_drag.Zero();
  m_pitchTorque.Zero();
  m_pitchDamping.Zero();
  ControlsStep();
  UpdateAngles();
  TyreWear();
  {
    u8 lastFlag = m_unusedFlag;

    m_landed = 0;
    m_wallHitVolume = 0;
    m_bumpVolume = 0;
    m_landVolume = 0;
    m_unusedFlag = 0;
    m_lastUnusedFlag = lastFlag;
  }
  {
    int steering = m_state->m_buttons;

    m_steerDir = 0;
    m_steerHeld = 0;
    if (steering & (MotoState::BUTTON_LEFT | MotoState::BUTTON_RIGHT)) {
      m_steerHeld = 1;
      if (steering & MotoState::BUTTON_LEFT) {
        m_steerDir = -1;
      } else if (steering & MotoState::BUTTON_RIGHT) {
        m_steerDir = 1;
      }
    }
  }
  SaveWheelColl();
}

/* The frame's end: the motions shifted along, the oldest cleared for the
 * next frame and started from the last. */
void CobjetMotoHumain::FrameEnd() {
  MotoState *oldest;

  if (m_nextState->m_pos.vy < -0x20000) {
    m_nextState->m_pos.vy = -0x20000;
  }
  oldest = m_lastState;
  m_lastState = m_state;
  m_state = m_nextState;
  m_nextState = oldest;
  StateClear(oldest);
  m_nextState->m_pos.Set(m_state->m_pos);
  m_nextState->m_frontTravel = m_state->m_frontTravel;
  m_nextState->m_backTravel = m_state->m_backTravel;
  m_placedFrontWheel.Set(m_frontWheel);
  m_placedRearWheel.Set(m_rearWheel);
  UpdateObject();
}

void CobjetMotoHumain::Gravity() {
  int weight;

  if (m_state->m_onGround) {
    int twiceG = -196; /* 2 g in 10ths: a mult by a register, not shifts */

    m_force.vy += m_motor->m_mass * twiceG / 10;
    return;
  }
  weight = -m_motor->m_gravity * m_motor->m_mass / 4096;
  if (m_motorKind != MOTOR_ROAD) {
    int discipline = gRace->m_race->m_settings->m_discipline;

    /* two tests, not one range test */
    if (discipline != RaceSettings::DISCIPLINE_FREESTYLE) {
      if (discipline != RaceSettings::DISCIPLINE_TRIAL) {
        if (m_flatTakeoff) {
          weight = weight * 80 / 100;
        } else {
          weight = weight * 112 / 100;
        }
      }
    }
  }
  m_force.vy += weight;
}

/* The old chunk_10 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-11-langimg-chunk10.md). */

/* Copies a vector, read first */

/* The bike on the ground (chunk_38's contacts): the normals and points of the
 * front and back contacts (each there if front/back), and the bounce. With
 * both, the one nearer the wheel's place in time is kept (returns 1). The
 * speed along the normal is taken off the velocity (and the rider is thrown
 * off, RaceEntry::CRASH_THROWN, on a hard hit: bounce 0.8), the speed clamped
 * (to 2 m/s and the top speed, less on a long jump), the wheels' points pushed
 * out of the ground, their middle into the next state's position, the turn
 * stepped (CobjetMotoHumain::ImpactSpin), and m_wallHitVolume the hit's
 * strength. */
int CobjetMotoHumain::HitWall(int front, int back, Vector3 frontNormal,
                              Vector3 backNormal, Vector3 frontPoint,
                              Vector3 backPoint, int bounce) {
  Vector3 normal;
  Vector3 moveDir;
  Vector3 newVelocity;
  Vector3 normalPart;
  Vector3 rearTravel;
  Vector3 offset;
  Vector3 scaled;
  Vector3 sum;
  Vector3 gap;
  int both = 0;
  u32 behind;
  Vector3 *heading;
  Vector3 *velocity;
  int speed;
  int normalSpeed;
  int push;
  int newSpeed;
  int oldSpeed;

  frontNormal >>= 14;
  backNormal >>= 14;
  heading = &m_heading;
  velocity = &m_velocity;
  behind = (u32)heading->Dot(*velocity, 26) >> 31;
  speed = m_speed;
  if (speed && front && back) {
    int frontTime;

    moveDir.Set(m_lastFrontWheel);
    newVelocity.Set(frontPoint);
    moveDir >>= 5;
    // built in d by hand: SetDiff's reference copies would keep &v out of the
    // register it shares with the second difference
    new (&normalPart) Vector3(newVelocity - moveDir);
    frontTime = MathShlDiv(normalPart.Length(), 12, speed);
    moveDir.Set(m_lastRearWheel);
    newVelocity.Set(backPoint);
    moveDir >>= 5;
    rearTravel.SetDiff(newVelocity, moveDir);
    normalPart.Set(rearTravel);
    if (MathShlDiv(normalPart.Length(), 12, speed) < frontTime) {
      front = 0;
    } else {
      back = 0;
    }
    both = 1;
  }
  if (front) {
    normal.Set(frontNormal);
  } else if (back) {
    normal.Set(backNormal);
  }
  moveDir = m_moveDir;
  moveDir >>= 14;
  normalSpeed = moveDir.Dot(normal, 12);
  if ((u32)m_sinceCrash > SECONDS(2)) {
    if (m_motorKind != MOTOR_ROAD) {
      int headOn = heading->Dot(normal, 26) < -FIXED(0.8);

      if (m_wheelie || (headOn && m_topSpeed / 2 < speed)) {
        goto fall;
      }
      if (m_motorKind == MOTOR_DIRT && m_state->m_onGround &&
          -velocity->Dot(normal, 17) > m_topSpeed / 3) {
        m_entry->m_crashAsk = RaceEntry::CRASH_FRONT_WHEEL;
      }
    } else if (m_wheelie ||
               (normalSpeed < -FIXED(0.6) && m_topSpeed / 3 < speed) ||
               m_topSpeed * 8 / 10 < m_speed) {
    fall:
      bounce = FIXED(0.8);
      m_entry->m_crashAsk = RaceEntry::CRASH_THROWN;
    }
  }
  {
    int curSpeed = m_speed;
    int share, bounceSpeed, minBounce;

    if (!m_state->m_onGround) {
      bounce = FIXED(0.1);
    } else if (m_motorKind == MOTOR_SUPERCROSS) {
      bounce = FIXED(0.02);
    }
    if (normalSpeed > 0) {
      normalSpeed = 0;
    }
    share = bounce * normalSpeed / 4096;
    bounceSpeed = share * curSpeed / 4096;
    minBounce = METRES_PER_SECOND(2);
    if (m_motorKind == MOTOR_ROAD) {
      minBounce = METRES_PER_SECOND(0.5);
    }
    if (curSpeed && -minBounce < bounceSpeed) {
      share = (-minBounce << 12) / curSpeed;
    }
    normalPart = normal;
    normalPart.MulFix(share + normalSpeed);
  }
  if (ForwardSpeed(0) < 0) {
    offset.SetDiff(moveDir, normalPart);
    newVelocity.Set(offset);
    newVelocity.MulFix(m_speed);
  } else if (normalSpeed < -FIXED(0.995)) { // straight into it
    Vector3 *out = &offset;

    scaled.SetMul(-m_speed, moveDir);
    out->SetDiv(scaled, ONE);
    newVelocity.Set(offset);
    newVelocity /= 3;
  } else {
    offset.SetDiff(moveDir, normalPart);
    newVelocity.Set(offset);
    if (newVelocity.Length() > ONE) {
      newVelocity.SetLength(12);
    }
    newVelocity.MulFix(m_speed);
  }
  newSpeed = newVelocity.Length();
  oldSpeed = newSpeed;
  if (m_state->m_onGround) {
    int slowLimit;

    if (m_motorKind == MOTOR_ROAD) {
      slowLimit = METRES_PER_SECOND(17);
    } else if (m_motorKind == MOTOR_DIRT) {
      slowLimit = METRES_PER_SECOND(10);
    } else {
      slowLimit = METRES_PER_SECOND(4);
    }
    if (newSpeed > slowLimit && (u32)m_sinceHit > SECONDS(1)) {
      if (m_motorKind == MOTOR_DIRT) {
        newSpeed = newSpeed / 3;
      } else {
        newSpeed = newSpeed * 2 / 3;
      }
      if (newSpeed < slowLimit) {
        newSpeed = slowLimit;
      }
    }
  }
  if (newSpeed < METRES_PER_SECOND(2)) {
    newSpeed = METRES_PER_SECOND(2);
  } else if (newSpeed > m_topSpeed) {
    newSpeed = m_topSpeed;
  }
  if (oldSpeed != newSpeed) {
    newVelocity.SetLength(12);
    newVelocity.MulFix(newSpeed);
  }
  m_speed = newSpeed;
  m_velocity.Set(newVelocity);
  *velocity <<= 5;
  push = 0;
  if (front) {
    offset.Set(m_lastFrontWheel);
    sum.Set(frontPoint);
  } else if (back) {
    offset.Set(m_lastRearWheel);
    sum.Set(backPoint);
  }
  offset >>= 5;
  if (speed) {
    gap.SetDiff(sum, offset);
    push = m_dt - MathShlDiv(gap.Length(), 12, speed);
  }
  if (front) {
    m_frontWheel.Set(frontPoint);
    m_frontWheel <<= 5;
  } else if (back) {
    m_rearWheel.Set(backPoint);
    m_rearWheel <<= 5;
  }
  offset = m_heading;
  offset >>= 9;
  offset.MulFix(m_motor->m_wheelbase);
  if (push <= 0) {
    if (front) {
      scaled.SetDiff(m_frontWheel, offset);
      m_rearWheel.Set(scaled);
      sum.SetSum(m_frontWheel, m_rearWheel);
      scaled.SetDiv(sum, 2);
      m_nextState->m_pos.Set(scaled);
    } else if (back) {
      scaled.SetSum(m_rearWheel, offset);
      m_frontWheel.Set(scaled);
      sum.SetSum(m_frontWheel, m_rearWheel);
      scaled.SetDiv(sum, 2);
      m_nextState->m_pos.Set(scaled);
    }
  } else {
    scaled.Set(newVelocity);
    scaled <<= 5;
    scaled.MulFix(push);
    if (front) {
      m_frontWheel += scaled;
      sum.SetDiff(m_frontWheel, offset);
      m_rearWheel.Set(sum);
      Vector3 wheelSum = m_frontWheel + m_rearWheel;
      sum.SetDiv(wheelSum, 2);
      m_nextState->m_pos.Set(sum);
    } else if (back) {
      m_rearWheel += scaled;
      sum.SetSum(m_rearWheel, offset);
      m_frontWheel.Set(sum);
      gap.SetSum(m_frontWheel, m_rearWheel);
      sum.SetDiv(gap, 2);
      m_nextState->m_pos.Set(sum);
    }
  }
  if (m_yawOffset) {
    m_unused404 = 0;
    m_yaw += m_yawOffset * 16;
    m_yawOffset = 0;
  }
  ImpactSpin(&normal, (front && !behind) || (back && behind));
  m_sinceHit = 0;
  PlaceWheels(m_nextState);
  m_placedFrontWheel.Set(m_frontWheel);
  m_placedRearWheel.Set(m_rearWheel);
  m_landed = 1;
  {
    // full (255) at 10 m/s into the wall
    int volume =
        MULSHIFT(normalSpeed, speed, 12) * -255 / METRES_PER_SECOND(10);

    if (volume > 255) {
      volume = 255;
    }
    m_wallHitVolume = volume;
  }
  return both;
}

/* After an impact (CobjetMotoHumain::HitWall,
 * CobjetMotoHumain::SetHitVelocity): the steering's direction reset to the
 * heading, and with a spin, its side (towards dir, the wall's normal, or across
 * the velocity) and size (at least 400) in m_spin, spent over 1000 ms
 * (CobjetMotoHumain::SpinStep); the drive wheel's speed and the engine's taken
 * again from the new velocity. */
void CobjetMotoHumain::ImpactSpin(Vector3 *dir, int turn) {
  Vector3 side;

  if (m_motorKind == MOTOR_DIRT) {
    side = m_velocity;
    side.SetLength(26);
    m_moveDir.Copy(side);
  }
  if (m_motorKind != MOTOR_ROAD || !dir) {
    m_turnDir.Set(m_heading);
    m_turnDir.vy = 0;
    m_turnDir.SetExactLength(26);
    m_steerRate = 0;
    m_moveScale = ONE;
  }
  m_steer = 0;
  if (turn) {
    int spin;

    if (dir) {
      side.Copy(*dir);
    } else {
      side.vy = 0;
      side.vx = -m_velocity.vz;
      side.vz = m_velocity.vx;
      side.SetExactLength(12);
    }
    spin = m_heading.Dot(side, 26);
    if (ABS(spin) < 400) {
      if (spin > 0) {
        spin = 400;
      } else {
        spin = -400;
      }
    }
    if (dir && m_heading.CrossYShift(&m_velocity, 26) > 0) {
      spin = -spin;
    }
    if (ABS(m_spin) < ABS(spin)) {
      m_spin = spin;
    }
    m_spinTime = SECONDS(1);
  }
  m_fwdSpeedValid = 0;
  m_wheelSpeed = ForwardSpeed(0);
  m_driveShare = ONE;
  if (m_clutchIn == ONE) {
    MatchEngineSpeed();
  }
}

/* Steps m_sinceHit and m_spinTime and spends the spin left in m_spin (by
 * 2 × m_dt per frame) into m_yaw and m_yawStep. spinTime and spin are
 * unsigned: the original reads the fields again with lhu for them. */
void CobjetMotoHumain::SpinStep() {
  int turn = 0;
  unsigned short spinTime = m_spinTime;

  m_sinceHit += m_frameMs;
  if (m_spinTime > 0) {
    unsigned short spin = m_spin;

    if (m_spin) {
      int rate = (m_dt << 13) / 4096;

      if (m_spin > 0) {
        if (rate < m_spin) {
          turn = rate << 4;
          m_spin = spin - rate;
          m_yaw += turn;
        } else {
          turn = m_spin << 4;
          m_spin = 0;
          m_yaw += turn;
        }
      } else if (m_spin < 0) {
        rate = -rate;
        if (m_spin < rate) {
          turn = rate << 4;
          m_spin = spin - rate;
          m_yaw += turn;
        } else {
          turn = m_spin << 4;
          m_spin = 0;
          m_yaw += turn;
        }
      }
    }
    if ((short)spinTime > 0) {
      m_spinTime = spinTime - m_frameMs;
      if (m_spinTime <= 0) {
        m_spinTime = 0;
      }
    }
  }
  m_yawStep += turn;
}

/* The bike crashes (chunk_38, when its entry's m_crashAsk is set): its entry's
 * m_crashStart starts the fall (chunk_38), with the angles if given. */
void CobjetMotoHumain::Crash(SVector *angles) {
  m_entry->m_crashStart = 1;
  m_crashed = 1;
  m_wheelie = 0;
  m_entry->m_crashAngles.Zero();
  if (angles) {
    m_entry->m_crashAngles = *angles;
  }
  m_sinceCrash = 0;
  m_slipstream = 0;
}

/* Each frame of its fall (chunk_35, while its entry's m_crashing is set): the
 * engine cools, m_revsShown and m_revs ease down to m_idleRevs, m_hudSpeed to
 * 0. */
void CobjetMotoHumain::CrashedStep() {
  int speed, shown;

  if (m_heat > FIXED(0.2)) {
    m_heat -= 0x20;
    if (m_heat < FIXED(0.2)) {
      m_heat = FIXED(0.2);
    }
  }
  if (m_revsShown > m_idleRevs) {
    m_revsShown -= 0x80;
    if (m_revsShown < m_idleRevs) {
      m_revsShown = m_idleRevs;
    }
  }
  if (m_revs > m_idleRevs) {
    m_revs -= 0x80;
    if (m_revs < m_idleRevs) {
      m_revs = m_idleRevs;
    }
  }
  shown = m_hudSpeed;
  speed = shown - shown / 16;
  m_hudSpeed = speed;
  if (speed > 0) {
    speed -= METRES_PER_SECOND(0.25);
    m_hudSpeed = speed;
    if (speed < 0) {
      m_hudSpeed = 0;
    }
  } else if (speed < 0) {
    speed += METRES_PER_SECOND(0.25);
    m_hudSpeed = speed;
    if (speed > 0) {
      m_hudSpeed = 0;
    }
  }
  m_slipstream = 0;
}

/* The bike put back on the track after a fall (chunk_38): placed, at the
 * engine's idle, in neutral, still. */
void CobjetMotoHumain::PutBack() {
  m_sinceCrash = 0;
  Place();
  UpdateSpeed();
  m_engineSpeed = m_motor->m_idle;
  m_gear = 0;
  m_clutch = CLUTCH_NEUTRAL;
  m_spinTime = 0;
  m_spin = 0;
  m_placed = 1;
  m_crashed = 0;
  m_forwardSpeed = 0;
  m_accel = 0;
  MotoBase::ResetDrive(this);
  m_holdStill = 1;
  m_drive = 0;
  m_torqueBoost = ONE;
  m_brakeSlide = 0;
  m_boostSlide = 0;
  m_highside = 0;
  m_falls[0] = 0;
  m_falls[1] = 0;
  m_falls[2] = 0;
  m_falls[3] = 0;
  m_entry->m_penaltyOn = 1;
}

/* The bike's two ends: its position less and plus its heading, scaled to
 * the motor's length. */
void CobjetMotoHumain::PlaceWheels(MotoState *state) {
  Vector3 half;

  half = m_heading;
  half >>= 9;
  half.MulFix(m_motor->m_halfWheelbase);
  Vector3 wheel = state->m_pos - half;
  m_rearWheel.Copy(wheel);
  wheel.SetSum(state->m_pos, half);
  m_frontWheel.Copy(wheel);
}

int CobjetMotoHumain::DriveForce() {
  return m_motor->WheelForce(EngineTorque(m_engineSpeed), m_gear);
}

/* The clamp (docs/matching/issue-11-langimg-chunk10.md): its outer test
 * on speedShare and its inner one on a copy (speedCopy), so all three arms go
 * into one temporary and the kept value isn't stored before the test (GCC's
 * "A op B ? A : C" shortcut); the minimum taken into speedShare itself keeps
 * the temporary's copy back into it, which GCSE propagates away when the
 * minimum goes into a variable of its own (one instruction short); the
 * square read from the field twice. */
/* The motor's torque at an engine speed, scaled: by the boost (m_torqueBoost,
 * 4.12; above 1 it eases off towards 1 with the speed), by 1.2 for the dirt
 * and trial bikes on the ground when m_crouchRate is negative, by 1.05 unless
 * m_automatic, by the throttle (squared for the road bikes), by 1/8 when
 * m_overheated, and with the turbo cheat by the engine speed (four times it,
 * 3 from 0.75 of the range up). */
int CobjetMotoHumain::EngineTorque(int revs) {
  int torque = m_motor->Torque(revs);
  int boost = m_torqueBoost;

  if (boost != ONE) {
    int factor;

    if (boost > ONE) {
      int speedShare = m_speed / (m_topSpeed / 4096);
      int speedCopy = speedShare;

      speedShare = speedShare < 0 ? 0 : speedCopy <= ONE ? speedShare : ONE;
      speedShare = speedShare < revs ? speedShare : revs;

      factor = MULSHIFT(boost - ONE, ONE - speedShare, 12) + ONE;
    } else {
      factor = boost;
    }
    torque = MULSHIFT(torque, factor, 12);
  }
  if (m_motorKind != MOTOR_ROAD && m_state->m_onGround && m_crouchRate < 0) {
    torque = torque * 120 / 100;
  }
  if (!m_automatic) {
    torque = torque * 105 / 100;
  }
  if (m_throttle < ONE) {
    int throttle;

    if (m_motorKind == MOTOR_ROAD) {
      throttle = m_throttle * m_throttle / 4096;
    } else {
      throttle = m_throttle;
    }
    torque = MULSHIFT(torque, throttle, 12);
  }
  if (m_overheated) {
    torque /= 8;
  }
  if (gGameState.m_cheats & (1 << GameState::CHEAT_TURBO)) {
    torque = MULSHIFT(torque, revs < REVS(0.75) ? revs * 4 : 3 * ONE, 12);
  }
  return torque;
}

int CobjetMotoHumain::EngineSpeedAt(int speed) {
  return m_motor->SpeedToRpm(speed, m_gear);
}

int CobjetMotoHumain::WheelSpeedAt(int revs) {
  return m_motor->RpmToSpeed(revs, m_gear);
}

/* The engagement's unsigned copy is taken in the first test ((clutchIn =
 * m_clutchIn, ...)), which gives the original's two loads in their registers;
 * the first clamp is int compared as shorts, cross-jumped into the last as in
 * the original. */
/* The clutch's engagement (m_clutchIn, 4.12): rising towards the engine's
 * speed, held at 0.2 on the ground at a standstill, or set from the
 * engine speed's ratio to m_clutchRevs when shifting; clamped to 0 to 1. */
void CobjetMotoHumain::ClutchStep() {
  int wheelRevs = EngineSpeedAt(m_wheelSpeed);
  u16 clutchIn;

  if (m_driveShare != ONE && (clutchIn = m_clutchIn, m_clutchIn < ONE)) {
    if (m_engineSpeed < wheelRevs) {
      int clutch = clutchIn + m_dt * 5;

      m_clutchIn = clutch;
      if ((short)clutch >= 0) {
        if ((short)clutch > ONE) {
          clutch = ONE;
        }
      } else {
        clutch = 0;
      }
      m_clutchIn = clutch;
      return;
    }
    if (m_throttleHeld && m_clutchIn < FIXED(0.2)) {
      m_clutchIn = clutchIn + m_dt;
      if (m_clutchIn > FIXED(0.2)) {
        m_clutchIn = FIXED(0.2);
      }
    }
    return;
  }
  if (m_clutch == CLUTCH_NEUTRAL ||
      (!m_throttleHeld &&
       (m_engineSpeed <= m_motor->m_idle || wheelRevs < m_motor->m_idle))) {
    m_clutchIn = 0;
  } else if (wheelRevs < m_clutchRevs) {
    m_clutchIn = (wheelRevs << 12) / m_clutchRevs;
    if (m_throttleHeld && m_clutchIn < ONE / 2) {
      m_clutchIn = ONE / 2;
    }
  } else {
    m_clutchIn = ONE;
    m_clutchRevs = m_motor->m_idle;
  }

  {
    u16 clutch = m_clutchIn;

    if (m_clutchIn >= 0) {
      if (m_clutchIn > ONE) {
        clutch = ONE;
      }
    } else {
      clutch = 0;
    }
    m_clutchIn = clutch;
  }
}

/* The address motor + 0x6C is its own instruction (not folded into the load)
 * only when taken in the test, after m_driveShare's (ratios = motor->m_ratio,
 * clutch > 0). */
/* The engine speed's step: the torque (CobjetMotoHumain::EngineTorque) over the
 * engine's inertia (more through the clutch and the gear), less a drag when
 * free in the air, by the clutch's slip (m_clutchRevs); capped on the ground
 * while the wheel turns slower, then added to m_engineSpeed by at most the
 * full scale a frame, caught up with the wheel's when engaged, and kept in the
 * motor's range. The inertia's variable then holds the step. */
void CobjetMotoHumain::EngineSpeedStep() {
  Motor *motor = m_motor;
  int clutch = m_clutchIn;
  int inertia = motor->m_engineInertia;
  int *ratios;
  short minRevs;
  short maxRevs;
  int accel;
  int wheelRevs;
  int step;

  if (clutch > 0) {
    inertia += MULSHIFT(
        MULSHIFT(motor->m_driveInertia,
                 (motor->m_rearWheelInertia << 12) / motor->m_ratio[m_gear],
                 12),
        clutch, 12);
  }
  if (m_state->m_backDown && m_driveShare > 0 &&
      (ratios = motor->m_ratio, clutch > 0)) {
    int ratio;

    /* the byte offset in step, which lives on to the clamp below: a pseudo
     * for global alloc, so ratios gets $v0 and the offset $v1 as the
     * original */
    step = m_gear << 2;
    ratio = *(int *)((u8 *)ratios + step);
    int massInertia;
    int massShare;

    ratio = MULSHIFT(ratio, ratio, 12);
    massInertia = (motor->m_massInertia << 12) / ratio;
    massShare = MULSHIFT(clutch * m_driveShare / 4096, massInertia, 12);
    inertia += massShare;
  }
  minRevs = motor->m_idle;
  maxRevs = REVS(1.0);
  accel = EngineTorque(m_engineSpeed) / inertia;
  if (!m_brakeThrottle && !m_throttleHeld) {
    int drag = m_engineSpeed * m_engineSpeed / 4096 + 0x100;

    accel -= drag;
  }
  inertia = accel * m_dt;
  wheelRevs = EngineSpeedAt(ForwardSpeed(0));
  if (m_throttleHeld && wheelRevs < m_clutchRevs &&
      m_motor->m_idle < m_clutchRevs) {
    int perSecond = MULSHIFT(inertia, 0x1000000 / m_dt, 12);

    if (m_clutchIn < ONE) {
      if (perSecond > FIXED(60)) {
        inertia = m_dt * 60;
      }
    } else if (m_driveShare < ONE) {
      if (perSecond > FIXED(10)) {
        inertia = m_dt * 10;
      }
    }
  }
  // radians per second to rpm: 60 / 2 pi, in 8.24
  inertia = MULSHIFT(inertia, 0x98C9EB0 / m_motor->m_redline, 12);
  inertia /= 4096;
  if (inertia < -REVS(1.0)) {
    step = -REVS(1.0);
  } else if (inertia <= REVS(1.0)) {
    step = inertia;
  } else {
    step = REVS(1.0);
  }
  m_engineSpeed += step;
  if (m_engineSpeed + 0x7A < wheelRevs && m_clutchIn == ONE &&
      m_driveShare < ONE) {
    m_engineSpeed = wheelRevs;
  }
  {
    u16 revs = m_engineSpeed;

    m_engineSpeed = m_engineSpeed < minRevs   ? minRevs
                    : maxRevs < m_engineSpeed ? maxRevs
                                              : revs;
  }
}

/* The wheel's speed: the forward speed, clamped to the top speed. */
static inline void ClampWheelSpeed(CobjetMotoHumain *bike) {
  int speed = bike->ForwardSpeed(0);
  int top = bike->m_topSpeed;
  int clamped;

  bike->m_wheelSpeed = speed;
  if (speed < -top) {
    clamped = -top;
  } else if (speed <= top) {
    clamped = speed;
  } else {
    clamped = top;
  }
  bike->m_wheelSpeed = clamped;
}

/* The clutch's states: CLUTCH_ENGAGING (in: the wheel's speed again, when it
 * is full: m_clutchIn), CLUTCH_SHIFT_UP and CLUTCH_SHIFT_DOWN (the gear change
 * done: the shift added to the gear), CLUTCH_NEUTRAL (the shift dropped). The
 * steering is an inline called from both branches: the original has the call's
 * arguments set in each, merged from the jal on. */
void CobjetMotoHumain::GearboxStep() {
  int state = m_clutch;
  int clutchIn;

  if (state == CLUTCH_ENGAGING) {
    m_clutch = CLUTCH_IN;
    clutchIn = m_clutchIn;
    if (clutchIn != ONE) {
      return;
    }
    if (m_driveShare >= ONE) {
      goto done;
    }
    m_driveShare = clutchIn;
    ClampWheelSpeed(this);
  } else if (state == CLUTCH_SHIFT_UP || state == CLUTCH_SHIFT_DOWN) {
    m_gear += m_shift;
    m_shift = 0;
    m_clutch = CLUTCH_ENGAGING;
    m_sinceShift = 0;
    m_clutchIn = ONE;
    m_driveShare = ONE;
    ClampWheelSpeed(this);
  } else {
    goto other;
  }
done:
  MatchEngineSpeed();
  return;
other:
  if (state == CLUTCH_NEUTRAL && m_shift) {
    m_shift = 0;
  }
}

/* Up a gear, if there's one. */
int CobjetMotoHumain::ShiftUp() {
  if (m_gear + m_shift < m_motor->m_gears - 1) {
    if (m_clutch != CLUTCH_SHIFT_UP && m_clutch != CLUTCH_SHIFT_DOWN) {
      m_clutch = CLUTCH_SHIFT_UP;
      m_sinceShift = 0;
      m_sinceUpshift = 0;
    }
    m_shift++;
    return 1;
  }
  return 0;
}

/* Down a gear, unless that would over-rev the engine; into neutral from
 * first. */
int CobjetMotoHumain::ShiftDown() {
  int target = m_gear + m_shift;

  if (target > 0) {
    if (!m_automatic) {
      int lower = target - 1;

      if (m_motor->SpeedToRpm(ForwardSpeed(0), lower) >= REVS(1.0)) {
        return 0;
      }
    }
    if (m_clutch != CLUTCH_SHIFT_UP && m_clutch != CLUTCH_SHIFT_DOWN) {
      m_clutch = CLUTCH_SHIFT_DOWN;
      m_sinceShift = 0;
    }
    m_shift--;
    return 1;
  }
  if (m_gear == 0) {
    m_clutch = CLUTCH_NEUTRAL;
    m_sinceShift = 0;
    return 1;
  }
  return 0;
}

int CobjetMotoHumain::InNeutral() { return m_clutch == CLUTCH_NEUTRAL; }

void CobjetMotoHumain::EngageClutch() {
  m_clutch = CLUTCH_ENGAGING;
  m_sinceShift = 0;
}

/* The engine speed from the speed asked for, clamped to the motor's range;
 * m_clutchRevs follows it down. */
void CobjetMotoHumain::MatchEngineSpeed() {
  m_engineSpeed = EngineSpeedAt(m_wheelSpeed);
  if (m_engineSpeed < m_motor->m_idle) {
    m_engineSpeed = m_motor->m_idle;
  }
  if (m_engineSpeed > REVS(1.0)) {
    m_engineSpeed = REVS(1.0);
  }
  if (m_clutchRevs > m_engineSpeed) {
    m_clutchRevs = m_engineSpeed;
  }
}

/* The value clamped to -limit to limit */
static inline int ClampAbs(int value, int limit) {
  int clamped;

  if (value < -limit) {
    clamped = -limit;
  } else if (value <= limit) {
    clamped = value;
  } else {
    clamped = limit;
  }
  return clamped;
}

/* The drive (m_drive) cut by the clutch slipping (more over half its revs, a
 * wheelspin past 3/4 of them in the throttle's first 3 s; not on the
 * supercross bikes), eased over the traction limit (m_tractionLimit, unless
 * the turbo cheat) and held under it; when it dropped, the ratio kept (4.12,
 * in *ratio) and the
 * engine speed asked for (m_wheelSpeed) raised by what was cut, else set from
 * the wheel (CobjetMotoHumain::ForwardSpeed), clamped to the top engine speed
 * either way. */
void CobjetMotoHumain::LimitDrive(short *ratio) {
  int prevDrive = m_drive;

  m_wheelspin = 0;
  if (m_throttleHeld && !m_lastThrottleHeld) {
    m_throttleTime = 0;
  }
  if (m_clutchIn < ONE && m_motorKind != MOTOR_SUPERCROSS) {
    Motor *motor = m_motor;
    // the revs the clutch slips from, a share of the idle to the redline
    int factor =
        ((m_clutchRevs - motor->m_idle) << 12) / (REVS(1.0) - motor->m_idle);

    if (factor < ONE / 2) {
      factor = factor * 2 + ONE;
    } else {
      if (factor > FIXED(0.75)) {
        int throttleTime = m_throttleTime += m_frameMs;

        if (throttleTime > SECONDS(4)) {
          factor = FIXED(0.75);
        } else if (throttleTime > SECONDS(3)) {
          factor = (factor - FIXED(0.75)) * (SECONDS(4) - throttleTime) /
                       SECONDS(1) +
                   FIXED(0.75);
        } else {
          m_wheelspin = 1;
        }
      }
      factor = 2 * ONE - (factor - ONE / 2) * 4;
      if (factor < ONE / 8) {
        factor = ONE / 8;
      }
    }
    if (factor != ONE) {
      int cutDrive = MULSHIFT(m_drive, factor, 12);

      m_drive = cutDrive;
      if (prevDrive < cutDrive) {
        prevDrive = cutDrive;
      }
    }
  }
  if (!(gGameState.m_cheats & (1 << GameState::CHEAT_TURBO))) {
    int drive = m_drive;
    int limit = m_tractionLimit;

    if (limit < drive) {
      Motor *motor = m_motor;
      int marginTop = limit + motor->m_tractionMargin;

      if (marginTop >= drive) {
        m_drive = limit;
      } else {
        m_drive = limit - MULSHIFT(motor->m_tractionCut, drive - marginTop, 12);
        if (m_drive < 1200) { // a floor, tuning
          m_drive = 1200;
        }
        if (m_drive > m_tractionLimit) {
          m_drive = m_tractionLimit;
        }
      }
    }
  }
  if (m_drive < prevDrive) {
    if (prevDrive) {
      *ratio = (m_drive << 12) / prevDrive;
    }
    if (*ratio > ONE) {
      *ratio = ONE;
    }
    if (*ratio < 0) {
      *ratio = 0;
    }
    if (m_clutchIn < ONE) {
      int top;
      int wheelSpeed;

      m_wheelSpeed += MULSHIFT((prevDrive - m_drive) * m_dt,
                               0x1000000 / m_motor->m_driveInertia, 12);
      top = WheelSpeedAt(REVS(1.0));
      wheelSpeed = m_wheelSpeed;
      if (top < wheelSpeed) {
        m_wheelSpeed = top;
        wheelSpeed = top;
      }
      m_wheelSpeed = ClampAbs(wheelSpeed, m_topSpeed);
    } else {
      m_wheelSpeed = WheelSpeedAt(m_engineSpeed);
    }
  } else {
    int forward = ForwardSpeed(0);

    m_wheelSpeed = forward;
    m_wheelSpeed = ClampAbs(forward, m_topSpeed);
  }
}

/* The old chunk_11 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-12-langimg-chunk11.md). */

/* Copies a vector, read first */

/* The automatic gearbox: the engine speed asked for from the motion (clamped
 * to the top speed while m_driveShare and m_clutchIn are ONE), gears changed
 * up or down by the engine speed against the motor's upshift points, or by the
 * gear buttons (BUTTON_GEAR_UP, BUTTON_GEAR_DOWN) when the bike's automatic
 * flag is off. The trial bikes have no gearbox: their engine speed is the
 * wheel's share of the top speed. */
void CobjetMotoHumain::Gearbox() {
  MotoState *next = m_nextState;
  int speed;

  if (!next->m_onGround) {
    return;
  }
  if (m_driveShare == ONE) {
    int forward = ForwardSpeed(next);
    int top = m_topSpeed;
    int clamped;

    m_wheelSpeed = forward;
    clamped = forward < -top ? -top : forward > top ? top : forward;
    m_wheelSpeed = clamped;
    speed = clamped;
  } else {
    speed = ForwardSpeed(next);
  }
  if (m_motorKind == MOTOR_TRIAL) {
    int clamped;

    if (m_wheelSpeed < 0) {
      m_engineSpeed = 0;
      return;
    }
    {
      int share = (m_wheelSpeed << 12) / m_topSpeed;
      short shortShare;

      m_engineSpeed = share;
      shortShare = share;
      if (shortShare >= 0) {
        clamped = share;
        if (shortShare > REVS(1.0)) {
          clamped = REVS(1.0);
        }
      } else {
        clamped = 0;
      }
    }
    m_engineSpeed = clamped;
    return;
  }
  if (!m_throttleHeld || m_clutchIn == ONE ||
      m_motor->m_upshift[m_gear] < speed) {
    if (m_motor->m_upshift[m_gear] < speed && m_clutchIn != ONE) {
      m_clutchIn = ONE;
      m_clutchRevs = m_motor->m_idle;
    }
    // m_driveShare and m_clutchIn both ONE, tested as one word
    if (*(int *)&m_driveShare == 0x10001000) {
      MatchEngineSpeed();
      if (m_clutchRevs > m_engineSpeed) {
        m_clutchRevs = m_engineSpeed;
      }
    }
  }
  if (m_automatic) {
    if (next->m_onGround) {
      if (m_driveShare == ONE && m_throttleHeld &&
          m_motor->m_upshift[m_gear + m_shift] < speed) {
        ShiftUp();
      }
      if (!m_landingJolt || m_groundTime > 400) {
        if (m_throttleHeld && m_sinceUpshift > SECONDS(1)) {
          while (m_gear + m_shift > 0 &&
                 speed < m_motor->m_upshift[m_gear + m_shift - 1]) {
            ShiftDown();
          }
        } else if (!m_throttleHeld) {
          if ((m_gear + m_shift > 0 &&
               speed < m_motor->m_upshift[(m_gear - 1) + m_shift]) ||
              m_engineSpeed < REVS(0.2) || speed < METRES_PER_SECOND(2)) {
            ShiftDown();
          }
        }
      }
    }
  } else {
    MotoState *state = m_state;

    if ((state->m_buttons & MotoState::BUTTON_GEAR_UP) &&
        !(m_lastState->m_buttons & MotoState::BUTTON_GEAR_UP)) {
      if (m_sinceShiftPress > 50) {
        ShiftUp();
      }
      m_sinceShiftPress = 0;
    } else if ((m_state->m_buttons & MotoState::BUTTON_GEAR_DOWN) &&
               !(m_lastState->m_buttons & MotoState::BUTTON_GEAR_DOWN)) {
      if (m_sinceShiftPress > 50) {
        ShiftDown();
      }
      m_sinceShiftPress = 0;
    } else {
      m_sinceShiftPress += m_frameMs;
    }
  }
  if (m_engineSpeed > REVS(1.0)) {
    m_engineSpeed = REVS(1.0);
    m_wheelSpeed = WheelSpeedAt(REVS(1.0));
  }
  if (m_engineSpeed < m_motor->m_idle) {
    m_engineSpeed = m_motor->m_idle;
  }
}

/* The road bikes' speed and distance timers: the time to 100 km/h (or 60 mph)
 * and the time over 400 m (with the speed there), each shown once, from a
 * standstill with the throttle held on the road. */
void CobjetMotoHumain::SpeedTimers() {
  int kmh, target, inMph;

  if (m_motorKind != MOTOR_ROAD) {
    return;
  }
  kmh = ForwardSpeed(0) * 36 / 10; // km/h, 4.12
  target = FIXED(100);
  inMph = !gGameState.m_settings.m_speedUnits;
  if (inMph) {
    target = 0x608F5; // 60 mph in km/h (96.8, rounded as the original)
  }
  if (kmh < 0x19A) { // a standstill: under 0.1 km/h
    m_timer100 = 0;
    m_done100 = 0;
    m_timer400m = 0;
    m_distance = 0;
    m_done400m = 0;
  } else {
    if (!m_throttleHeld || m_offRoad) {
      m_done100 = 1;
      m_done400m = 1;
    }
    if (kmh < target) {
      if (!m_done100) {
        m_timer100 += m_frameMs;
      }
    } else if (!m_done100) {
      int past = kmh - target;
      int rate = (kmh - m_lastKmh) * SECONDS(1) / m_frameMs;
      int time;

      m_timer100 += m_frameMs;
      m_done100 = 1;
      m_timer100 -= past * SECONDS(1) / rate;
      time = m_timer100;
      m_time100 = time;
      if (gRace && !gRace->m_replaying) {
        char text[0x20];
        signed char timeText[0x10];

        if (inMph) {
          memcpy(text, "0}60 |   ", 10);
        } else {
          memcpy(text, "0}100{   ", 10);
        }
        if (TimeToStr((char *)timeText, time, 4)) { // 4: no minutes when 0
          signed char *shown = timeText;

          if ((shown[0] == '0' || shown[0] == ' ') && shown[1] == '0') {
            shown = &timeText[3];
          }
          strcpy(&text[9], (char *)shown);
          if (gRace && m_entry->m_index != -1) {
            gRace->Message(text, SECONDS(4), m_entry->m_index, 1, 0xFFFF00, -1);
          }
        }
      }
    }
    if (!m_done400m) {
      int length;

      Vector3 step = m_state->m_pos - m_lastState->m_pos;
      step >>= 5;
      length = step.ExactLength();
      if (!m_done400m) {
        m_distance += length;
      }
    }
    if (m_distance < METRES(400)) {
      m_timer400m += m_frameMs;
    } else if (!m_done400m) {
      int speed = ForwardSpeed(0);
      int time = m_timer400m;

      m_speed400m = speed;
      m_done400m = 1;
      m_time400m = time;
      if ((u8)m_motorKind < MOTOR_SUPERCROSS && gRace && !gRace->m_replaying) {
        sprintf(gTextWork, "400m DA: %ds%02d  %dkm/h", time / 1000,
                time % 1000 / 10, speed * 36 / 40960);
        if (gRace && m_entry->m_index != -1) {
          gRace->Message(gTextWork, SECONDS(4), m_entry->m_index, 1, 0xFFFF00,
                         -1);
        }
      }
    }
  }
  m_lastKmh = kmh;
}

/* The frame's controls from the state's buttons: the throttle held, the
 * brakes, and the boost (BUTTON_BOOST, with the throttle; not when the engine
 * is hot, 0xCCD, nor off the ground). Then the engine's heat (0.2 to 1): raised
 * by the boost (faster on the dirt bikes, slower on the dragster) and by revs
 * near the redline, by less with the turbo cheat, in traffic or the easy
 * modes, lowered with time (faster in a slipstream), not on the trial bikes
 * nor in freestyle; at 1 it overheats (CobjetMotoHumain::EngineTorque cuts the
 * torque) until it is under 0.8 again. */
void CobjetMotoHumain::ControlsStep() {
  int heatGain;

  m_lastThrottleHeld = m_throttleHeld;
  m_lastBraking = m_braking;
  m_lastBoost = m_boost;
  if ((m_state->m_buttons &
       (MotoState::BUTTON_THROTTLE | MotoState::BUTTON_BRAKE)) ==
      MotoState::BUTTON_THROTTLE) {
    if (!m_throttleHeld && !m_clutchIn) {
      m_clutchRevs = m_engineSpeed;
    }
    m_throttleHeld = 1;
  } else {
    m_throttleHeld = 0;
  }
  m_throttleOn = m_throttleHeld;
  if (m_state->m_buttons & MotoState::BUTTON_BRAKE) {
    m_braking = 1;
    m_brakeTime += m_frameMs;
  } else {
    m_braking = 0;
    m_brakeTime = 0;
  }
  m_boost = m_state->m_bytes[0] >> 7; // BUTTON_BOOST
  if ((m_state->m_buttons &
       (MotoState::BUTTON_THROTTLE | MotoState::BUTTON_BRAKE)) !=
      MotoState::BUTTON_THROTTLE) {
    m_boost = 0;
  }
  heatGain = 0;
  if (m_boost && m_heat >= 0xCCD) { // just over 0.8
    m_boost = 0;
  }
  if (m_motorKind != MOTOR_TRIAL) {
    int discipline = gRace->m_race->m_settings->m_discipline;

    if (discipline != RaceSettings::DISCIPLINE_FREESTYLE) {
      if (m_boost) {
        if (!m_slipstream) {
          if (m_motorKind != MOTOR_ROAD) {
            heatGain = m_frameMs * 3 / 2;
          } else if (discipline == RaceSettings::DISCIPLINE_DRAGSTER) {
            heatGain = m_frameMs * 2 / 3;
          } else {
            heatGain = m_frameMs;
          }
        }
      } else if ((m_speed < METRES_PER_SECOND(1) ||
                  (m_throttleHeld && m_gear >= m_motor->m_gears - 2)) &&
                 m_engineSpeed >= 0xCCD) {
        // the share of the top fifth of the revs (0x334 of them) reached
        int nearRedline = ONE - ((REVS(1.0) - m_engineSpeed) << 12) / 0x334;

        nearRedline = nearRedline * nearRedline / 4096;
        if (nearRedline > ONE / 2) {
          nearRedline = ONE / 2;
        }
        heatGain = nearRedline * m_frameMs / 4096;
      } else if (m_engineSpeed >= 0xFE8) { // at the redline
        heatGain = m_frameMs;
      }
      if (gGameState.m_cheats & (1 << GameState::CHEAT_TURBO)) {
        heatGain = heatGain * 7 / 10;
      } else if (gGameState.m_mode == GameState::MODE_TRAFFIC) {
        heatGain = heatGain * 9 / 10;
      } else if (!gGameState.m_difficulty ||
                 gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
        heatGain = heatGain * 8 / 10;
      }
      m_heat += heatGain;
    }
  }
  if (m_slipstream) {
    m_heat -= m_frameMs;
  } else if (m_throttleHeld) {
    m_heat -= m_frameMs / 4;
  } else {
    m_heat -= m_frameMs / 2;
  }
  if (m_heat >= 0xCCD) {
    m_boost = 0;
  }
  if (m_heat >= ONE) {
    m_overheated = 1;
  } else if (m_heat < FIXED(0.8)) {
    m_overheated = 0;
  }
  {
    int heat = m_heat;
    int clamped;

    if (heat < FIXED(0.2)) {
      clamped = FIXED(0.2);
    } else if (heat <= ONE) {
      clamped = heat;
    } else {
      clamped = ONE;
    }
    m_heat = clamped;
  }
  if (m_boost) {
    if (!m_state->m_frontDown) {
      m_wheelie = 1;
    }
  } else if (m_state->m_frontDown) {
    m_wheelie = 0;
  }
  if (!m_lastState->m_onGround) {
    m_boost = 0;
    m_wheelie = 0;
  }
  if (!m_boost && m_motorKind == MOTOR_TRIAL) {
    m_boostButton = m_state->m_bytes[0] >> 7; // BUTTON_BOOST
  }
  if (m_braking && m_speed < METRES_PER_SECOND(0.125)) {
    m_holdStill = 1;
  } else if (m_throttleHeld) {
    m_holdStill = 0;
  }
  if (m_motorKind == MOTOR_TRIAL) {
    m_holdStill = 0;
  }
}

/* The bike's engine and drive for a frame (the trial bikes' elsewhere:
 * CobjetMotoHumain::SimpleDrive): the timers stepped, m_brakeThrottle (the
 * throttle opened while braking) and the throttle's ramp (m_throttleRamp, 0 to
 * 300 ms, scaling the throttle's rise), the throttle (m_throttle) towards its
 * target (the stick's -127..127 when analog), the engine speed raised while on
 * the ground, the gearbox (CobjetMotoHumain::EngineSpeedStep); then braking,
 * the wheel's speed (m_wheelSpeed, clamped) and the brakes' force added to
 * m_drag.vz by the motor's kind, or with the throttle open the drive force
 * into m_force and the engine's drag by the speed; last m_driveShare eased
 * towards the drive's ratio. */
void CobjetMotoHumain::DriveStep(int stick, int analog) {
  short ratio;
  int throttleRate;
  int target;
  int revving;
  int brake;

  if (gGameState.m_cheats & (1 << GameState::CHEAT_TIMERS)) {
    SpeedTimers();
  }
  if (m_motorKind == MOTOR_TRIAL) {
    SimpleDrive(stick, analog);
    return;
  }
  m_sinceShift += m_frameMs;
  m_sinceUpshift += m_frameMs;
  GearboxStep();
  if (m_throttleHeld && !m_lastThrottleHeld && !m_clutchIn) {
    m_clutchRevs = m_engineSpeed;
  }
  ratio = ONE;
  m_gearTopSpeed = m_topSpeed;
  if (m_state->m_buttons & MotoState::BUTTON_THROTTLE && m_braking) {
    if (!(m_lastState->m_buttons & MotoState::BUTTON_THROTTLE) &&
        m_lastBraking && !m_clutchIn) {
      m_brakeThrottle = 1;
    }
  } else {
    m_brakeThrottle = 0;
  }
  throttleRate = 8 * ONE; // a second to full throttle over 8
  if (!analog) {
    if (m_brakeThrottle || m_boost) {
      if (m_motorKind == MOTOR_SUPERCROSS) {
        m_throttleRamp = 300;
      } else {
        m_throttleRamp += m_frameMs * 6;
      }
      if (m_throttleRamp > 300) {
        m_throttleRamp = 300;
      }
    } else if (m_throttleHeld) {
      if (m_motorKind == MOTOR_DIRT && m_brakeSlide) {
        m_throttleRamp = 300;
      } else if (m_motorKind == MOTOR_SUPERCROSS) {
        m_throttleRamp += m_frameMs * 16;
      } else {
        m_throttleRamp += m_frameMs;
      }
      if (m_throttleRamp > 300) {
        m_throttleRamp = 300;
      }
    } else {
      m_throttleRamp -= m_frameMs;
      if (m_throttleRamp < 0) {
        m_throttleRamp = 0;
      }
    }
    if (m_throttleRamp <= 300) {
      throttleRate = m_throttleRamp * (8 * ONE) / 300;
    }
  }
  target = 0;
  if (m_throttleHeld || m_brakeThrottle) {
    target = ONE;
    if (analog) {
      target = (stick << 12) / 127; // the stick's full deflection
    }
    m_torqueBoost = ONE;
    if (m_boost && m_heat < FIXED(0.8)) {
      int boost = 2 * ONE;

      if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_DRAGSTER) {
        boost = 11 * ONE;
      }
      m_torqueBoost = boost;
      if (m_clutchIn < ONE && m_motorKind != MOTOR_SUPERCROSS && boost > ONE) {
        m_torqueBoost = ((boost - ONE) >> 1) + ONE;
      }
      target = ONE;
    }
  }
  if (m_throttle < target) {
    if (m_brakeThrottle) {
      m_throttle = target;
    } else {
      m_throttle += m_dt * throttleRate / 4096;
      if (m_throttle > target) {
        m_throttle = target;
      }
    }
  } else if (m_throttle > target) {
    m_throttle -= m_dt * 4;
    if (m_throttle < target) {
      m_throttle = target;
    }
  }
  revving = 0;
  if (m_throttleHeld && m_clutchIn < ONE &&
      (m_motorKind == MOTOR_ROAD || m_motorKind == MOTOR_SUPERCROSS)) {
    int launchRevs = REVS(0.5);

    if (analog) {
      launchRevs =
          m_motor->m_idle + (REVS(0.5) - m_motor->m_idle) * stick / 127;
    }
    if (m_engineSpeed < launchRevs) {
      revving = 1;
      m_engineSpeed += (launchRevs - m_engineSpeed) / 16;
      m_clutchRevs = m_engineSpeed;
    }
  }
  if (!revving && (!m_clutchIn || m_driveShare < ONE ||
                   (m_clutchIn < ONE && !m_throttleHeld))) {
    EngineSpeedStep();
    if (m_clutchRevs > m_engineSpeed) {
      m_clutchRevs = m_engineSpeed;
    }
    if (m_brakeThrottle) {
      m_throttleOn = 1;
    }
  }
  ClutchStep();
  if (m_braking || m_holdStill) {
    int forward = ForwardSpeed(0);

    m_wheelSpeed = forward;
    m_wheelSpeed = m_wheelSpeed < -m_topSpeed  ? -m_topSpeed
                   : m_wheelSpeed > m_topSpeed ? m_topSpeed
                                               : m_wheelSpeed;
    m_driveShare = ONE;
    if (m_state->m_onGround) {
      int kind = m_motorKind;

      if (kind != MOTOR_ROAD) {
        if (m_state->m_frontDown) {
          if (m_holdStill) {
            brake = m_motor->m_brakeTop;
            if (brake < m_motor->m_brakeLow) {
              brake = m_motor->m_brakeLow;
            }
          } else {
            int speedShare = m_speed / (m_topSpeed / 4096);

            if (speedShare > ONE) {
              speedShare = ONE;
            }
            if (kind == MOTOR_DIRT) {
              speedShare = MULSHIFT(speedShare, speedShare, 12);
            }
            brake = MULSHIFT(m_motor->m_brakeTop - m_motor->m_brakeLow,
                             speedShare, 12);
            brake += m_motor->m_brakeLow;
            if (kind == MOTOR_DIRT && m_brakeTime < 400) {
              brake = brake * m_brakeTime / 400;
            }
          }
        } else {
          brake = m_motor->m_brakeLow;
        }
      } else {
        int speed = m_speed;
        Motor *motor = m_motor;
        int brakeTop = motor->m_brakeTop;
        int brakeLow = motor->m_brakeLow;
        int speedShare, brakeScale, turnShare;

        // target: the speed's share past 30 m/s of the rest to the top
        if (speed <= METRES_PER_SECOND(31)) {
          target = 0;
        } else {
          target = (speed - METRES_PER_SECOND(30)) / (m_topSpeed / 4096 - 30);
        }
        target = target < 0 ? 0 : target > ONE ? ONE : target;
        brake = MULSHIFT(brakeTop - brakeLow, target, 12);
        brake += brakeLow;
        if (m_offRoad & OFF_ROAD_LOOSE) {
          brake = MULSHIFT(brake, FIXED(0.3), 12);
        }
        if (m_brakeTime > 400) {
          brakeScale = ONE;
        } else {
          brakeScale =
              MULSHIFT(FIXED(0.2), (m_brakeTime << 12) / 400, 12) + ONE;
        }
        if (m_motorKind != MOTOR_ROAD) {
          Vector3 velocityDir;
          Vector3 turnDir;

          velocityDir = m_velocity;
          velocityDir >>= 5;
          velocityDir.SetLength(12);
          turnDir.Set(m_turnDir);
          turnDir >>= 14;
          turnDir.vy = 0;
          turnDir.SetLength(12);
          turnShare = turnDir.Dot(velocityDir, 12);
          turnShare = turnShare >= 0 ? turnShare : -turnShare;
          turnShare = MULSHIFT(turnShare, m_motor->m_brakeYawLoss, 12);
        } else {
          int lost;

          turnShare = m_yawStep >> 4;
          turnShare = MULSHIFT(turnShare, motor->m_brakeYawLoss, 12);
          speedShare = speed * 2 / (m_topSpeed / 4096);
          speedShare = speedShare < 0 ? 0 : speedShare > ONE ? ONE : speedShare;
          turnShare = turnShare * speedShare / 4096;
          lost = turnShare >= 0 ? turnShare : -turnShare;
          turnShare = ONE - lost;
        }
        if (turnShare > ONE) {
          turnShare = ONE;
        }
        if (turnShare < 0) {
          turnShare = 0;
        }
        brakeScale = MULSHIFT(brakeScale, turnShare, 12);
        brake = MULSHIFT(brake, brakeScale, 12);
      }
      if (analog && stick) {
        // the stick pushed forward past half way eases the brakes off
        int stickShare = ((stick << 12) / -127 - ONE / 2) * 2;

        if (stickShare < 0) {
          stickShare = 0;
        }
        brake = MULSHIFT(brake, stickShare, 12);
      }
      m_drag.vz += brake;
    }
  } else {
    int forceDrag = 0; // never set

    if (m_throttle > 0) {
      int gearTop;

      if (InNeutral()) {
        EngageClutch();
      }
      gearTop = WheelSpeedAt(REVS(1.0));
      m_gearTopSpeed = gearTop;
      if (m_topSpeed < gearTop) {
        m_gearTopSpeed = m_topSpeed;
      }
      m_drive = DriveForce();
      if (m_overheated) {
        m_throttleHeld = 0;
        m_throttleOn = 0;
      }
      LimitDrive(&ratio);
      // a hit halves the drive for 2 s, then gives it back over 2 more
      if ((u32)m_sinceHit < SECONDS(4)) {
        if ((u32)m_sinceHit < SECONDS(2)) {
          m_drive = m_drive / 2;
        } else {
          m_drive -= m_drive / 2 * ((u32)m_sinceHit - SECONDS(2)) / SECONDS(2);
        }
      } else if (m_motorKind == MOTOR_DIRT && m_brakeSlide) {
        m_drive = (ABS(m_slide) + ONE) * m_drive / 4096;
      }
      if (m_state->m_onGround) {
        Vector3 drive;
        Vector3 normal;

        drive = m_heading;
        normal = m_rearNormal;
        if (m_frontOnSurface4) {
          Vector3 up;

          up.Set(0, ONE, 0);
          normal.Set(up);
        }
        normal <<= 14;
        drive.PlaneY26(normal);
        drive.ScaleToLength(m_drive, 26);
        m_force += drive;
      }
    }
    int engineDrag = 0;

    if (!m_throttle || analog || forceDrag) {
      if (m_state->m_onGround) {
        int dragTop = 1000; // at the top speed, over the base
        int dragBase = 200;

        if (m_motorKind == MOTOR_SUPERCROSS) {
          dragTop = 300;
          dragBase = 50;
        } else if (m_motorKind != MOTOR_ROAD) {
          dragTop = 600;
          dragBase = 100;
        }
        engineDrag = dragTop * m_speed / m_topSpeed + dragBase;
      }
    }
    if (analog) {
      engineDrag = engineDrag * (127 - stick * 3 / 2) / 127;
      if (engineDrag < 0) {
        engineDrag = 0;
      }
    }
    m_drag.vz = engineDrag;
  }
  if (!m_state->m_onGround) {
    m_gearTopSpeed = m_topSpeed;
  }
  {
    // A workaround: an unused volatile local for the frame's last 8 bytes
    // (plain, as int[2] or without it the frame is 8 bytes smaller: an
    // unused local in a nested block gets no slot; docs/decomp.md,
    // "Steering that stays")
    volatile int unused UNUSED;
    short targetShare = ratio;
    short share = m_driveShare;
    int step = MULSHIFT(ONE / 2, targetShare - share, 12);
    int minShare = 0;
    int maxShare = ONE;

    // half the way each frame, at least 0.05
    if (ABS(step) < FIXED(0.05)) {
      if (share < targetShare) {
        step = FIXED(0.05);
        maxShare = targetShare;
      } else if (targetShare < share) {
        step = -FIXED(0.05);
        minShare = targetShare;
      } else {
        step = 0;
      }
    }
    m_driveShare += step;
    m_driveShare = m_driveShare < minShare   ? minShare
                   : m_driveShare > maxShare ? maxShare
                                             : m_driveShare;
  }
}

/* CobjetMotoHumain::DriveStep for the trial bikes (MOTOR_TRIAL), without the
 * gearbox or the torque curve: the brakes into the drag, or the drive force
 * (the motor's m_force with the throttle, m_boostForce with the boost) along
 * the heading on the ground's plane, less as the speed nears the top. The
 * force's variable first says whether it drives. */
void CobjetMotoHumain::SimpleDrive(int stick, int analog) {
  int force = 0;
  Vector3 dir, normal;

  if (!m_braking && m_throttleHeld) {
    if (m_state->m_backDown) {
      // Two statements: a single force = 1 here becomes force = (m_18 != 0),
      // an sltu, where the original keeps the branch
      force--;
      force += 2;
    }
  } else {
    force = 1;
  }
  if (m_state->m_onGround) {
    int forward = ForwardSpeed(0);
    int top = m_topSpeed;
    int clamped;

    m_wheelSpeed = forward;
    if (forward < -top) {
      clamped = -top;
    } else if (forward <= top) {
      clamped = forward;
    } else {
      clamped = top;
    }
    m_wheelSpeed = clamped;
  }
  m_drive = 0;
  if (!m_state->m_onGround || !force) {
    return;
  }
  if ((m_holdStill || (m_state->m_buttons & MotoState::BUTTON_BRAKE)) &&
      !(m_fallsWord & 0xFFFF0000)) { // not held at a wall (m_falls[2], [3])
    Motor *motor = m_motor;
    int brake = motor->m_brakeTop;

    if (m_holdStill) {
      int brakeLow = motor->m_brakeLow;

      if (brake < brakeLow) {
        brake = brakeLow;
      }
    } else {
      int speedShare = (m_speed << 12) / m_topSpeed;
      int brakeLow = motor->m_brakeLow;

      brake = MULSHIFT(brake - brakeLow, speedShare, 12);
      brake += brakeLow;
    }
    m_drag.vz += brake;
    return;
  }
  if (m_boost) {
    force = m_motor->m_boostForce;
  } else if (m_state->m_buttons & MotoState::BUTTON_THROTTLE) {
    force = m_motor->m_force;
    if (analog) {
      force = force * stick / 127;
    }
  } else {
    if (!m_falls[2]) { // held at a wall: pushes on
      return;
    }
    force = 600;
    if (m_state->m_buttons & MotoState::BUTTON_BRAKE) {
      m_pitchTorque.vx += 3000;
    }
  }
  dir = m_heading;
  if (m_state->m_backDown) {
    normal.Copy(m_rearNormal);
  } else if (m_state->m_frontDown) {
    normal.Copy(m_frontNormal);
  }
  dir >>= 14;
  dir.PlaneY(normal);
  {
    int share = MULSHIFT(m_speed / (m_topSpeed / 4096), FIXED(0.8), 12);
    int drive;

    m_drive = drive = MULSHIFT(force, ONE - share, 12);
    dir.ScaleToLength(drive, 12);
  }
  m_force += dir;
}

/* Drag: the speed squared times the motor's drag (5/3 of it with the turbo
 * cheat), less while m_slipstream counts down with the boost; a fixed one (5)
 * in the air after a flat take-off. */
void CobjetMotoHumain::AirDrag() {
  if (m_speed > METRES_PER_SECOND(1)) {
    int drag = m_motor->m_drag;
    int force;

    if (gGameState.m_cheats & (1 << GameState::CHEAT_TURBO)) {
      drag = drag * 5 / 3;
    }
    force = MULSHIFT(MULSHIFT(m_speed, m_speed, 12), drag, 12) / 4096;
    if (force) {
      if (m_slipstream && m_boost) {
        force = force * ((ONE - m_slipstream) * 2 / 3 + FIXED(1.0 / 3)) / 4096;
      }
      if (!m_state->m_onGround && m_flatTakeoff) {
        force = MULSHIFT(MULSHIFT(m_speed, m_speed, 12), FIXED(5), 12) / 4096;
      }
    }
    m_drag.vz += force;
  }
  if (m_slipstream) {
    m_slipstream -= m_frameMs;
    if (m_slipstream < 0) {
      m_slipstream = 0;
    }
  }
}

/* The old chunk_12 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-13-langimg-chunk12.md). */

/* The slipstream: this road bike behind the one ahead (ahead along its
 * heading, within its width) builds up m_slipstream, which lowers the air's
 * drag (CobjetMotoHumain::AirDrag); checked the other way round too, once. */
void CobjetMotoHumain::Slipstream(CobjetMotoHumain *ahead, int again) {
  int along, across;

  if (m_inSlipstream || m_entry->m_crashing || m_motorKind != MOTOR_ROAD ||
      m_speed <= METRES_PER_SECOND(1)) {
    return;
  }
  Vector3 gap = ahead->m_pos - m_pos;
  Vector3 dir = ahead->m_baseVelocity;
  dir.vy = 0;
  dir.SetLength(12);
  along = dir.Dot(gap, 12);
  if (along < 0) {
    if (ahead->m_human && again) {
      ahead->Slipstream(this, 0);
    }
    return;
  }
  Vector3 side;
  side.vx = dir.vz;
  side.vy = 0;
  side.vz = -dir.vx;
  across = abs(side.Dot(gap, 12));
  if (across > 0x1000 && along < across) {
    return;
  }
  m_slipstream += m_frameMs * 3;
  if (m_slipstream > ONE) {
    m_slipstream = ONE;
  }
  m_inSlipstream = 1;
}

/* The old chunk_12b: chunk_12's CobjetMotoHumain::GroundDrag
 * (docs/matching/issue-13-langimg-chunk12.md). It was built with -fno-gcse; it
 * matches with the bike file's flags since two of its reads of the motor are
 * written as the original's (below). */

/* The bike's drag on the ground: the rolling resistance and the loose
 * ground's (m_drag.vz), and the grip's across (m_drag.vx) by the motor's kind,
 * between the motor's m_grip and m_looseGrip (blended over m_looseGroundTime
 * on the road and supercross bikes); sideways too long on loose ground (the
 * supercross bikes) or at speed (the motocross bikes) makes it slide off
 * (RaceEntry::CRASH_SLIDE). Built with -fno-gcse: with GCSE the motor's flags
 * are kept in a register across the second test, where the original loads
 * them again. m_braking read into a
 * variable before the two pointers are set (the original's load order),
 * the pointers declared without initializers and set after it, and a
 * motor pointer of its own in each branch (one shared pointer is one
 * pseudo, in one register everywhere). */
void CobjetMotoHumain::GroundDrag() {
  int force;

  if (!m_state->m_onGround) {
    return;
  }
  if (m_throttleHeld) {
    force = m_motor->m_rollingResistance;
  } else {
    force = m_motor->m_rollingResistance * 3;
  }
  if (m_offRoad & OFF_ROAD_LOW_GRIP) {
    if (abs(ForwardSpeed(0)) > METRES_PER_SECOND(15)) {
      force += MULSHIFT(0x36B0, abs(ForwardSpeed(0)), 12) / (m_topSpeed / 4096);
    }
  } else if (m_offRoad & OFF_ROAD_LOOSE) {
    if (m_motorKind == MOTOR_SUPERCROSS) {
      if (abs(ForwardSpeed(0)) > METRES_PER_SECOND(7)) {
        force +=
            MULSHIFT(0xFA0, abs(ForwardSpeed(0)), 12) / (m_topSpeed / 4096);
      }
    } else if (abs(ForwardSpeed(0)) > METRES_PER_SECOND(15)) {
      force += MULSHIFT(0x1F40, abs(ForwardSpeed(0)), 12) / (m_topSpeed / 4096);
    }
  }
  m_drag.vz += force;
  if (m_motorKind == MOTOR_SUPERCROSS) {
    int dot = m_heading.Dot(m_velocity, 31);

    if (m_offRoad & OFF_ROAD_LOOSE && m_speed > METRES_PER_SECOND(3) &&
        dot < 0x333) {
      m_sidewaysTime += m_frameMs;
      if (m_sidewaysTime > 150) {
        m_entry->m_crashAsk = RaceEntry::CRASH_SLIDE;
        m_sidewaysTime = 0;
      }
    } else {
      m_sidewaysTime = 0;
    }
  }
  force = 0;
  if (m_motorKind == MOTOR_DIRT) {
    int braking = m_braking;
    Vector3 *velocity;
    Vector3 *heading;
    int dot;

    heading = &m_heading;
    velocity = &m_velocity;
    if (braking || (m_throttleHeld && !m_brakeSlide)) {
      int forward, grip;
      Motor *motor;

      m_sidewaysTime = 0;
      forward = ForwardSpeed(0);
      if (forward > METRES_PER_SECOND(10)) {
        motor = m_motor;
        grip = motor->m_looseGrip;
      } else if (forward < 0) {
        motor = m_motor;
        grip = motor->m_grip;
      } else {
        motor = m_motor;
        grip = motor->m_grip - (motor->m_grip - motor->m_looseGrip) * forward /
                                   METRES_PER_SECOND(10);
      }
      force = MULSHIFT(m_groundLoad, grip, 12) / 4096;
      if (motor->m_gripFadeSpeed) {
        if (motor->m_gripFadeSpeed << 12 < m_speed) {
          force = 0;
        } else {
          force = force *
                  (ONE - (m_speed << 12) / (motor->m_gripFadeSpeed << 12)) /
                  4096;
        }
      }
    } else if (m_brakeSlide) {
      int slide, slowShare;
      Motor *motor = m_motor;

      force = MULSHIFT(m_groundLoad, motor->m_looseGrip, 12) / 4096;
      slide = abs(m_slide);
      if (slide > ONE) {
        slide = ONE;
      }
      slowShare = ONE - m_speed / (m_topSpeed / 4096);
      if (slowShare < ONE / 4) {
        slowShare = ONE / 4;
      }
      slide += slowShare;
      if (slide > ONE) {
        slide = ONE;
      }
      force = force * slide / 4096;
      if (m_speed < METRES_PER_SECOND(8)) {
        int roadGrip = MULSHIFT(m_groundLoad, motor->m_grip, 12) / 4096;

        force = roadGrip + MULSHIFT(force - roadGrip, m_speed, 12) / 8;
      }
    } else {
      force = MULSHIFT(m_groundLoad, m_motor->m_grip, 12) / 4096;
    }
    dot = heading->Dot(*velocity, 31);
    if (m_speed > METRES_PER_SECOND(10) &&
        (!m_throttleHeld ? dot < 0x199 : dot < -0x199)) {
      m_sidewaysTime += m_frameMs;
      if (m_sidewaysTime > 300) {
        m_entry->m_crashAsk = RaceEntry::CRASH_SLIDE;
        m_sidewaysTime = 0;
      }
    } else {
      m_sidewaysTime = 0;
    }
  } else {
    Motor *motor = m_motor;

    if (motor->m_flags & Motor::FLAG_LEAN_KICK && m_leanState) {
      if (m_speed < METRES_PER_SECOND(10)) {
        force = MULSHIFT(m_groundLoad, motor->m_looseGrip, 12) / 4096;
      }
    } else {
      // The motor read from the bike again: GCSE then shares that load with
      // motor, and its m_flags is loaded again, as the original (motor's
      // m_flags is shared)
      if (!(m_motor->m_flags & Motor::FLAG_LEAN_KICK)) {
        if (m_offRoad & OFF_ROAD_LOOSE) {
          m_looseGroundTime += m_frameMs;
        } else if (m_looseGroundTime > 0) {
          m_looseGroundTime -= m_frameMs;
        } else {
          goto still;
        }
        m_looseGroundTime = m_looseGroundTime < 0     ? 0
                            : m_looseGroundTime > 300 ? 300
                                                      : m_looseGroundTime;
        if (m_offRoad & OFF_ROAD_LOOSE || m_looseGroundTime >= 300) {
          m_looseGroundTime = 300;
          force = MULSHIFT(m_groundLoad, m_motor->m_looseGrip, 12) / 4096;
        } else if (m_looseGroundTime <= 0) {
          m_looseGroundTime = 0;
          force = MULSHIFT(m_groundLoad, m_motor->m_grip, 12) / 4096;
        } else {
          Motor *blendMotor = m_motor;

          force = MULSHIFT(m_groundLoad,
                           blendMotor->m_grip -
                               (blendMotor->m_grip - blendMotor->m_looseGrip) *
                                   m_looseGroundTime / 300,
                           12) /
                  4096;
        }
        goto done;
      }
    still:
      // Stored before the motor is read: the store keeps GCSE from sharing the
      // load with motor's, so it's loaded again, as the original
      m_looseGroundTime = 0;
      {
        Motor *gripMotor = m_motor;

        force = MULSHIFT(m_groundLoad, gripMotor->m_grip, 12) / 4096;
        if (gripMotor->m_gripFadeSpeed) {
          if (gripMotor->m_gripFadeSpeed << 12 < m_speed) {
            force = 0;
          } else {
            force = force * (ONE - m_speed / gripMotor->m_gripFadeSpeed) / 4096;
          }
        }
      }
    }
  }
done:
  m_drag.vx += force;
  if (m_dragScale > 0 && m_dragScale != ONE) {
    m_drag.vx = m_drag.vx * m_dragScale / 4096;
  }
}

/* The old chunk_12c (to chunk_17's head) */

/* chunk_12 from CobjetMotoHumain::StepAfterHeading (0x8002A260) on
 * (docs/matching/issue-13-langimg-chunk12.md).
 */

void CobjetMotoHumain::StepAfterHeading() {}

/* The frame's move turned by half the frame's turn (m_yawStep) when the
 * bike is on the ground and slow (under 1 m/s; not the motocross bikes),
 * its length kept. */
void CobjetMotoHumain::TurnMove(Vector3 *move) {
  int turns = m_motorKind != MOTOR_DIRT;

  if (m_speed > METRES_PER_SECOND(1)) {
    turns = 0;
  }
  if (turns && m_yawStep) {
    int turn = m_yawStep / 2;

    turn <<= 4;

    if (m_state->m_onGround && turn) {
      int length = move->Length();
      Vector3 side = move->PerpY();
      Vector3 turned;

      turn = MULSHIFT(turn, length, 20);
      turned = *move;
      if (turn) {
        side.ScaleToLength(turn, 26);
        turned += side;
        turned.ScaleToLength(abs(length), 23);
      }
      move->Set(turned);
    }
  }
}

// The steering (CModuleMr3::RaceEntryStep): the stick's or the buttons' by the
// motor's flag 2, then the turn it makes
void CobjetMotoHumain::Steer(int x, int f) {
  m_yawStep = 0;
  if (m_motor->m_flags & Motor::FLAG_ANALOG_STEER) {
    SteerAnalog(x, f);
  } else {
    SteerDigital(x, f);
  }
  Turn();
}

void CobjetMotoHumain::Move() {
  Vector3 move;

  move = m_velocity;
  if (m_moveScale != ONE) {
    move.MulFix(m_moveScale);
  }
  move <<= 3;
  // by the frame's length in s (ms / 1000)
  move.vx = move.vx / 10 * m_frameMs / 100;
  move.vy = move.vy / 10 * m_frameMs / 100;
  move.vz = move.vz / 10 * m_frameMs / 100;
  if (!m_frontOnSurface1) {
    TurnMove(&move);
  }
  if (m_speed > METRES_PER_SECOND(2)) {
    m_moveDir.Set(move);
    m_moveDir.SetExactLength(20);
  } else {
    m_moveDir.Set(move);
    m_moveDir.SetLength(20);
  }
  m_moveDir <<= 6;
  m_step.Set(move);
  move >>= 3;
  Vector3 offset = m_state->m_pos + move;
  m_nextState->m_pos.Set(offset);
  m_lastFrontWheel.Set(m_placedFrontWheel);
  m_lastRearWheel.Set(m_placedRearWheel);
  if (m_motorKind != MOTOR_ROAD) {
    offset = m_heading;
    offset >>= 9;
    offset.MulFix(m_motor->m_halfWheelbase);
    Vector3 wheel = m_nextState->m_pos + offset;
    m_frontWheel.Set(wheel);
    offset.Set(m_heading);
    offset >>= 9;
    offset.MulFix(m_motor->m_wheelbase);
    wheel.SetDiff(m_frontWheel, offset);
    m_rearWheel.Set(wheel);
  } else {
    PlaceWheels(m_nextState);
  }
  m_placedFrontWheel.Set(m_frontWheel);
  m_placedRearWheel.Set(m_rearWheel);
}

// The pitch in the air, from the stick's y (steer; analog when f) or the
// buttons 0x100/0x200 into m_pitchRate (in the race's state 6, the stick
// sets the pitch itself); left alone (m_43D), the pitch follows the flight
// (the heading's slope against the move's), and it's kept within the
// motor's m_halfPi. In state 6 the scaled difference and its share of the
// input are in one variable (g), added to m_pitch as it is stored.
void CobjetMotoHumain::AirPitch(int steer, int f) {
  MotoState *m = m_state;
  int i;

  if (m->m_onGround) {
    if (m->m_buttons & MotoState::BUTTON_DOWN) {
      m_crouchReleased = 0;
    } else {
      m_crouchReleased = 1;
    }
    m = m_state;
    if (m->m_onGround) {
      return;
    }
  }
  if (!(m->m_buttons & MotoState::BUTTON_DOWN)) {
    m_crouchReleased = 1;
  }
  if (m_lastState->m_onGround) {
    m_airBraked = 0;
    m_pitchRate = 0;
    m_airPitch = 0;
    if (!gGameState.m_difficulty) {
      m_airPitch = 1;
    } else if (gRace->m_race->m_settings->m_discipline ==
               RaceSettings::DISCIPLINE_FREESTYLE) {
      m_airPitch = 1;
    }
  } else {
    if (m_crouchReleased) {
      if (f) {
        if (gRace->m_race->m_settings->m_discipline ==
            RaceSettings::DISCIPLINE_FREESTYLE) {
          int a = abs(steer);
          int g, c;

          if (a < 15) {
            m_airPitch = 1;
            goto tail;
          }
          m_pitchRate = 0;
          g = 0;
          if (steer > 0) {
            g = -0x1000;
          } else if (steer < 0) {
            g = 0x1000;
          }
          c = m_pitch;
          g = (g - c) / 32;
          g = g * a / 127;
          m_airPitch = 0;
          m_pitch = c + g;
        } else if (abs(steer) < 15) {
          m_airPitch = 1;
        } else {
          m_airPitch = 0;
          m_pitchRate = (m_pitchRate + -(steer * 3 << 11) / 127) / 2;
        }
        goto tail;
      }
      if (m_state->m_buttons & MotoState::BUTTON_DOWN) {
        m_airPitch = 0;
        m_pitchRate = (m_pitchRate - 0x1000) / 2;
        goto tail;
      }
    }
    if (m_state->m_buttons & MotoState::BUTTON_UP) {
      m_airPitch = 0;
      m_pitchRate = (m_pitchRate + 0x1000) / 2;
      goto tail;
    }
    if (m_braking) {
      if (!m_airPitch) {
        m_airPitch = 1;
        goto tail;
      }
    } else if (!m_airPitch) {
      m_pitchRate -= m_pitchRate / 8;
    }
    if (gRace->m_race->m_settings->m_discipline ==
            RaceSettings::DISCIPLINE_FREESTYLE &&
        !m_airPitch) {
      m_airPitch = 1;
    }
  }
tail:
  if (m_braking) {
    m_airBraked = 1;
  }
  if (m_airPitch) {
    int d, e;

    m_pitchRate = 0;
    d = (m_heading.vy >> 14) - (m_moveDir.vy >> 14);
    m_pitchTorque.vx = 0;
    if (d >= -0x666) {
      if (d < 0x667) {
        e = d;
      } else {
        e = 0x666;
      }
    } else {
      e = -0x666;
    }
    d = e;
    m_pitch += d * 368 / 4096;
  }
  i = 0;
  while (m_motor->m_halfPi < m_pitch && i < 100) {
    m_pitch -= m_motor->m_halfPi;
    i++;
  }
  while (m_pitch < -m_motor->m_halfPi && i < 200) {
    i++;
    m_pitch += m_motor->m_halfPi;
  }
  if (i >= 100) {
    m_pitch = 0;
  }
}

// r clamped to 0..1 (4.12): the inner test on a copy, so that all three
// arms go into one temporary (chunk_10's CobjetMotoHumain::EngineTorque has the
// same clamp)
static inline int Clamp1(int r) {
  int s = r;

  return r < 0 ? 0 : s <= 0x1000 ? r : 0x1000;
}

/* on set in each arm (the copies' tails then cross-jump into the last's),
 * the slope shifted in place and negated in the product, the speed's
 * factor in a local of its own (docs/matching/issue-13-langimg-chunk12.md) */
/* The slope's pull along the ground's normal (front, back or both
 * wheels'), times a grip k that depends on the speed, the motor's kind and
 * flags; on the ground in race state 6, or in a mode, the slope is first
 * pushed towards level. */
void CobjetMotoHumain::GroundForce() {
  Vector3 n, t;
  int on = 0;
  int k, s, f, flat;

  m_groundLoad = 0;
  if (m_fallsWord) {
    if (m_state->m_frontDown || m_state->m_backDown) {
      on = 1;
      t.SetSum(m_frontNormal, m_rearNormal);
      n.Set(t);
      n.vy = 0;
      n.SetLength(12);
    }
  } else {
    MotoState *m = m_state;

    if (m->m_frontDown) {
      if (m->m_backDown) {
        on = 1;
        n.Copy(m_floorNormal);
      } else {
        on = 1;
        n.Copy(m_frontNormal);
      }
    } else if (m->m_backDown) {
      on = 1;
      n.Copy(m_rearNormal);
    }
  }
  if (!on) {
    return;
  }
  k = 0x62;
  if (m_frontOnSurface4 && !m_crouchRate) {
    int g;

    if (m_speed > 0x5000) {
      g = 0x400;
    } else {
      g = 0x1000 - (m_speed / 5 * 3) / 4;
    }
    k = g * k / 4096;
  }
  if (m_motorKind != MOTOR_ROAD && m_boost) {
    k = 0x93;
  }
  if (m_motorKind == MOTOR_TRIAL) {
    if (m_crouchRate > 0) {
      k = 0x93;
    }
    if (m_boost) {
      k = 0xC4;
    }
  }
  flat = 0;
  s = -n.vy;
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_FREESTYLE &&
      m_throttleHeld) {
    s += 0x1000;
    s <<= 2;
    s = Clamp1(s) - 0x1000;
    flat = 1;
  }
  if (m_crouchForced) {
    s += 0x1000;
    s <<= 2;
    s = Clamp1(s) - 0x1000;
    flat = 1;
  }
  m_groundLoad = -s * k * m_motor->m_mass / 10;
  f = k * (m_motor->m_mass << 12) / 10;
  if (flat) {
    f = m_groundLoad;
  }
  t = n;
  t.MulShift(f, 24);
  m_force += t;
}

void CobjetMotoHumain::ResetSuspension() {
  m_lastState->m_frontTravel = m_motor->m_frontRestTravel;
  m_state->m_frontTravel = m_motor->m_frontRestTravel;
  m_lastState->m_backTravel = m_motor->m_rearRestTravel;
  m_state->m_backTravel = m_motor->m_rearRestTravel;
}

/* The springs: each wheel's (front with the motion's 0x14 and 0x1C, rear with
 * 0x18 and 0x20) stiffness and damping, raised by the motor's tuning entry,
 * two thirds of it for a slow bike whose rider looks back (m_lookBlend under
 * 0x1000), into the force's y at 0x2F8; then the value at 0x554's change
 * against 0x55C pushes it too, and kind 3 bikes in the air get a push along
 * their heading. */
void CobjetMotoHumain::Springs() {
  int half = 0;
  int kind;
  MotoState *m;
  int s;

  if ((u8)(m_motorKind - MOTOR_DIRT) < 2 && m_speed <= 0x1000) {
    half = m_entry->m_rider.m_lookBlend < 0x1000;
  }
  m = m_state;
  if (m->m_frontDown) {
    Motor *mo = m_motor;
    int k = mo->m_frontStiffness;
    int d = mo->m_frontDamping;

    if (mo->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      if (mo->m_config.m_setups[mo->m_setup].m_suspension == 1) {
        k += 1000;
        d += 100;
      } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
        k += 2000;
        d += 200;
      }
    }
    if (half) {
      k = k * 2 / 3;
    }
    m_force.vy +=
        k * (mo->m_frontRestTravel - m->m_frontTravel) / 0x20000 +
        (-d * (m->m_frontTravel - m_lastState->m_frontTravel) / m_dt >> 5);
  }
  kind = m_motorKind;
  m = m_state;
  if ((s8)kind) {
    s = m_crouchRate - m_lastCrouchRate;
    if (s) {
      Motor *mo = m_motor;

      s = s * mo->m_mass / m_dt;
      if (m->m_onGround) {
        if (s < 0) {
          m_force.vy += s * 3686 / 4096;
        } else {
          int c = 0x1000;

          if (mo->m_usesSetup) {
            if ((s8)kind == MOTOR_SUPERCROSS &&
                gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
              c = 0xCCC;
            } else if (!mo->m_config.m_setups[mo->m_setup].m_suspension) {
              c = 0x1333;
            } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
              c = 0xCCC;
            }
          }
          if ((s8)m_motorKind == MOTOR_TRIAL) {
            c = 0x1000;
          }
          m_force.vy += s * c / 4096;
        }
      }
    }
    kind = m_motorKind;
    m = m_state;
    if ((s8)kind == MOTOR_TRIAL && !m->m_onGround && m_braking && s > 0) {
      Vector3 h;

      h = m_heading;
      h >>= 14;
      Vector3 w = -h;
      h.Set(w);
      h.MulFix(s << 1);
      m_force += h;
    }
  }
  m = m_state;
  if (m->m_backDown) {
    Motor *mo = m_motor;
    int k = mo->m_rearStiffness;
    int d = mo->m_rearDamping;

    if (mo->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      if (mo->m_config.m_setups[mo->m_setup].m_suspension == 1) {
        k += 1000;
        d += 100;
      } else if (mo->m_config.m_setups[mo->m_setup].m_suspension == 2) {
        k += 2000;
        d += 200;
      }
    }
    if (half) {
      k = k * 2 / 3;
    }
    m_force.vy +=
        k * (mo->m_rearRestTravel - m->m_backTravel) / 0x20000 +
        (-d * (m->m_backTravel - m_lastState->m_backTravel) / m_dt >> 5);
  }
}

/* A wheel's suspension travel (the front's with front set, else the
 * rear's) from the wheel's height: its speed limited both ways (for some
 * motors), then kept within the motor's range, the wheel moved with it. */
void CobjetMotoHumain::SuspensionTravel(int front) {
  if (front) {
    m_nextState->m_frontTravel =
        m_frontWheel.vy - m_frontGroundY + m_motor->m_frontTravelHalf;
    if (m_motorKind != MOTOR_ROAD && m_nextState->m_frontDown) {
      MotoState *s = m_nextState;
      int t = m_dt2;
      int base = m_state->m_frontTravel;
      int d = s->m_frontTravel - base;
      int q = 0x4000000 / t;
      int v = MULSHIFT(d, MULSHIFT(q, q, 13), 13);
      Motor *m = m_motor;

      if (m->m_compressRate < v) {
        s->m_frontTravel = base + MULSHIFT(m->m_compressRate, t * t, 26);
      } else if (v < -m->m_extendRate) {
        s->m_frontTravel = base + MULSHIFT(-m->m_extendRate, t * t, 26);
        m_frontWheel.vy = m_nextState->m_frontTravel + m_frontGroundY -
                          m_motor->m_frontTravelHalf;
      }
    }
    if (m_nextState->m_frontTravel < m_motor->m_frontTravelMin) {
      m_nextState->m_frontTravel = m_motor->m_frontTravelMin;
      m_frontWheel.vy = m_nextState->m_frontTravel + m_frontGroundY -
                        m_motor->m_frontTravelHalf;
    } else {
      MotoState *s = m_nextState;
      int top = m_motor->m_frontTravelRange - m_motor->m_frontTravelTopGap;

      if (top < s->m_frontTravel) {
        s->m_frontTravel = top;
      }
    }
  } else {
    m_nextState->m_backTravel =
        m_rearWheel.vy - m_rearGroundY + m_motor->m_rearTravelHalf;
    if (m_motorKind != MOTOR_ROAD && m_nextState->m_backDown) {
      MotoState *s = m_nextState;
      int t = m_dt2;
      int base = m_state->m_backTravel;
      int d = s->m_backTravel - base;
      int q = 0x4000000 / t;
      int v = MULSHIFT(d, MULSHIFT(q, q, 13), 13);
      Motor *m = m_motor;

      if (m->m_compressRate < v) {
        s->m_backTravel = base + MULSHIFT(m->m_compressRate, t * t, 26);
      } else if (v < -m->m_extendRate) {
        s->m_backTravel = base + MULSHIFT(-m->m_extendRate, t * t, 26);
        m_rearWheel.vy = m_nextState->m_backTravel + m_rearGroundY -
                         m_motor->m_rearTravelHalf;
      }
    }
    if (m_nextState->m_backTravel < m_motor->m_rearTravelMin) {
      m_nextState->m_backTravel = m_motor->m_rearTravelMin;
      m_rearWheel.vy =
          m_nextState->m_backTravel + m_rearGroundY - m_motor->m_rearTravelHalf;
    } else {
      MotoState *s = m_nextState;
      int top = m_motor->m_rearTravelRange - m_motor->m_rearTravelTopGap;

      if (top < s->m_backTravel) {
        s->m_backTravel = top;
      }
    }
  }
}

/* The old chunk_13 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-14-langimg-chunk13.md). */

/* A wheel's ground: its place g moved to p; off the surface, p at the
 * wheel's ground height y (not under 0), the normal straight up, and 0;
 * on it, p on the face (its height if f, else pushed out of it), its
 * normal, and 1. CModuleMr3::RaceEntryStep does the same inline. */
int CobjetMotoHumain::GroundAt(CollPos *g, Vector3 *p, Vector3 *n, int y,
                               int f) {
  Vector3 m, t;
  int r = 1;

  t = *p;
  if (g->Move(p) != -1) {
    p->Set(t);
    p->vy = y;
    if (y < 0) {
      p->vy = 0;
    }
    m.Set(0, 0x4000000, 0);
    r = 0;
  } else if (f) {
    p->vy = g->m_face->Height(p, &m);
  } else {
    g->m_face->PushOut(p, p, &m);
  }
  n->Set(m);
  return r;
}

/* The bike's wheels on the ground (from chunk_38): the front and back
 * contacts' points (pf, pb) and normals (nf, nb), each taken when its
 * normal points up. On a bike (not kind 3) moving or on the ground with
 * the front down, a wheelie or stoppie by the slope across the bike
 * (m_sideSlope) tilts the front point, which is then put back on the ground. On
 * kind 3, a step too high for a wheel (0x114 front, 0x118 back) bounces the
 * velocity off it, and 0x52E/0x52F hold the wheels back at a wall. Then the
 * wheels are kept within the suspension's travel (the other wheel moved
 * when one is pushed up), the middle set between them, a fall flagged
 * (0x52C/0x52D) when a wheel lands, the pitch (0x154), the ground's normal
 * under the higher wheel (m_groundNormal) and the lean's limit (0x3B0). */
void CobjetMotoHumain::GroundContacts(Vector3 *p0, Vector3 *n0, Vector3 *p1,
                                      Vector3 *n1) {
  Vector3 nf;
  Vector3 nb;
  Vector3 pf;
  Vector3 pb;
  Vector3 o254;
  Vector3 o260;
  Vector3 d;
  Vector3 e;
  Vector3 h;
  Vector3 t;
  Vector3 i;
  Vector3 j;
  Vector3 k;
  Vector3 m;
  int old24C;
  int old250;
  int fast;
  int gap;
  int st;
  int moved;

  nf = *n0;
  nf >>= 14;
  nb = *n1;
  nb >>= 14;
  pf = *p0;
  pf <<= 5;
  pb = *p1;
  pb <<= 5;
  o254 = m_frontNormal;
  o260 = m_rearNormal;
  old24C = m_frontGroundY;
  old250 = m_rearGroundY;
  if (nf.vy > 0) {
    m_frontNormal.Set(nf);
    m_frontGroundY = pf.vy;
  }
  if (nb.vy > 0) {
    m_rearNormal.Set(nb);
    m_rearGroundY = pb.vy;
  }
  m_sideSlopeOn = 0;
  m_sideSlope = 0;
  if (m_frontGroundY + m_motor->m_frontTravelHalf >= m_frontWheel.vy) {
    m_nextState->m_frontDown = 1;
  } else {
    m_nextState->m_frontDown = 0;
  }
  if (m_motorKind != MOTOR_ROAD && m_motorKind != MOTOR_TRIAL &&
      (m_throttleHeld || m_speed > 0x6000) && m_nextState->m_frontDown) {
    int s, lim, a, sign, dt, y;
    Vector3 *pt;
    Vector3 *pi;
    Vector3 *pm;

    d.SetDiff(m_frontWheel, m_lastFrontWheel);
    d >>= 5;
    e.vx = d.vz;
    e.vy = 0;
    e.vz = -d.vx;
    e.SetLength(12);
    s = e.Dot(m_frontNormal, 12);
    lim = 0x555;
    if (m_motorKind == MOTOR_DIRT) {
      lim = 0x666;
    }
    a = s >= 0 ? s : -s;
    if (a > lim) {
      // A copy of a for the limit's test and the other arm's difference, in $a3
      // as the original's (kept by OPAQUE, a workaround: CSE merges it with a),
      // made before the sign (its do { } while (0), a workaround too, keeps
      // sched1 from moving it above the copy; docs/decomp.md, "Steering that
      // stays")
      int aa = a;

      OPAQUE(aa);
      do {
        sign = 0;
      } while (0);
      if (s < 0) {
        sign = -1;
      } else if (s > 0) {
        sign = 1;
      }
      if (m_motorKind == MOTOR_DIRT) {
        if (aa < lim + 0x4CC) {
          s = (a - lim) * (lim + 0x4CC) / 1228;
          goto neg;
        }
      } else {
        s = ((aa - lim) << 12) / (0x1000 - lim);
      neg:
        if (sign < 0) {
          s = -(s >= 0 ? s : -s);
        }
      }
      h.Set(m_frontNormal);
      h.vy = 0;
      h.SetLength(12);
      t.SetDiff(m_frontWheel, m_lastFrontWheel);
      d.Set(t);
      dt = d.Dot(h, 12);
      if (dt > 0) {
        if (m_motorKind == MOTOR_DIRT) {
          s = s * 2 / 3;
        } else {
          s = s / 2;
        }
      }
      m_lastFrontOnSurface1 = m_frontOnSurface1;
      {
        int r = FrontSurface();

        a = s >= 0 ? s : -s;
        if (r == 1) {
          m_frontOnSurface1 = r;
        } else {
          m_frontOnSurface1 = 0;
        }
      }
      if (m_frontOnSurface1) {
        s = a * 3 / 2;
      } else if (m_motorKind == MOTOR_DIRT) {
        if (a > 0x666) {
          s = (a - 0x666) * 3 + 0x666;
        }
      } else if (a > 0x800) {
        s = a * 4 - 0x1800;
      }
      if (s > 0x1000) {
        s = 0x1000;
      }
      if (sign < 0 && s > 0) {
        s = -s;
      }
      m_sideSlope = s;
      {
        // The product in a local after the store, so the store is scheduled
        // after the mflo (in the quotient's bgez's delay slot) and &i after the
        // division
        int q = (dt >= 0 ? dt : -dt) * (s >= 0 ? s : -s) / 4096;

        pi = &i;
        pt = &t;
        pi->SetMul(q, h);
      }
      pt->SetDiv(*pi, 0x1000);
      pi->SetSum(m_frontWheel, *pt);
      m_frontWheel.Set(i);
      j = m_frontWheel;
      j >>= 5;
      if (GroundAt((CollPos *)m_frontColl, &j, &k, m_frontGroundY, 1)) {
        nf.Set(k);
        nf >>= 14;
        m_frontNormal.Set(nf);
        pf.Set(j);
        pf <<= 5;
        m_frontGroundY = pf.vy;
        if (m_motorKind != MOTOR_DIRT) {
          m_frontWheel.vy = pf.vy;
        }
      }
      y = m_nextState->m_pos.vy;
      pm = &m;
      Vector3 l = m_rearWheel + m_frontWheel;
      pm->SetDiv(l, 2);
      m_nextState->m_pos.Set(m);
      if (m_motorKind == MOTOR_DIRT) {
        m_nextState->m_pos.vy = y;
      }
      m_sideSlopeOn = 1;
    }
  }
  {
    int f114;
    int f118;

    f114 = 0;
    f118 = 0;
    d = m_frontWheel;
    e = m_rearWheel;
    if (m_frontGroundY + m_motor->m_frontTravelHalf >= m_frontWheel.vy) {
      m_nextState->m_frontDown = 1;
    } else {
      m_nextState->m_frontDown = 0;
    }
    if (m_rearGroundY + m_motor->m_rearTravelHalf >= m_rearWheel.vy) {
      m_nextState->m_backDown = 1;
    } else {
      m_nextState->m_backDown = 0;
    }
    if (m_motorKind == MOTOR_TRIAL) {
      fast = 0;
      gap = 0;
      st = m_speed * m_dt / 4096;
      st <<= 5;
      if (m_frontNormal.vy < 0xAAA) {
        int sp = ForwardSpeed(0);

        if (sp > 0) {
          int lo = m_frontWheel.vy;
          int top = st * 4;

          if (lo < old24C) {
            lo = old24C;
          }
          gap = m_frontGroundY - lo;
          if (m_boostButton) {
            top = st << 6;
          }
          if (m_frontNormal.vy < 0x555 && gap > 0x4000) {
            f114 = 1;
          } else if ((sp > 0x7FFF || !m_nextState->m_backDown) &&
                     (gap > 0x10000 || gap > top)) {
            f114 = 1;
          }
        }
      } else {
        int g = m_frontGroundY - m_frontWheel.vy;

        if (ForwardSpeed(0) > 0x1000 && g > 0x10000 && st * 2 < g &&
            !m_falls[3]) {
          f114 = 1;
          fast = 1;
        }
      }
      if (!f114) {
        if (gap > 0x10000) {
          int lo = m_frontWheel.vy;

          if (lo < old24C) {
            lo = old24C;
          }
          m_frontGroundY = lo + 0x10000;
        }
      }
      if (f114) {
        if (m_nextState->m_backDown) {
          Vector3 *pt = &t;
          Vector3 *ph = &h;

          m_frontGroundY = old24C;
          m_frontWheel.Set(m_lastFrontWheel);
          m_placedFrontWheel.Set(m_frontWheel);
          m_nextState->m_pos.vy += st;
          pt->SetDiff(m_frontWheel, m_nextState->m_pos);
          ph->SetDiff(m_nextState->m_pos, *pt);
          m_rearWheel.Set(h);
          m_pitchTorque.vx += st / 3;
          t.SetNeg(m_velocity);
          h.SetDiv(t, 2);
          m_velocity.Set(h);
          if (ForwardSpeed(0) < 0x4000) {
            h.SetMul(-4, m_heading);
            m_velocity.Set(h);
            m_velocity >>= 9;
          }
        } else {
          int dd;

          if (old24C < m_frontGroundY) {
            m_frontGroundY = old24C;
          }
          if (fast || (dd = m_frontNormal.Dot(m_velocity, 12)) > 0) {
            m_velocity.vx = -m_velocity.vx / 2;
            m_velocity.vz = -m_velocity.vz / 2;
          } else {
            /* &t and &i in registers of their own before the
             * second call, &t in $s3: the bike's pointer then
             * skips it */
            Vector3 *pt;
            Vector3 *pi;

            h = m_frontNormal;
            h.MulFix(dd);
            pt = &t;
            pi = &i;
            j.SetMul(3, h);
            pi->SetDiv(j, 2);
            pt->SetDiff(m_velocity, *pi);
            m_velocity.Set(t);
          }
        }
        UpdateSpeed();
        m_falls[2] = 0;
      }
      fast = 0;
      if (m_rearNormal.vy < 0x555) {
        int s0;

        h = m_heading;
        h.vy = 0;
        t = m_velocity;
        t.vy = 0;
        s0 = m_rearNormal.Dot(m_heading, 26);
        if (h.Dot(t, 26) < 0 && s0 > 0) {
          f118 = 0;
          if (m_rearGroundY - m_rearWheel.vy > 0x1000) {
            f118 = 1;
          }
        }
      } else {
        int g = m_rearGroundY - m_rearWheel.vy;

        if (ForwardSpeed(0) < -0x1000 && g > 0x10000 && st * 2 < g &&
            !m_falls[2]) {
          f118 = 1;
          fast = 1;
        }
      }
      if (f118 && !f114) {
        int dd;

        if (fast || (dd = m_rearNormal.Dot(m_velocity, 12)) > 0) {
          h.vx = -m_velocity.vx / 2;
          h.vy = m_velocity.vy;
          h.vz = -m_velocity.vz / 2;
        } else {
          Vector3 *pi;
          Vector3 *pj;

          t = m_rearNormal;
          t.MulFix(dd);
          pi = &i;
          pj = &j;
          k.SetMul(3, t);
          pj->SetDiv(k, 2);
          pi->SetDiff(m_velocity, *pj);
          h.Set(i);
        }
        if (m_nextState->m_frontDown) {
          m_velocity.Set(h);
          m_velocity.ScaleToLength(0x10000, 24);
        } else {
          m_velocity.Set(h);
        }
        UpdateSpeed();
        if (m_speed < 0x800) {
          m_velocity.ScaleToLength(0x10000, 24);
          UpdateSpeed();
        }
      }
      if (m_frontNormal.vy < 0x400) {
        int s0 = m_frontNormal.Dot(m_heading, 26);
        int sp = ForwardSpeed(0);

        if (s0 > 0 && (sp > 0 || m_falls[2])) {
          if (m_state->m_onGround) {
            m_falls[2] = 1;
          }
        } else {
          m_falls[2] = 0;
        }
      } else if (m_falls[2] && m_frontWheel.vy <= m_frontGroundY &&
                 m_frontGroundY - 0xAAAA < m_frontWheel.vy) {
        m_falls[2] = 0;
      }
      if (m_rearNormal.vy < 0x400) {
        if (m_rearNormal.Dot(m_heading, 26) < 0) {
          int sp = ForwardSpeed(0);

          if (m_state->m_onGround && sp < 0x1000 && sp >= -0x1FFF) {
            m_falls[3] = 1;
          }
        } else {
          m_falls[3] = 0;
        }
      } else if (m_falls[3] && m_rearWheel.vy <= m_rearGroundY &&
                 m_rearGroundY - 0xAAAA < m_rearWheel.vy) {
        m_falls[3] = 0;
      }
      if (m_falls[2] && old24C < m_frontGroundY) {
        m_frontGroundY = old24C;
        m_frontNormal.Set(o254);
        if (ForwardSpeed(0) > 0 && m_frontWheel.vy < m_rearWheel.vy) {
          h.SetDiff(m_lastFrontWheel, m_frontWheel);
          h.vy = 0;
          if (m_frontNormal.Dot(h, 17) > 0) {
            m_frontWheel += h;
            m_state->m_pos += h;
            m_rearWheel += h;
          }
        }
      }
      if (m_falls[3] && old250 < m_rearGroundY) {
        m_rearGroundY = old250;
        m_rearNormal.Set(o260);
        if (m_frontWheel.vy > m_rearWheel.vy) {
          h.SetDiff(m_lastRearWheel, m_rearWheel);
          h.vy = 0;
          if (m_rearNormal.Dot(h, 17) > 0) {
            m_frontWheel += h;
            m_state->m_pos += h;
            m_rearWheel += h;
          }
        }
      }
    }
    SuspensionTravel(1);
    moved = 0;
    {
      Motor *mo = m_motor;
      int y = m_frontGroundY;
      int g = m_frontWheel.vy;
      int top = mo->m_frontTravelMin + y - mo->m_frontTravelHalf;

      if (top >= g) {
        m_frontWheel.vy = top;
        m_nextState->m_frontDown = 1;
        if (m_motorKind != MOTOR_ROAD) {
          // the front wheel read first, as the original loads it
          int fy = m_frontWheel.vy;
          int mid = m_nextState->m_pos.vy;
          int o = m_rearWheel.vy;

          m_rearWheel.vy = mid - (fy - mid);
          if (o < m_rearWheel.vy) {
            m_rearWheel.vy = o;
          } else {
            moved = 1;
          }
        }
      } else if (y + mo->m_frontTravelHalf - mo->m_frontTravelTopGap >= g) {
        m_nextState->m_frontDown = 1;
      } else {
        m_nextState->m_frontDown = 0;
      }
    }
    if (m_rearGroundY + m_motor->m_rearTravelHalf >= m_rearWheel.vy) {
      m_nextState->m_backDown = 1;
    } else {
      m_nextState->m_backDown = 0;
    }
    SuspensionTravel(0);
    {
      Motor *mo = m_motor;
      int y = m_rearGroundY;
      int g = m_rearWheel.vy;
      int top = mo->m_rearTravelMin;
      top += y;
      top -= mo->m_rearTravelHalf;

      if (top >= g) {
        m_rearWheel.vy = top;
        m_nextState->m_backDown = 1;
        if (m_motorKind != MOTOR_ROAD) {

          if (!m_nextState->m_frontDown) {
            int up = m_velocity.vy > -0x20000;

            if (!m_lastState->m_onGround && m_airTime > 200) {
              up = 0;
            }
            if (m_braking) {
              up = 0;
            }
            if (up) {
              int dy = m_rearWheel.vy - e.vy;

              if (dy > 0) {
                m_nextState->m_pos.vy += dy;
                m_frontWheel.vy += dy;
              }
            } else {
              int o = m_frontWheel.vy;
              int n = m_nextState->m_pos.vy +
                      (m_nextState->m_pos.vy - m_rearWheel.vy);

              m_frontWheel.vy = n;
              if (o < n) {
                m_frontWheel.vy = o;
              } else {
                Motor *m2 = m_motor;
                int y2 = m_frontGroundY;
                int t2 = m2->m_frontTravelMin + y2 - m2->m_frontTravelHalf;

                moved = 1;
                if (t2 >= n) {
                  m_frontWheel.vy = t2;
                  m_nextState->m_frontDown = 1;
                } else if (y2 + m2->m_frontTravelHalf -
                               m2->m_frontTravelTopGap >=
                           n) {
                  m_nextState->m_frontDown = 1;
                } else {
                  m_nextState->m_frontDown = 0;
                }
              }
            }
          }
        }
      } else if (y + mo->m_rearTravelHalf - mo->m_rearTravelTopGap >= g) {
        m_nextState->m_backDown = 1;
      } else {
        m_nextState->m_backDown = 0;
      }
    }
    if (!m_landingFalls) {
      if (m_motorKind == MOTOR_TRIAL) {
        if (!f114) {
          int dy =
              (m_rearWheel.vy + m_frontWheel.vy) / 2 - m_nextState->m_pos.vy;

          if (dy >= 0) {
            m_nextState->m_pos.vy += dy;
          }
        }
      } else if (m_nextState->m_backDown || m_nextState->m_frontDown) {
        m_nextState->m_pos.vy = (m_rearWheel.vy + m_frontWheel.vy) / 2;
      }
    } else if (m_falls[0] && m_nextState->m_frontDown) {
      m_entry->m_crashAsk = RaceEntry::CRASH_FRONT_WHEEL;
      m_falls[0] = 0;
      m_falls[2] = 0;
      m_falls[3] = 0;
    } else if (m_falls[1] && m_nextState->m_backDown) {
      m_entry->m_crashAsk = RaceEntry::CRASH_BACK_WHEEL;
      m_falls[1] = 0;
      m_falls[2] = 0;
      m_falls[3] = 0;
    }
    {
      int len;

      h.SetDiff(m_frontWheel, m_rearWheel);
      h.vy = m_frontGroundY - m_rearGroundY;
      h >>= 5;
      len = h.Length();
      if (len > 0 && (m_nextState->m_backDown || m_nextState->m_frontDown)) {
        m_groundPitch = -(((m_frontGroundY - m_rearGroundY) >> 5 << 12) / len);
      } else {
        m_groundPitch = 0;
      }
    }
    if (m_frontNormal.vy < m_rearNormal.vy) {
      m_groundNormal.Set(m_frontNormal);
    } else {
      m_groundNormal.Set(m_rearNormal);
    }
    if (m_motorKind != MOTOR_ROAD && moved) {
      int a;

      i.SetDiff(m_frontWheel, m_rearWheel);
      t.Set(i);
      t.SetLength(17);
      t.vy >>= 5;
      a = -t.vy;
      {
        int v = a < -0xE66 ? -0xE66 : a > 0xE66 ? 0xE66 : a;

        m_pitch = v;
      }
    }
  }
}

/* On both wheels (CobjetMotoHumain::Landing): a velocity v going into the
 * ground (of normal n) turned along it, by k of the difference (the
 * suspension's share, all of it in some cases), less a margin by the motor's
 * kind and setup; its length kept if it grew (or if f), and cut at speed by the
 * motor's m_168. 1 when it changed. */
int CobjetMotoHumain::FollowGround(Vector3 *v, Vector3 n, int k, int f) {
  int r;
  int dot = v->Dot(n, 12);

  r = 0;
  if (dot < 0) {
    int len = v->ExactLength();
    int h = 0;
    int y, d;
    int lim, kind, div;

    if (n.vy) {
      h = -MathShlDiv(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12,
                      n.vy);
    }
    y = v->vy;
    d = h - y;
    if (gRace->m_race->m_settings->m_discipline ==
        RaceSettings::DISCIPLINE_FREESTYLE) {
      if (d > 0x10000) {
        d -= 0x10000;
      } else {
        d = 0;
      }
      if (m_groundTime >= 200) {
        if (n.vy >= 0xFC1) {
          k = 0x200;
        } else {
          k = 0x1000;
        }
      } else {
        k = 0x200;
      }
    }
    kind = m_motorKind;
    if (kind == MOTOR_DIRT) {
      k = 0x1000;
      lim = 8;
      div = 8;
      if (m_motor->m_usesSetup) {
        int g = m_motor->m_config.m_setups[m_motor->m_setup].m_suspension;

        if (g == 0) {
          lim = 6;
        } else if (g == 1) {
          lim = 8;
          div = 7;
        } else if (g == 2) {
          lim = 10;
          div = 6;
        }
      }
      if (d > lim << 17) {
        d -= lim << 17;
      } else {
        d /= div;
      }
    } else if (kind == MOTOR_TRIAL) {
      k = 0x1000;
      if (d > 0x100000) {
        d -= 0x100000;
      } else {
        d /= 16;
      }
    }
    if (d) {
      if (k != 0x1000) {
        d = MULSHIFT(d, k, 12);
      }
      if (d) {
        int big, l;

        r = 1;
        v->vy = y + d;
        l = v->ExactLength();
        big = l ? (f || l > len + 0x2000) : 0;
        if (big) {
          v->ScaleToLength(len, 24);
          if (m_speed > 0x5000) {
            int t = d >> 5;

            t = 0x1000 - t / m_motor->m_dropLoss;

            if (t < 0xC00) {
              t = 0xC00;
            }
            {
              int vy = v->vy;

              v->MulFix(t);
              v->vy = vy;
            }
          }
        }
      }
    }
  }
  return r;
}

/* The same on one wheel: v's vertical part eased towards the ground's
 * plane, by less off the road. 1 when it changed. */
int CobjetMotoHumain::FollowGround1(Vector3 *v, Vector3 n) {
  int r = 0;
  int len, d;

  if (v->Dot(n, 17)) {
    len = v->ExactLength();
    d = 0;
    if (n.vy) {
      d = -MathShlDiv(MULSHIFT(v->vx, n.vx, 12) + MULSHIFT(v->vz, n.vz, 12), 12,
                      n.vy);
    }
    d -= v->vy;
    if (m_offRoad) {
      d /= 16;
    } else if (d > 0) {
      if (d > 0x100000) {
        d -= 0x100000;
      } else if (d > 0x10000) {
        d /= 5;
      } else {
        d >>= 6;
      }
    } else if (d < -0x60000) {
      d = -0x60000;
    } else if (d < -0x10000) {
      d /= 2;
    } else {
      d /= 64;
    }
    if (d) {
      v->vy += d;
      if (v->ExactLength() > 0x20000) {
        v->ScaleToLength(len, 25);
      }
      r = 1;
    }
  }
  return r;
}

// The rate's old value saved before the rate is computed: with the store in
// between, the channel's value is read again after its test, as the original.
void CobjetMotoHumain::CrouchStep(int a, int c) {
  if (m_motorKind != MOTOR_ROAD) {
    int old, on, s;
    u8 k;

    m_crouch.m_rate = 0x428;
    m_crouch.m_lead = 0x249;
    on = (m_state->m_buttons & MotoState::BUTTON_DOWN) != 0;
    old = m_crouch.m_value;
    if (on && c && a < 63) {
      on = 0;
    }
    k = m_motorKind;
    if ((u32)(k - MOTOR_DIRT) < 2 && m_braking) { // the dirt bikes
      if (m_frontNormal.vy < 0xF80 || m_rearNormal.vy < 0xF80) {
        m_crouchForced = 1;
      }
      if ((s8)k == MOTOR_DIRT && m_speed <= 0xEFFF) {
        m_crouchForced = 0;
      }
    }
    if (m_crouchForced) {
      on = 1;
    }
    if (m_state->m_onGround) {
      if (on && (!m_crouchState ||
                 (m_crouchState == CROUCH_RISING && m_crouchRate > 0 &&
                  m_crouchRate - m_lastCrouchRate < 0))) {
        m_crouchState = CROUCH_GOING_DOWN;
      }
      if (m_crouchState == CROUCH_GOING_DOWN) {
        if (on) {
          if (m_crouchForced && m_speed <= 0x7FFF) {
            m_crouchState = CROUCH_RISING_SLOW;
            m_crouchForced = 0;
          } else {
            m_crouch.m_lead = 0x400;
            m_crouch.m_rate = 0x451;
            m_crouch.m_target = 0;
            m_crouch.Step(m_frameMs);
          }
          if (m_crouchForced && m_crouch.m_value < 33) {
            m_crouch.m_value = 0;
            m_crouchState = CROUCH_RISING;
            m_crouchForced = 0;
          }
        } else {
          m_crouchState = CROUCH_RISING;
        }
      }
      if (m_crouchState == CROUCH_RISING_SLOW) {
        m_crouch.m_lead = 0x100;
        m_crouch.m_rate = 0x333;
        m_crouch.m_target = 0x1000;
        m_crouch.Step(m_frameMs);
      } else if (m_crouchState == CROUCH_RISING) {
        m_crouch.m_lead = 0x400;
        m_crouch.m_rate = 0x451;
        m_crouch.m_target = 0x1000;
        m_crouch.Step(m_frameMs);
      }
    } else {
      m_crouch.m_lead = 0x400;
      m_crouch.m_rate = 0x451;
      m_crouchState = CROUCH_RISING;
      m_crouch.m_target = 0x1000;
      m_crouch.Step(m_frameMs);
    }
    if ((u32)(m_crouchState - 2) < 2 && m_crouch.m_value > 0xFE0) {
      m_crouch.m_value = 0x1000;
      m_crouchState = CROUCH_UP;
    }
    m_lastCrouchRate = m_crouchRate;
    s = ((m_crouch.m_value - old) << 12) / m_dt;
    m_crouchRate = s;
    if (m_state->m_onGround) {
      m_flatTakeoff = 0;
      if (!m_nextState->m_onGround) {
        if (s) {
          m_takeoffCrouchRate = s;
        } else if (m_motorKind == MOTOR_SUPERCROSS) {
          m_flatTakeoff = 1;
        }
        m_crouchForced = 0;
      }
    }
  }
}

/* The old chunk_14 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-15-langimg-chunk14.md). */

// Small values (within 1310) cut to 0
static inline int DeadZone(int x) { return x < -1310 ? x : x < 1311 ? 0 : x; }

/* A landing's speed gained or lost, v (m/s in 4.12, below 0 lost), shown
 * on the bike's screen as "+n" in green or "-n" in red, in the units
 * chosen, when it's big enough (not in some modes), for the bike's race entry
 * (its index in the race, its screen's). */
void RaceEntry::ShowLandingSpeed(int v) {
  CModuleMr3 *g = gRace;
  int k = m_index;

  if (!g->m_replaying && gGameState.m_mode != GameState::MODE_TRIAL &&
      gGameState.m_mode && g && k != -1) {
    char sign = '+';
    int col = 0xFF00;
    int n;

    if (v < 0) {
      v = -v;
      col = 0xFF;
      sign = '-';
    }
    gTextWork[0] = sign;
    n = SpeedInUnits(v);
    // km/h or mph, read through gGameStatePtr (as the original: a load, not a
    // la)
    if (((GameState *)gGameStatePtr)->m_settings.m_speedUnits) {
      if (n < 6) {
        return;
      }
      sprintf(&gTextWork[1], "%d KMH", n);
    } else if (n >= 4) {
      sprintf(&gTextWork[1], "%d MPH", n);
    }
    if (n >= 6) {
      HudText *t;

      gHudVisibleList->RemoveId(k + 1);
      t = gHudVisibleList->AddText(gRace->m_hudScreen[k], gTextWork, 0x800000,
                                   0x38, col, k + 1);
      if (t) {
        t->m_font = 18;
        t->m_align = Font::ANCHOR_X_MIDDLE;
        t->m_life = 2000;
        t->m_mask = 2;
      }
    }
  }
}

/* The bike's state on the ground stepped: its landing measured (the
 * fall's slope m_takeoffSlope, the shake at 0x5E), whether it crashes (0x187
 * of its owner: -1 or -2), the lean at 0x42A from the landing's slope,
 * then CobjetMotoHumain::CrouchStep, and on the ground the suspension's grip
 * handed to CobjetMotoHumain::FollowGround (on both wheels) or
 * CobjetMotoHumain::FollowGround1 (on one). The wheels' fractions: the first in
 * a variable of its own (q, so that it stays local to the block) and each
 * divisor in its own (t, u). The m_58 == 2 test's constant is a local set just
 * before the velocity's address (v): it is then loaded ahead of m_58 and gets
 * the original's $a1, and v stays right after the second division (the
 * halving's sra goes in the test's delay slot). The second argument is copied
 * into a local for CobjetMotoHumain::CrouchStep (the two arguments' saved
 * registers come out as the original's). The second normal's sum is in a block
 * of its own, so its address is taken after the call (an inline's parameter
 * would be computed before it and kept in $s0), with an unused vector before it
 * so that it lands at 0x40, past the 0x30 the argument copy for
 * CobjetMotoHumain::FollowGround1 takes again. */
void CobjetMotoHumain::Landing(int a1, int a2) {
  Vector3 n;
  MotoState *m, *m2;
  Motor *mo;
  int c2 = a2;

  if (m_motorKind == MOTOR_ROAD) {
    int s;

    if ((s = FrontSurface()) < 4 && s > 0) {
      if (m_sinceRoad < 301) {
        m_briefOffRoad = 1;
      } else {
        m_briefOffRoad = 0;
      }
    } else if (m_state->m_onGround) {
      if (m_briefOffRoad && m_looseGroundTime) {
        m_looseGroundTime = 300;
      }
      m_sinceRoad = 0;
      m_briefOffRoad = 0;
    }
    if (m_speed < m_topSpeed / 3) {
      m_briefOffRoad = 0;
    }
    m_sinceRoad += m_frameMs;
  }
  m = m_nextState;
  m_unused144 = 0;
  if (m->m_frontDown && m->m_backDown) {
    m->m_onGround = 1;
  } else if (m->m_frontDown || m->m_backDown) {
    m->m_onGround = 1;
  } else {
    m->m_onGround = 0;
  }
  if (!m_nextState->m_onGround) {
    if (m_state->m_onGround && m_lastState->m_onGround) {
      m_airTime = 0;
    }
    m_airTime += m_frameMs;
    if (!m_nextState->m_onGround) {
      goto done;
    }
  }
  {
    int on = 0;
    int fall = RaceEntry::CRASH_FRONT_WHEEL;
    int lim3;

    if (!m_state->m_onGround) {
      m_inAir = 1;
      m_touchdownTime = 0;
      m_groundTime = 0;
      if (m_speed) {
        m_takeoffSlope = ((m_velocity.vy >> 5) << 12) / m_speed;
      } else {
        m_takeoffSlope = 0;
      }
      if (m_motorKind != MOTOR_ROAD) {
        m_takeoffPitch = m_lastPitch;
        if (m_takeoffPitch < -0xE66 && m_velocity.vy < -0xA0000 &&
            m_airTime > 300) {
          on = 1;
          fall = RaceEntry::CRASH_BACK_WHEEL;
        }
      }
    }
    if (m_inAir && m_nextState->m_frontDown && m_nextState->m_backDown) {
      int x;
      u8 kind;

      m_inAir = 0;
      m_groundTime = 0;
      if (m_airTime > 200) {
        m_landed = 1;
      }
      x = abs(m_takeoffSlope) * (m_speed / 4096) / 8 * 255 / 4096;
      if (x > 255) {
        x = 255;
      }
      m_landVolume = x;
      kind = m_motorKind;
      m_landingBoost = 0;
      m_landingJolt = 0;
      m_landingLoss = 0;
      if (m_motorKind != MOTOR_ROAD && m_motorKind != MOTOR_TRIAL) {
        int d = m_pitch - m_takeoffPitch;
        int t = m_touchdownTime + m_frameMs;
        int r = d * 1000 / t;
        int lim2;

        int lim = 15000;

        if (!gGameState.m_difficulty) {
          lim = 27000;
        }
        Motor *mo1 = m_motor;

        if (mo1->m_usesSetup &&
            !mo1->m_config.m_setups[mo1->m_setup].m_suspension) {
          lim += 10000;
          d -= d / 5;
        }
        if ((s8)kind == MOTOR_DIRT) {
          lim += 12000;
        }
        if (abs(r) > lim || d < -0xE10) {
          on = 1;
          fall = RaceEntry::CRASH_FRONT_WHEEL;
        } else if (d > 0xA28) {
          on = 1;
          fall = RaceEntry::CRASH_BACK_WHEEL;
        }
        if (!on) {

          Vector3 sum = m_frontNormal + m_rearNormal;
          n.Set(sum);
          n.SetLength(12);
          if (n.vy > 0xFE0 && abs(m_frontGroundY - m_rearGroundY) < 0x4000) {
            int ad = abs(d);

            if (ad > 400) {
              int dv = 0xC80;

              if (d > 0) {
                dv = 0x898;
              }
              m_landingLoss = ((ad - 400) << 11) / dv;
              m_landingLoss = m_landingLoss < 0       ? 0
                              : m_landingLoss > 0x800 ? 0x800
                                                      : m_landingLoss;
            }
          } else if (m_pitch > 0 || m_frontGroundY < m_rearGroundY) {
            if (m_throttleHeld && m_airTime > 200) {
              m_landingLoss = -abs(m_pitch);
              m_landingLoss = m_landingLoss < -0x1000 ? -0x1000
                              : m_landingLoss > 0     ? 0
                                                      : m_landingLoss;
            }
          } else if (m_pitch < 0 && m_airTime > 200) {
            int t = m_takeoffSlope + m_pitch;

            m_landingLoss = abs(t) / 2 + abs(d * t / 2) / 4096;
            m_landingLoss = m_landingLoss < 0       ? 0
                            : m_landingLoss > 0x800 ? 0x800
                                                    : m_landingLoss;
          }
          if (m_motorKind == MOTOR_DIRT) {
            m_landingLoss /= 8;
          }
          if (m_landingLoss < 0) {
            m_landingBoost = -m_landingLoss * 2;
          } else {
            m_landingJolt = m_landingLoss * 2;
          }
        }
        lim2 = 1000;
        if (m_speed) {
          lim2 = 6000 / m_speed / 4096;
        }
        lim2 = lim2 < 180 ? 180 : lim2 > 1000 ? 1000 : lim2;
        if (m_airTime < lim2) {
          on = 0;
        }
      }
      if (gRace->m_race->m_settings->m_discipline ==
              RaceSettings::DISCIPLINE_TRIAL &&
          (m_frontWheel.vy < 0x3333 || m_rearWheel.vy < 0x3333) &&
          m_airTime > 180) {
        on = 1;
        fall = m_velocity.Dot(m_heading, 26) > 0 ? RaceEntry::CRASH_FRONT_WHEEL
                                                 : RaceEntry::CRASH_BACK_WHEEL;
        if (!m_surface6Armed || (FrontSurface() != 6 && RearSurface() != 6) ||
            m_entry->PathDone()) {
          on = 0;
        }
      }
    }
    lim3 = m_motorKind == MOTOR_TRIAL ? 2000 : 3000;
    if (on) {
      if ((u32)m_sinceCrash < (u32)lim3) {
        on = 0;
      }
      if (on) {
        m_inAir = 0;
        m_groundTime = 0;
        ((SVector *)&n)->Zero();
        m_entry->m_crashAsk = fall;
      }
    }
    if (m_inAir) {
      m_touchdownTime += m_frameMs;
    } else {
      m_groundTime += m_frameMs;
      if (m_groundTime < 0) {
        m_groundTime = 0;
      }
    }
  }
done:
  CrouchStep(a1, c2);
  m2 = m_nextState;
  if (m2->m_frontDown && m2->m_backDown) {
    if (m_motorKind != MOTOR_ROAD) {
      Vector3 *v;
      int h, f, g, r, t, q, u;

      {
        Vector3 unused UNUSED;

        Vector3 s = m_frontNormal + m_rearNormal;
        n.Set(s);
      }
      n.SetLength(12);
      mo = m_motor;
      t = mo->m_frontTravelRange - mo->m_frontTravelTopGap -
          mo->m_frontTravelMin;
      q = ((m_nextState->m_frontTravel - mo->m_frontTravelMin) << 12) / t;
      u = mo->m_rearTravelRange - mo->m_rearTravelTopGap - mo->m_rearTravelMin;
      r = ((m_nextState->m_backTravel - mo->m_rearTravelMin) << 12) / u;
      int supercross = MOTOR_SUPERCROSS; // in a register, as the original
      v = &m_velocity;
      q = 0x1000 - q;
      r = 0x1000 - r;
      h = (r + q) / 2;
      if (m_motorKind == supercross) {
        g = 0x1000;
        if (mo->m_usesSetup) {
          if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
            g = 0x4CC;
          } else {
            int e = mo->m_config.m_setups[mo->m_setup].m_suspension;

            if (!e) {
              g = 0x800;
            } else if (e == 1) {
              g = 0x666;
            } else {
              g = 0x4CC;
            }
          }
        }
        if (m_speed < 0x6000 || h < 0xC00) {
          h = 0;
        } else {
          h = (h - 0xC00) * 4;
          if (g < h) {
            h = g;
          }
        }
      } else {
        h += 0x800;
        h = h < 0 ? 0 : h > 0x1000 ? 0x1000 : h;
        if (m_groundTime < 200 || n.vy > 0xF80) {
          h = 0x80;
        }
      }
      if (m_crouchForced && h > 0xAAA) {
        h = 0xAAA;
      }
      f = h < 0 ? 0 : h > 0x1000 ? 0x1000 : h;
      if (FollowGround(v, n, f, 0)) {
        UpdateSpeed();
      }
      if (m_groundTime < 400 && !m_entry->m_crashAsk) {
        int a, t;

        if (m_airBraked && m_speed) {
          m_airBraked = 0;
          m_landingLoss -= 0x1666000 / m_speed;
        }
        a = m_landingLoss;
        if (a <= 0) {
          t = m_speed * -a / 4096;
          if (t >= 2) {
            m_entry->ShowLandingSpeed(t);
          }
        } else {
          t = m_speed * a / 4096;
          if (t >= 3) {
            m_entry->ShowLandingSpeed(-t);
          }
        }
        if (m_landingLoss) {
          v->MulFix(0x1000 - m_landingLoss);
          m_landingLoss = 0;
          UpdateSpeed();
        }
      } else {
        m_landingLoss = 0;
      }
    } else if (m_speed > 0) {
      Vector3 *p = &m_frontNormal;
      Vector3 *v = &m_velocity;
      int d = p->Dot(*v, 17);
      Vector3 *q = &m_rearNormal;

      if (q->Dot(*v, 17) < d) {
        n.Set(*p);
      } else {
        n.Set(*q);
      }
      if (FollowGround1(v, n)) {
        UpdateSpeed();
      }
    }
  }
  m_floorNormal.Set(m_groundNormal);
}

void CobjetMotoHumain::UpdateSpeed() {
  Vector3 *v;

  m_velocity.vx = DeadZone(m_velocity.vx);
  m_velocity.vy = DeadZone(m_velocity.vy);
  m_velocity.vz = DeadZone(m_velocity.vz);
  v = &m_velocity;
  m_speed = v->Length() >> 5;
  if ((m_lastState->m_onGround || m_state->m_onGround) &&
      m_topSpeed < m_speed) {
    m_speed = m_topSpeed;
    v->ScaleToLength(abs(m_topSpeed << 5), 24);
  }
  if (m_speed) {
    m_fwdSpeedValid = 0;
  } else {
    SetForwardSpeed(0);
    m_fwdSpeedValid = 1;
    m_velocity.Zero();
  }
}

int CobjetMotoHumain::ForwardSpeed(MotoState *m) {
  Vector3 h, n;
  int d;

  if (!m) {
    if (m_fwdSpeedValid) {
      return m_fwdSpeed;
    }
    m = m_state;
  }
  if (!m_speed) {
    m_fwdSpeedValid = 1;
    return 0;
  }
  h = m_forward;
  h >>= 14;
  if (m->m_onGround) {
    if (m->m_backDown) {
      n.Set(m_rearNormal);
    } else if (m->m_frontDown) {
      n.Set(m_frontNormal);
    }
    h.PlaneY(n);
    h.SetExactLength(12);
  }
  m_fwdSpeed = d = m_velocity.Dot(h, 12) >> 5;
  m_fwdSpeedValid = 1;
  if (m_speed < abs(d)) {
    if (d < 0) {
      m_fwdSpeed = -m_speed;
    } else {
      m_fwdSpeed = m_speed;
    }
  }
  return m_fwdSpeed;
}

void CobjetMotoHumain::SetForwardSpeed(int v) { m_fwdSpeed = v; }

void CobjetMotoHumain::SteerHeading() {
  m_steerHeading.Set(m_heading);
  if ((u32)((u8)m_motorKind - MOTOR_DIRT) < 2 && m_steerAngle) {
    m_steerHeading.TurnSide(26, m_steerAngle, 12);
  }
}

// The two axes the velocity is split on (CobjetMotoHumain::VelocityStep, which
// takes their cross product for the third): for the dirt and supercross bikes
// the heading and the up across it, otherwise m_forward and m_up
void CobjetMotoHumain::GroundAxes(Vector3 *forward, Vector3 *up) {
  if ((u32)((u8)m_motorKind - MOTOR_DIRT) < 2) {
    Vector3 heading, otherSide, side;
    Vector3 *sidePtr = &side;
    Vector3 *otherSidePtr = &otherSide;

    heading = m_heading;
    forward->Set(heading);
    sidePtr->SetPerpY(*forward);
    otherSidePtr->SetNeg(*sidePtr);
    otherSidePtr->SetExactLength(26);
    sidePtr->SetCrossShiftCall(*otherSidePtr, *forward, 26);
    up->Set(side);
    up->SetExactLength(26);
  } else {
    forward->Set(m_forward);
    up->Set(m_up);
  }
}

/* The value brought towards 0 by drag, scaled by how far the heading's side is
 * from the wheels' normals' sum (their dot product); past 0 it stops there.
 * Each new value is stored and tested in one statement (`damped = *value =
 * ...`), as the original keeps it in one register. */
void CobjetMotoHumain::SlopeDamp(int *value, int drag) {
  Vector3 side;
  int dot, old, damped;

  side.vy = 0;
  side.vx = m_heading.vz;
  side.vz = -m_heading.vx;
  Vector3 normal = m_frontNormal + m_rearNormal;
  normal.SetLength(12);
  dot = side.Dot(normal, 26);
  old = *value;
  if (old > 0) {
    if (dot >= 0) {
      damped = *value = old - MULSHIFT(abs(drag), ONE - dot / 2, 12);
      if (damped < 0) {
        *value = 0;
      }
    } else {
      damped = *value = old - abs(drag);
      if (damped < 0) {
        *value = 0;
      }
      if (*value) {
        *value -= MULSHIFT(*value, dot * dot / ONE, 12);
      }
    }
  } else if (old < 0) {
    if (dot <= 0) {
      damped = *value = old + MULSHIFT(abs(drag), dot / 2 + ONE, 12);
      if (damped > 0) {
        *value = 0;
      }
    } else {
      damped = *value = old + abs(drag);
      if (damped > 0) {
        *value = 0;
      }
      if (*value) {
        *value -= MULSHIFT(*value, dot * dot / ONE, 12);
      }
    }
  }
}

/* The bike's velocity (0x2A0) stepped: the force (m_force) added (scaled
 * by the motor's value at 0x148 and the mass at 0x298). In the air only
 * the speed is brought down by the drag at 0x308; on the ground the
 * velocity is split along the two ground axes (CobjetMotoHumain::GroundAxes)
 * and the normal, each part brought towards 0 by the drag (m_drag) and capped,
 * the frame's turn (m_yawStep) turning some of each part along the others, and
 * the parts added back together. Then the change from the last step
 * (m_lastVelocity) along the heading gives 0x0F4. `sumPtr` only for the final
 * sum: as a pointer set before the two additions it takes $s0, and `&parts`
 * $s1, as the original's. */
void CobjetMotoHumain::VelocityStep() {
  Vector3 step, forward, up, forwardPart, upPart, side, sidePart, turn;
  int sideSpeed;
  int massMs = m_motor->m_mass * SECONDS(1);
  int massPerFrame = massMs / m_frameMs;
  Vector3 *velocity;

  step.vx = MathShlDiv(m_force.vx * m_frameMs, 17, massMs);
  step.vy = (m_force.vy << 14) / massPerFrame * 8;
  step.vz = MathShlDiv(m_force.vz * m_frameMs, 17, massMs);
  velocity = &m_velocity;
  *velocity += step;
  if (!m_state->m_onGround) {
    UpdateSpeed();
    step.vz = (m_drag.vz << 12) / massPerFrame;
    if (m_speed > 0) {
      m_speed -= step.vz;
      if (m_speed < 0) {
        m_speed = 0;
      }
    } else if (m_speed < 0) {
      m_speed += step.vz;
      if (m_speed > 0) {
        m_speed = 0;
      }
    }
    velocity->ScaleToLength(abs(m_speed << 5), 24);
  } else {
    int forwardSpeed, upSpeed, turning;
    Vector3 *sumPtr;

    forward.Zero();
    up.Zero();
    GroundAxes(&forward, &up);
    forwardSpeed = velocity->Dot(forward, 26);
    forwardPart = forward;
    forwardPart.MulShift(forwardSpeed, 26);
    upSpeed = velocity->Dot(up, 26);
    upPart = up;
    upPart.MulShift(upSpeed, 26);
    side.SetCrossShiftCall(up, forward, 26);
    sideSpeed = velocity->Dot(side, 26);
    sidePart = side;
    sidePart.MulShift(sideSpeed, 26);
    step.vx = MathShlDiv(m_drag.vx, 17, massPerFrame);
    step.vy = 0;
    step.vz = MathShlDiv(m_drag.vz, 17, massPerFrame);
    if (forwardSpeed > 0) {
      forwardSpeed -= abs(step.vz);
      if (forwardSpeed < 0) {
        forwardSpeed = 0;
      }
    } else if (forwardSpeed < 0) {
      forwardSpeed += abs(step.vz);
      if (forwardSpeed > 0) {
        forwardSpeed = 0;
      }
    }
    if (m_motorKind != MOTOR_ROAD) {
      SlopeDamp(&sideSpeed, step.vx);
    } else if (sideSpeed > 0) {
      sideSpeed -= abs(step.vx);
      if (sideSpeed < 0) {
        sideSpeed = 0;
      }
    } else if (sideSpeed < 0) {
      sideSpeed += abs(step.vx);
      if (sideSpeed > 0) {
        sideSpeed = 0;
      }
    }
    if (m_state->m_frontDown && m_state->m_backDown) {
      if (m_gearTopSpeed << 5 < forwardSpeed) {
        forwardSpeed = m_gearTopSpeed << 5;
      }
      if (m_topSpeed << 5 < sideSpeed) {
        sideSpeed = m_topSpeed << 5;
      }
    }
    if (m_frontOnSurface4) {
      if (m_surface4Speed < 0) {
        m_surface4Speed = forwardSpeed;
        if (forwardSpeed > METRES_PER_SECOND(9) << 5) {
          m_surface4Speed = METRES_PER_SECOND(9) << 5;
        }
      } else if (forwardSpeed < m_surface4Speed ||
                 (m_surface4Speed < METRES_PER_SECOND(4) << 5 &&
                  m_surface4Speed < forwardSpeed)) {
        m_surface4Speed = forwardSpeed;
      }
      if (m_surface4Speed < METRES_PER_SECOND(3) << 5) {
        m_surface4Speed = METRES_PER_SECOND(3) << 5;
      }
      if (m_surface4Speed < forwardSpeed) {
        forwardSpeed -= (forwardSpeed - m_surface4Speed) / 3;
      }
    } else {
      m_surface4Speed = -1;
    }
    forwardPart.Set(forward);
    forwardPart.MulShift(forwardSpeed, 26);
    turning = 0;
    if (!m_frontOnSurface1 &&
        (m_motorKind != MOTOR_DIRT || m_speed <= METRES_PER_SECOND(10))) {
      turning = 1;
    }
    if (m_speed > METRES_PER_SECOND(1)) {
      turning = 1;
    }
    if (turning && m_yawStep) {
      int amount = MULSHIFT(forwardSpeed, m_yawStep, 16);

      if (amount) {
        turn = side;
        turn.MulShift(amount, 26);
        forwardPart += turn;
        forwardPart.ScaleToLength(abs(forwardSpeed), 26);
      }
    }
    sidePart.Set(side);
    sidePart.MulShift(sideSpeed, 26);
    if ((m_motor->m_flags & Motor::FLAG_DIRT_TURN ||
         m_motorKind == MOTOR_DIRT) &&
        turning && m_yawStep && abs(m_slide) < FIXED(0.52)) {
      int amount = MULSHIFT(sideSpeed, m_yawStep, 16);

      if (amount) {
        turn.SetNeg(forward);
        turn.MulShift(amount, 26);
        sidePart += turn;
        sidePart.ScaleToLength(abs(sideSpeed), 26);
      }
    }
    sumPtr = &turn;
    Vector3 parts = forwardPart + sidePart;
    sumPtr->SetSum(parts, upPart);
    m_velocity.Set(turn);
  }
  UpdateSpeed();
  forward.SetDiff(*velocity, m_lastVelocity);
  up = m_heading;
  up >>= 14;
  m_accel = up.Dot(forward, 17);
  m_accel = (m_accel << 12) / m_dt;
  m_lastVelocity.Set(m_velocity);
}

/* On the ground, the acceleration's torque on the pitch: the acceleration
 * (capped, halved slowing without the front wheel down), with the
 * motor's m_48 added for the boost, times the mass and half the motor's
 * m_cogHeight (less off the road, or a third when steering for the other
 * kinds). */
void CobjetMotoHumain::AccelPitch() {
  if (m_state->m_onGround) {
    int accel = m_accel;
    int rawAccel = accel;
    int torque;
    short height;

    if (m_motorKind == MOTOR_ROAD && !m_state->m_frontDown && accel < 0) {
      accel /= 2;
    }
    if (accel > FIXED(100)) { // m/s/s
      accel = FIXED(100);
    }
    if (accel < -FIXED(100)) {
      accel = -FIXED(100);
    }
    if (!m_offRoad && m_speed > METRES_PER_SECOND(1) && m_boost &&
        rawAccel < m_motor->m_boostPitch &&
        gRace->m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_DRAGSTER) {
      accel += m_motor->m_boostPitch;
    }
    height = m_motor->m_cogHeight / 2;
    torque = accel * m_motor->m_mass;
    if (m_motorKind == MOTOR_ROAD) {
      if (m_offRoad) {
        height /= 2;
      }
    } else if (m_steerHeld) {
      torque /= 3;
    }
    m_pitchTorque.vx -= MULSHIFT(torque, height, 24);
  }
}

/* After the file's data: a word nothing reads, then CobjetMotoHumain's vtable
 * (GCC's) (0x800C4D5C), whose constructor and destructor are chunk_09's:
 * chunk_09 to chunk_14 look like one file, its vtable at the end. */
int gBikeUnusedWord = 0;

/* The old chunk_15 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-16-langimg-chunk15.md). */

// MULSHIFT with its result written into d (the same instructions, the
// same constraints): MULSHIFT_TO(p, p, ...) gives the early-clobber output
// its input's pseudo, so reload moves it through a spill register and copies
// it back, the original's `or $s0` / `addu $v0, $s0, $zero` (group D86)
#define MULSHIFT_TO(d, a, b, s)                                                \
  ({                                                                           \
    int t_;                                                                    \
    __asm__ volatile("mult\t%2, %3\n\t"                                        \
                     "ori %1, $0, 32\n\t"                                      \
                     "sub %1, %1, %4\n\t"                                      \
                     "mfhi %0\n\t"                                             \
                     "sllv %0, %0, %1\n\t"                                     \
                     "mflo %1\n\t"                                             \
                     "srlv %1, %1, %4\n\t"                                     \
                     "or %0, %0, %1"                                           \
                     : "=&r"(d), "=&r"(t_)                                     \
                     : "r"(a), "r"(b), "r"(s));                                \
  })
/* The suspension's pitch: the two wheels' heights' difference (in the
 * motor's wheelbase, kept within +-0.75) and the pitch asked for (by the
 * motor's kind, the bike's state and the race's) share the bike's weight
 * between the wheels; each wheel on the ground pushes its spring (its
 * stiffness and damping, raised by the tuning entry) into the forces at
 * m_pitchDamping and m_pitchTorque. */
void CobjetMotoHumain::SuspensionPitch() {
  Motor *motor = m_motor;
  int slope, weight, wheelbaseRate, weightShift, load, force, compression;
  int stiffness, damping;

  // The heights' difference goes through weightShift (the weight's shift to
  // the front, set below): one variable for both makes it one pseudo with a
  // long life, so CSE keeps it
  // (not the division's own result) and global alloc gives it the
  // original's $a2. Written as three statements, the subtraction and the
  // shift go into it too and the shift left into a temporary ($v0).
  weightShift = m_frontWheel.vy - m_rearWheel.vy;
  weightShift >>= 5;
  weightShift = (weightShift << 12) / motor->m_wheelbase;
  slope = weightShift < -FIXED(0.75)  ? -FIXED(0.75)
          : weightShift > FIXED(0.75) ? FIXED(0.75)
                                      : weightShift;
  if (!m_nextState->m_frontDown && !m_nextState->m_backDown) {
    return;
  }
  weight = motor->m_mass * 98 / 10; // its weight: g of 9.8 m/s/s
  wheelbaseRate = motor->m_halfWheelbase * SECONDS(1);
  wheelbaseRate /= m_frameMs;
  if (m_motorKind == MOTOR_TRIAL) {
    load = ONE - abs(slope) / 2;
  } else {
    load = ONE - abs(slope);
  }
  weight = weight * load / ONE;
  weightShift = 0;
  if (m_motorKind == MOTOR_TRIAL) {
    if (m_braking && m_speed > METRES_PER_SECOND(1)) {
      weightShift = -FIXED(0.1);
    } else if (m_boost) {
      weightShift = -FIXED(0.4) - m_pitch;
      if (weightShift > FIXED(0.1)) {
        weightShift = FIXED(0.1);
      }
    }
    if (m_crouchRate > 0) {
      weightShift = 0;
    }
    weightShift = weightShift < -FIXED(0.6)  ? -FIXED(0.6)
                  : weightShift > FIXED(0.6) ? FIXED(0.6)
                                             : weightShift;
  } else if (m_motorKind == MOTOR_ROAD) {
    if (m_nextState->m_frontDown != m_nextState->m_backDown &&
        (m_braking || m_offRoad) && m_speed > METRES_PER_SECOND(2)) {
      weightShift = -FIXED(0.5);
    } else if (m_boost && !*(s8 *)&m_boostSlide) {
      weightShift = -FIXED(0.35) - m_pitch * 2 / 3;
    } else if (m_braking && m_topSpeed / 2 < m_speed) {
      weightShift = -FIXED(0.24);
    }
  } else if (m_nextState->m_frontDown != m_nextState->m_backDown && m_braking &&
             m_speed > METRES_PER_SECOND(2)) {
    weightShift = -FIXED(0.3);
  }
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_DRAGSTER &&
      m_boost) {
    weightShift += FIXED(0.6);
  }
  if (m_motorKind != MOTOR_ROAD && (u32)m_sinceHit < 100) { // ms
    weightShift = m_motorKind == MOTOR_DIRT ? FIXED(0.2) : FIXED(0.4);
  }
  weightShift = weightShift < -ONE  ? -ONE
                : weightShift > ONE ? ONE
                                    : weightShift;
  force = -(weight * (ONE - weightShift) / ONE);
  force <<= 12;
  if (m_nextState->m_backDown) {
    stiffness = m_motor->m_rearStiffness;
    damping = m_motor->m_rearDamping;
    compression = m_motor->m_rearRestTravel - m_nextState->m_backTravel;
    compression >>= 5;
    if (m_motor->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      int suspension =
          m_motor->m_config.m_setups[m_motor->m_setup].m_suspension;

      if (suspension == MotorSetup::SUSPENSION_MEDIUM) {
        stiffness += 1000;
        damping += 100;
      } else if (suspension == MotorSetup::SUSPENSION_HARD) {
        stiffness += 2000;
        damping += 200;
      }
    }
    stiffness *= compression;
    if (m_nextState->m_frontDown || force + stiffness > 0) {
      // The travel's change read before force += stiffness: the add then comes
      // after the multiply, as the original's
      int travelRate = m_nextState->m_backTravel - m_state->m_backTravel;
      force += stiffness;
      int damper = -damping * travelRate;
      MULSHIFT_TO(damper, damper, wheelbaseRate, 13);
      m_pitchDamping.vx += MULSHIFT(damper, (int)m_motor->m_halfWheelbase, 29);
    } else {
      force = 0;
    }
  }
  motor = m_motor;
  m_pitchTorque.vx += MULSHIFT(force, (int)motor->m_halfWheelbase, 24);
  force = weight * (weightShift + ONE) / ONE;
  force <<= 12;
  if (m_nextState->m_frontDown) {
    stiffness = motor->m_frontStiffness;
    compression = motor->m_frontRestTravel - m_nextState->m_frontTravel;
    damping = motor->m_frontDamping;
    compression >>= 5;
    if (motor->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      int suspension = motor->m_config.m_setups[motor->m_setup].m_suspension;

      if (suspension == MotorSetup::SUSPENSION_MEDIUM) {
        stiffness += 1000;
        damping += 100;
      } else if (suspension == MotorSetup::SUSPENSION_HARD) {
        stiffness += 2000;
        damping += 200;
      }
    }
    stiffness = -stiffness * compression;
    if (m_nextState->m_backDown || force + stiffness < 0) {
      force += stiffness;
      int damper =
          damping * (m_nextState->m_frontTravel - m_state->m_frontTravel);
      MULSHIFT_TO(damper, damper, wheelbaseRate, 13);
      m_pitchDamping.vx += MULSHIFT(damper, (int)m_motor->m_halfWheelbase, 29);
    } else {
      force = 0;
    }
  }
  m_pitchTorque.vx += MULSHIFT(force, (int)m_motor->m_halfWheelbase, 24);
}

// The lean state m_leanState (0 to 3) for the frame and the target each state
// sets in m_leanKick: the speed's share signed as the lean when a hard enough
// lean starts it, halved and clamped in state 2.
void CobjetMotoHumain::LeanStep() {
  if (m_motor->m_flags && m_motorKind == MOTOR_ROAD) {
    m_leanStateTime += m_frameMs;
    m_lastLeanState = m_leanState;
    if (m_offRoad) {
      if (m_lastLeanState) {
        m_leanKickEase.m_lead = FIXED(0.5);
        m_leanKickEase.m_rate = FIXED(0.5);
        m_leanKickEase.m_target = 0;
      }
      m_leanState = LEAN_OFF_ROAD;
      m_leanStateTime = 0;
    } else if (m_lastLeanState == LEAN_NONE ||
               m_lastLeanState == LEAN_OFF_ROAD) {
      int kicked = 0;

      if (m_lastLeanState == LEAN_OFF_ROAD) {
        kicked = 1;
        m_leanState = LEAN_KICKED;
        m_leanKick = m_lean / 3;
      } else if (m_lastLeanState == LEAN_NONE && m_leanStateTime > 400 && // ms
                 m_speed > METRES_PER_SECOND(30)) {
        u8 boosting = m_boost;

        if ((m_boost && !m_lastBoost) || (m_braking && !m_lastBraking)) {
          int lean = m_lean;
          int leanSize = abs(lean);

          if (leanSize > FIXED(0.45) && (!boosting || leanSize <= FIXED(0.6)) &&
              (!m_braking || leanSize <= FIXED(0.8))) {
            int speedShare;
            int kick;

            kicked = 1;
            speedShare = m_speed / (m_topSpeed / ONE);
            if (lean > 0) {
              kick = speedShare / 4;
            } else {
              kick = -speedShare / 4;
            }
            m_leanKick = kick;
            m_leanState = LEAN_KICKED;
          }
        }
      }
      if (kicked) {
        m_leanKickEase.m_lead = FIXED(0.5);
        m_leanStateTime = 0;
        m_leanKickEase.m_rate = FIXED(0.9);
        m_leanKickEase.m_target = ONE;
      }
    } else if (m_lastLeanState == LEAN_KICKED) {
      if ((!m_boost && !m_braking) ||
          abs(m_leanKickEase.m_value - m_leanKickEase.m_target) < ONE / 256) {
        m_leanState = LEAN_BACK;
        m_leanStateTime = 0;
        m_leanKickEase.m_lead = ONE * 2 / 3;
        m_leanKickEase.m_rate = FIXED(0.85);
        m_leanKickEase.m_target = 0;
      }
    } else if (m_lastLeanState == LEAN_BACK) {
      if (abs(m_leanKickEase.m_value - m_leanKickEase.m_target) < ONE / 256) {
        int kicked = 0;

        if (m_boost || m_braking) {
          int halved, limit, clamped;

          kicked = 1;
          halved = m_leanKick / 2;
          m_leanKick = halved;
          limit = m_speed / (m_topSpeed / ONE) / 4;
          if (halved < -limit) {
            clamped = -limit;
          } else if (halved <= limit) {
            clamped = halved;
          } else {
            clamped = limit;
          }
          m_leanKick = clamped;
          if (abs(clamped) < ONE / 32) {
            kicked = 0;
          }
        }
        if (kicked) {
          m_leanState = LEAN_KICKED;
          m_leanKickEase.m_lead = FIXED(0.5);
          m_leanStateTime = 0;
          m_leanKickEase.m_rate = FIXED(0.9);
          m_leanKickEase.m_target = ONE;
        } else {
          m_leanState = LEAN_NONE;
          m_leanStateTime = 0;
          m_leanKickEase.m_target = 0;
        }
      }
    }
    if ((s8)m_leanState != m_lastLeanState) {
      m_leanStateFrames = 0;
    } else {
      m_leanStateFrames++;
    }
  }
}

void CobjetMotoHumain::StepBeforePitch() {}

// The rate stops at 0 when its sign changes: written as "one of them is
// negative and one positive", the branches come out as the original's (the new
// value's sign first, then the old one's).
void CobjetMotoHumain::PitchStep() {
  int i, pi;
  Motor *motor;
  int inertia, driven, clamped, rate, step, oldPitch, limit, crossed;

  LeanStep();
  i = 0;
  pi = FIXED16(3.14159); // as m_yaw
  m_steerEased = (m_steerAngle + m_steerEased) / 2;
  while (m_yaw > pi && i < BIKE_ANGLE_WRAPS) {
    m_yaw -= pi * 2;
    i++;
  }
  while (m_yaw < -pi && i < 2 * BIKE_ANGLE_WRAPS) {
    m_yaw += pi * 2;
    i++;
  }
  motor = m_motor;
  inertia = motor->m_pitchInertia >> 12;
  if (m_frontOnSurface4) {
    driven = MULSHIFT(inertia, FIXED(0.4), 12);
  }
  driven = m_pitchRate + m_pitchTorque.vx * m_dt / inertia;
  m_pitchRate = driven;
  m_pitchRate += m_pitchDamping.vx * m_dt / (motor->m_pitchInertia >> 12);
  if ((m_pitchRate < 0 || driven < 0) && (m_pitchRate > 0 || driven > 0)) {
    m_pitchRate = 0;
  }
  rate = m_pitchRate;
  if (rate) {
    clamped = rate < -FIXED(20)  ? -FIXED(20)
              : rate > FIXED(20) ? FIXED(20)
                                 : rate;
    m_pitchRate = clamped;
    rate = clamped;
  }
  step = rate * m_frameMs / SECONDS(1);
  crossed = 0;
  oldPitch = m_pitch;
  m_pitch = oldPitch + step;
  // The pitch's limits, in radians (4.12): 36, 90, 72 and 45 degrees
  limit = FIXED(3.14159 / 5);
  if (m_motorKind == MOTOR_TRIAL) {
    limit = FIXED(3.14159 / 2);
  } else if (m_motorKind == MOTOR_SUPERCROSS) {
    limit = FIXED(3.14159 * 2 / 5);
  } else if (m_motorKind != MOTOR_ROAD) {
    limit = FIXED(3.14159 / 4);
  }
  while (m_pitch > limit) {
    m_pitch = limit;
    if (m_motorKind != MOTOR_ROAD) {
      m_falls[0] = 1;
    }
    if (m_pitchRate > 0) {
      m_pitchRate = 0;
    }
  }
  while (m_pitch < -limit) {
    m_pitch = -limit;
    if (m_motorKind == MOTOR_TRIAL) {
      m_falls[1] = 1;
    }
  }
  step = m_pitch - oldPitch;
  if (step > 0) {
    if (oldPitch < m_groundPitch && m_groundPitch < m_pitch) {
      crossed = 1;
    }
  } else if (step < 0 && !m_boost) {
    if (m_pitch < m_groundPitch && m_groundPitch < oldPitch) {
      crossed = 1;
    }
  }
  if (m_nextState->m_frontDown && m_nextState->m_backDown && crossed) {
    m_pitchRate = m_pitchRate < -ONE  ? -ONE
                  : m_pitchRate > ONE ? ONE
                                      : m_pitchRate;
  }
  if (m_motorKind == MOTOR_TRIAL && m_nextState->m_frontDown &&
      !m_nextState->m_backDown && step > 0 &&
      m_rearWheel.vy > m_frontWheel.vy) {
    m_nextState->m_pos.vy += step * 32; // in the positions' 1/32 units
  }
}

// On the ground (not the road bikes), the next state's move kept within this
// frame's step (m_step, CobjetMotoHumain::Move) and a margin
void CobjetMotoHumain::LimitStep() {
  if (gRace->m_race->m_settings->m_discipline !=
          RaceSettings::DISCIPLINE_FREESTYLE &&
      m_motorKind != MOTOR_ROAD && m_nextState->m_onGround &&
      m_speed > METRES_PER_SECOND(1)) {
    Vector3 move = m_nextState->m_pos - m_state->m_pos;
    int moveSquared = (int)move.LengthSq(0x11);
    // signed: the original shifts with sra
    int stepSize = (int)m_step.LengthSq(0x14) >> 3;

    if (stepSize + 0x80 < moveSquared) { // the margin, in the squares' units
      stepSize = m_step.ExactLength();

      Vector3 limited = move;
      limited.ScaleToLength(stepSize >> 3, 0x11);
      m_nextState->m_pos.Set(m_state->m_pos + limited);
    }
  }
}

void CobjetMotoHumain::SurfaceGrip() {
  int kind = m_motorKind;

  if (kind == MOTOR_ROAD) {
    // The surfaces' numbers are the ground faces' (MotoBase::RearSurface), what
    // each is isn't known beyond its grip here; track 8 is the data's
    int surface = RearSurface();
    int grip = ONE;

    switch (surface) {
    case 1:
      m_offRoad = OFF_ROAD_LOW_GRIP;
      grip = FIXED(0.3);
      break;
    case 3:
      if (gGameState.m_track != 8) {
        m_offRoad = OFF_ROAD_LOW_GRIP | OFF_ROAD_LOOSE;
        grip = FIXED(0.2);
        break;
      }
    case 0:
    case 4:
      m_offRoad = 0;
      grip = ONE;
      break;
    case 2:
    case 5:
      m_offRoad = OFF_ROAD_LOOSE;
      grip = FIXED(0.2);
      break;
    default:
      m_offRoad = 0;
      break;
    }
    m_tractionLimit =
        MULSHIFT(m_motor->m_traction * grip / ONE, m_motor->m_mass * 10, 12);
  } else if (kind == MOTOR_TRIAL) {
    int front = FrontSurface();
    int rear = RearSurface();

    m_offRoad = 0;
    m_onSurface6 = 0;
    if ((front == 6 || rear == 6) && m_pos.vy < METRES(1)) {
      m_onSurface6 = 1;
      m_surface6Time += m_frameMs;
    }
    if (!m_onSurface6) {
      m_surface6Time = 0;
      if (!m_surface6Armed) {
        m_surface6Armed = 1;
      }
    }
  } else {
    int surface = FrontSurface();

    m_faceHeight = 1;
    m_frontOnSurface4 = 0;
    m_offRoad = 0;
    switch (surface) {
    case 3:
      break;
    case 4:
      m_frontOnSurface4 = 1;
      break;
    case 5:
      m_offRoad = OFF_ROAD_LOOSE;
      break;
    }
  }
}

/* The rider's model (0x330) posed from the bike: the body's offset at 0xB28
 * from the front travel, and four parts' angles (0xA94 from the rear travel,
 * 0x94 from the roll, 0xB94 and 0xC14 the wheels' turns). The motor is read as
 * m_motor at each use, never kept in a local: GCSE then makes the reads
 * after the draw block's stores the original's reloads, and the 0xD8 read the
 * original's copy of the first one. */
void CobjetMotoHumain::PoseParts(RaceEntry *entry, int draw) {
  MotoState *next = m_nextState;
  int frontTravel = next->m_frontTravel;
  int forkTravel, forkOffset, rearTravel;

  if (m_motorKind == MOTOR_SUPERCROSS) {
    // 0.24 m short of its range, 0.02 m at least (the travel's 1/32 units)
    int maxTravel = m_motor->m_frontTravelRange - METRES(0.24 * 32);

    if (maxTravel < frontTravel) {
      frontTravel = maxTravel;
    }
    if (frontTravel < METRES(0.02 * 32)) {
      frontTravel = METRES(0.02 * 32);
    }
  }
  frontTravel -= m_motor->m_frontTravelHalf;
  forkTravel = -m_motor->m_frontTravelHalf;
  if (frontTravel >= forkTravel) {
    if (frontTravel <= m_motor->m_frontTravelHalf) {
      forkTravel = frontTravel;
    } else {
      forkTravel = m_motor->m_frontTravelHalf;
    }
  }
  forkOffset = (forkTravel - m_motor->m_frontPoseTravel);
  forkOffset >>= 9;
  if (draw) {
    Vector3 offset;

    offset.Set(0, 0, forkOffset);
    {
      Vector3 *fork = &entry->m_anim.m_chans[RaceEntry::CHAN_FORK].m_offset;

      fork->vx = offset.vx;
      fork->vy = 0;
      fork->vz = forkOffset;
    }
  }
  rearTravel = m_nextState->m_backTravel - m_motor->m_rearTravelHalf;
  {
    int clamped = -m_motor->m_rearTravelHalf;

    if (rearTravel >= clamped) {
      clamped = m_motor->m_rearTravelHalf;
      if (rearTravel <= clamped) {
        clamped = rearTravel;
      }
    }
    rearTravel = clamped;
  }
  if ((u8)m_motorKind != MOTOR_ROAD) {
    int halfRange = m_motor->m_rearTravelHalf / 2;

    if (halfRange < rearTravel) {
      rearTravel = halfRange;
    }
  }
  {
    int swingAngle = (m_motor->m_rearPoseTravel - rearTravel) *
                         m_motor->m_rearPoseScale / ONE >>
                     5;

    swingAngle = (swingAngle << 12) / 0x6488; // radians to turns: by 2 pi
    if (draw) {
      SVector angles;

      angles.Set(swingAngle, 0, 0);
      entry->m_anim.m_chans[RaceEntry::CHAN_SWINGARM].m_angles = angles;
    }
  }
  {
    int steer = m_steerEased;
    int barAngle;

    steer = -steer;
    barAngle = -m_motor->m_maxSteer;
    if (steer >= barAngle) {
      if (steer <= m_motor->m_maxSteer) {
        barAngle = steer;
      } else {
        barAngle = m_motor->m_maxSteer;
      }
    }
    barAngle = (barAngle << 12) / 0x6488;
    if (draw) {
      SVector angles;

      angles.Set(0, 0, barAngle);
      entry->m_anim.m_chans[RaceEntry::CHAN_HANDLEBAR].m_angles = angles;
    }
  }
  if (m_nextState->m_backDown) {
    m_rearWheelRate = (m_wheelSpeed << 8) / (m_motor->m_rearRadius >> 4);
  } else if (m_state->m_buttons & MotoState::BUTTON_BRAKE) {
    m_rearWheelRate = 0;
  }
  m_rearWheelAngle += m_rearWheelRate * m_dt / ONE;
  if (draw) {
    SVector angles;

    angles.Set((m_rearWheelAngle << 12) / 0x6488, 0, 0);
    entry->m_anim.m_chans[RaceEntry::CHAN_REAR_WHEEL].m_angles = angles;
  }
  if (m_nextState->m_frontDown) {
    m_frontWheelRate = (ForwardSpeed(0) << 8) / (m_motor->m_frontRadius >> 4);
  } else if (m_frontWheelRate > 0) {
    m_frontWheelRate -= m_dt;
    if (m_frontWheelRate < 0) {
      m_frontWheelRate = 0;
    }
  } else if (m_frontWheelRate < 0) {
    m_frontWheelRate += m_dt;
    if (m_frontWheelRate > 0) {
      m_frontWheelRate = 0;
    }
  }
  m_frontWheelAngle += m_frontWheelRate * m_dt / ONE;
  if (draw) {
    SVector angles;

    angles.Set((m_frontWheelAngle << 12) / 0x6488, 0, 0);
    entry->m_anim.m_chans[RaceEntry::CHAN_FRONT_WHEEL].m_angles = angles;
  }
}

// The bike's speed (0x29C)
static inline int SpeedOf(CobjetMotoHumain *b) { return b->m_speed; }

/* A bike hitting another (chunk_38's two bikes' models): its velocity
 * set to velocity, its position this frame redone from it, an impact's spin
 * started; m_landed and m_bumpVolume the impact and the speed it lost (0-255,
 * the pad's vibration); with crash, its entry's m_crashAsk set (it crashes). */
void CobjetMotoHumain::SetHitVelocity(Vector3 *velocity, int crash) {
  int lostSpeed = SpeedOf(this);
  int volume;

  m_velocity.Set(*velocity);
  m_velocity <<= 5;
  UpdateSpeed();
  Vector3 move = *velocity * m_dt / ONE;
  move <<= 5;
  m_state->m_pos.Set(m_lastState->m_pos + move);
  m_pos.Set(m_state->m_pos);
  m_pos >>= 5;
  m_matp->SetTrans(m_pos);
  ImpactSpin(0, 1);
  lostSpeed -= SpeedOf(this);
  m_landed = 1;
  // the volume's 0-255 (a byte), full at 8 m/s lost
  volume = abs(lostSpeed) / 8 * 255 / ONE;
  if (volume > 255) {
    volume = 255;
  }
  m_bumpVolume = volume;
  if (crash) {
    int discipline = gRace->m_race->m_settings->m_discipline;

    if (discipline == RaceSettings::DISCIPLINE_SPEED ||
        discipline == RaceSettings::DISCIPLINE_DRAGSTER ||
        discipline == RaceSettings::DISCIPLINE_TRAFFIC) {
      m_entry->m_crashAsk = RaceEntry::CRASH_THROWN;
    } else {
      m_entry->m_crashAsk = RaceEntry::CRASH_BACK_WHEEL;
    }
  }
}

void CobjetMotoHumain::SetFrameTime(short ms) {
  m_frameMs = ms;
  m_dt = (m_frameMs << 12) / SECONDS(1);
  m_dt2 = (m_frameMs << 13) / SECONDS(1);
}

// Off the road (Rumble::Update shakes the pad by the speed there)
int CobjetMotoHumain::OffRoad() { return m_offRoad != 0; }

// The steering's state cleared: m_turnDir along the heading, nothing steered
void CobjetMotoHumain::TurnReset() {
  m_turnDir.Set(m_heading);
  m_turnDir.vy = 0;
  m_turnDir.SetExactLength(26);
  m_steerRate = 0;
  m_steer = 0;
  m_moveScale = ONE;
  m_unused474 = 0;
  m_randomDrift = 0;
  m_randomDriftTimer = 0;
  m_offRoadTime = 0;
  m_offWheelsTime = 0;
  m_dragScale = ONE;
}

int CobjetMotoHumain::Wobble() {
  int wobble;

  m_wobble.Step(m_frameMs);
  m_wobbleTime -= m_frameMs;
  if (m_wobbleTime <= 0) {
    if (m_wobble.m_target > 0) {
      m_wobble.m_target = -ONE;
    } else {
      m_wobble.m_target = ONE;
    }
    m_wobble.m_lead = ONE / 3;
    m_wobble.m_rate = FIXED(0.7);
    m_wobbleTime = (m_pos.vx + m_pos.vz) % SECONDS(1); // under a second
  }
  wobble = 0;
  if (m_motorKind == MOTOR_ROAD) {
    if ((m_offRoad & OFF_ROAD_LOOSE) || (m_offRoad & OFF_ROAD_LOW_GRIP)) {
      int share = (m_speed * 2) / (m_topSpeed / ONE);

      if (share > ONE) {
        share = ONE;
      }
      wobble = m_wobble.m_value * share / (2 * ONE);
    } else if (m_braking) {
      wobble = m_wobble.m_value * m_speed / m_topSpeed / 16;
    }
  } else if (m_frontOnSurface4) {
    wobble = m_wobble.m_value / 3;
  } else if (m_groundTime < 600) { // ms
    if (m_landingJolt) {
      int jolt = m_landingJolt;

      if (m_speed < METRES_PER_SECOND(5)) {
        jolt = jolt * m_speed / METRES_PER_SECOND(5);
      }
      wobble = m_wobble.m_value * jolt / (2 * ONE);
    }
  } else if ((u32)m_sinceHit < 1200) { // ms
    wobble = m_wobble.m_value / 8;
  } else if (m_motorKind == MOTOR_DIRT && !m_braking &&
             m_speed > METRES_PER_SECOND(3)) {
    int share = ((m_speed - METRES_PER_SECOND(3)) * 2) / (m_topSpeed / ONE);

    if (share > ONE) {
      share = ONE;
    }
    wobble = m_wobble.m_value * share / (8 * ONE);
  }
  if (wobble) {
    wobble = MULSHIFT(wobble, m_motor->m_steerScale, 12);
  }
  return wobble;
}

void CobjetMotoHumain::SteerAnalog(int steer, int axis) {
  int target = (steer << 12) / BIKE_CONTROLS_AXIS_MAX;

  if (axis) {
    m_steerChan.m_target = target;
    m_steerChan.m_value = target;
  } else {
    m_steerChan.m_rate = FIXED(0.5);
    m_steerChan.m_lead = FIXED(0.64);
    if (!target) {
      m_steerChan.m_rate = FIXED(0.75);
      m_steerChan.m_lead = FIXED(0.38);
    }
    m_steerChan.m_target = target;
    m_steerChan.Step(m_frameMs);
  }
  m_steer = MULSHIFT(m_steerChan.m_value, m_motor->m_steerScale, 12);
}

void CobjetMotoHumain::SteerDigital(int steer, int axis) {
  Motor *motor = m_motor;
  int buttons = m_state->m_buttons;
  int returnRate = motor->m_steerReturn / 256;
  int accel = motor->m_steerAccel / 256;
  int maxRate = motor->m_steerRateMax / 256;
  int next, capped;

  if (axis) {
    m_steerRate = 0;
    m_steer = MULSHIFT((steer << 12) / BIKE_CONTROLS_AXIS_MAX,
                       motor->m_steerScale, 12);
    return;
  }
  if (buttons & MotoState::BUTTON_RIGHT) {
    if (m_motorKind != MOTOR_DIRT ||
        (motor->m_flags & Motor::FLAG_QUICK_REVERSE)) {
      if (m_steer < 0) {
        m_steer = -m_steer;
      }
    }
    capped = maxRate;
    next = m_steerRate + accel * m_frameMs / 10;
    if (next < capped) {
      capped = next;
    }
    m_steerRate = capped;
    next = m_steer + capped * m_frameMs / 10;
    capped = m_motor->m_steerScale;
    if (next < capped) {
      capped = next;
    }
    m_steer = capped;
  } else if (buttons & MotoState::BUTTON_LEFT) {
    if (m_motorKind != MOTOR_DIRT ||
        (motor->m_flags & Motor::FLAG_QUICK_REVERSE)) {
      if (m_steer > 0) {
        m_steer = -m_steer;
      }
    }
    capped = maxRate;
    next = m_steerRate + accel * m_frameMs / 10;
    if (next < capped) {
      capped = next;
    }
    m_steerRate = capped;
    next = m_steer - capped * m_frameMs / 10;
    capped = -m_motor->m_steerScale;
    if (capped < next) {
      capped = next;
    }
    m_steer = capped;
  } else {
    int returnStep, accelShare;

    if (m_motorKind == MOTOR_DIRT && m_brakeSlide) {
      m_steer = 0;
      return;
    }
    accelShare = m_accel / 6;
    returnStep = MULSHIFT(accelShare, returnRate, 12);
    if (returnStep < returnRate) {
      returnStep = returnRate;
    }
    if (m_drifting) {
      int speedShare = m_speed / (m_topSpeed / ONE);

      if (speedShare < FIXED(0.2)) {
        returnStep = returnStep * (ONE - speedShare) / ONE;
      } else {
        returnStep = 0;
      }
    }
    m_steerRate = 0;
    if (m_steer > 0) {
      m_steer -= returnStep * m_frameMs / 10;
      if (m_steer < 0) {
        m_steer = 0;
      }
    } else if (m_steer < 0) {
      m_steer += returnStep * m_frameMs / 10;
      if (m_steer > 0) {
        m_steer = 0;
      }
    }
  }
}

/* The old chunk_16 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-17-langimg-chunk16.md). */

// The link copied member by member
inline void RacePos::CopyFrom(RacePos *s) {
  m_next = s->m_next;
  m_prev = s->m_prev;
  m_lastPrev = s->m_lastPrev;
  m_ahead = s->m_ahead;
  m_behind = s->m_behind;
  m_n1.Set(s->m_n1);
  m_n1Offset = s->m_n1Offset;
  m_s1 = s->m_s1;
  m_frac = s->m_frac;
  m_n2.Set(s->m_n2);
  m_n2Offset = s->m_n2Offset;
  m_s2 = s->m_s2;
  m_sec1 = s->m_sec1;
  m_pt1 = s->m_pt1;
  m_sec2 = s->m_sec2;
  m_pt2 = s->m_pt2;
  m_lastDist = s->m_lastDist;
  m_dist = s->m_dist;
  m_unused58 = s->m_unused58;
  m_lane = s->m_lane;
  m_place = s->m_place;
  m_groupRank = s->m_groupRank;
  m_placed = s->m_placed;
}

/* Matched over groups 2o to D41c (docs/matching/issue-17-langimg-chunk16.md):
 * the motor read through m_motor at every use, its m_turnGripSpeed read again
 * for the blend's divisor (gripSpeedDivisor), turnDir set in each arm's body
 * (so PRE keeps the join's own), &turned/&headingSide in pointers before
 * VecMulToK, the FLAG_DIRT_TURN test in a block local, and the spin arm's
 * pointer through turnDir behind OPAQUE. */

/* The bike's velocity blended toward its heading and slowed, then the
 * values at 0x39C, m_yawStep, m_yaw and 0xCC set from the speed, the slide
 * and the motor's tables. */
/* The turn (CobjetMotoHumain::Steer): m_turnDir turned by the steering's force
 * (the motor's m_124/m_126 by the speed, less in the air or on one wheel, and
 * the wobble's), the velocity's direction moved towards it by the grip
 * (less with worn tyres, m_tyreGrip), and from that m_yawStep, the lean,
 * the slide across the heading (a crash when it's too big at speed),
 * m_yaw and m_steerAngle. An impact's spin (m_spin) keeps the turn its way. */
void CobjetMotoHumain::Turn() {
  int speedShare = m_speed / (m_topSpeed / ONE);
  int clampedShare = speedShare < 0 ? 0 : (speedShare > ONE ? ONE : speedShare);
  int drift;
  Vector3 heading, headingUnit, travel, direction, turned, perp, headingSide,
      scaled;
  int alongSpeed, turnRate, gripLimit, grip, turnStep, force, wobble, spinSteer,
      slopeSteer, gripTurn;
  Vector3 *turnDir;

  speedShare = clampedShare;
  drift = Drift();
  heading = m_heading;
  headingUnit = heading;
  headingUnit >>= 14;
  alongSpeed = m_velocity.Dot(headingUnit, 17);
  travel = m_velocity;
  m_dragScale = 0;
  if (alongSpeed < METRES_PER_SECOND(32)) {
    int share;

    alongSpeed >>= 5; // a share of 32 m/s
    share = CLAMP(alongSpeed, 0, ONE);
    travel.MulFix(share);
  }
  if (m_motorKind == MOTOR_DIRT) {
    m_dragScale = ONE;
  } else if (m_throttleHeld) {
    if (m_motorKind != MOTOR_ROAD && m_boostSlide) {
      m_dragScale = alongSpeed / 2;
    } else {
      m_dragScale = 0;
    }
  } else {
    m_dragScale = ONE - alongSpeed * 2;
  }
  m_dragScale = CLAMP(m_dragScale, 0, ONE);
  direction.SetShr(heading, 8);
  travel += direction;
  travel.vy = 0;
  travel.SetExactLength(26);

  {
    int topRate = m_motor->m_turnRateTop;

    if (m_motorKind == MOTOR_DIRT && m_brakeSlide) {
      topRate = topRate * 3 / 2;
    }
    turnRate = m_motor->m_turnRateLow +
               (topRate - m_motor->m_turnRateLow) * speedShare / ONE;
  }
  if ((m_motor->m_flags & Motor::FLAG_LEAN_KICK) && m_leanState != LEAN_NONE &&
      m_leanState != LEAN_OFF_ROAD) {
    turnRate = turnRate * FIXED(0.3) / ONE;
  } else {
    if (m_state->m_onGround == 0) {
      m_offWheelsTime += m_frameMs;
      if (m_motorKind == MOTOR_TRIAL) {
        turnRate = turnRate * FIXED(1.4) / ONE;
      } else {
        turnRate = turnRate * FIXED(0.22) / ONE;
      }
    } else if (m_state->m_frontDown != m_state->m_backDown) {
      m_offWheelsTime += m_frameMs;
      if (m_offWheelsTime > 300) { // ms
        turnRate = turnRate * FIXED(0.3) / ONE;
      }
    } else {
      m_offWheelsTime = 0;
    }
  }
  grip = ONE;
  if (m_speed < METRES_PER_SECOND(4)) {
    grip = m_speed / 4;
  }
  turnStep = turnRate * m_frameMs / SECONDS(1);
  wobble = Wobble();
  spinSteer = 0;
  if (m_wheelspin) {
    spinSteer = ONE - (m_throttleTime << 12) / SECONDS(4);
    if (m_state->m_buttons & MotoState::BUTTON_LEFT) {
      spinSteer = -spinSteer;
    }
    spinSteer = MULSHIFT(spinSteer, m_motor->m_steerScale, 12);
  }
  slopeSteer = 0;
  if (m_sideSlopeOn && m_motorKind == MOTOR_SUPERCROSS) {
    slopeSteer =
        MULSHIFT(m_sideSlope * FIXED(0.7) / ONE, m_motor->m_steerScale, 12);
  }
  force = (m_steer + wobble + spinSteer + slopeSteer) * turnStep;
  if (grip != ONE) {
    force = MULSHIFT(force, grip, 12);
  }

  if (m_highside) {
    if (m_speed >= METRES_PER_SECOND(1)) {
      // &turned and &headingSide in registers before the calls, as the
      // original's
      Vector3 *turnedPtr, *blendPtr;

      direction = m_velocity;
      direction.ScaleToLength(0x4000000, 17);
      if (m_highsideFrame == 0) {
        m_steer = -m_steer;
        turned.SetPerpY(m_velocity);
        if (turned.Dot(heading, 26) > 0) {
          perp.SetNeg(turned);
          turned.Set(perp);
        }
        turned.SetExactLength(26);
        m_highsideDir.Set(turned);
      }
      turnDir = &m_turnDir;
      turnedPtr = &turned;
      blendPtr = &headingSide;
      scaled.SetMul(BIKE_HIGHSIDE_FRAMES - 1 - m_highsideFrame, *turnDir);
      blendPtr->SetDiv(scaled, BIKE_HIGHSIDE_FRAMES - m_highsideFrame);
      Vector3 highsidePart =
          m_highsideDir / (BIKE_HIGHSIDE_FRAMES - m_highsideFrame);
      turnedPtr->SetSum(*blendPtr, highsidePart);
      turnDir->Set(turned);
      turnDir->SetExactLength(26);
      m_highsideFrame++;
      if (m_highsideFrame == BIKE_HIGHSIDE_FRAMES) {
        m_entry->m_crashAsk = RaceEntry::CRASH_SLIDE;
        m_highside = 0;
        m_highsideFrame = 0;
      }
    } else {
      m_highside = 0;
      m_highsideFrame = 0;
    }
  } else {
    if (m_spinTime > 0 && m_spin) {
      Vector3 *turnDirCopy;
      int sideDot;

      // The original computes the pointer into turnDir's $s5 and copies it to
      // turnDirCopy's $s1. OPAQUE keeps the two apart: without it CSE takes
      // turnDirCopy for turnDir (or combine folds the copy away)
      turnDir = &m_turnDir;
      OPAQUE(turnDir);
      turnDirCopy = turnDir;
      direction = heading;
      turned.vx = direction.vz;
      turned.vy = 0;
      turned.vz = -direction.vx;
      sideDot = turnDirCopy->Dot(turned, 26);
      if ((m_spin < 0 && sideDot > 0) || (m_spin > 0 && sideDot < 0)) {
        m_turnDir.Set(direction);
        m_turnDir.vy = 0;
        m_turnDir.SetExactLength(26);
      }
      if ((m_spin < 0 && m_steer > 0) || (m_spin > 0 && m_steer < 0)) {
        m_steer = 0;
      } else if (abs(force) >= 0x418A) { // the smallest turn taken
        m_turnDir.TurnSide(26, force * 4, 26);
        m_turnDir.vy = 0;
        m_turnDir.SetExactLength(26);
      }
    } else if (abs(force) >= 0x418A) {
      turnDir = &m_turnDir;
      turnDir->TurnSide(26, force * 4, 26);
      m_turnDir.vy = 0;
      turnDir->SetExactLength(26);
    }
  }

  turnDir = &m_turnDir;
  {
    // a local, so its load gets $v0 first
    int dirtTurn = m_motor->m_flags & Motor::FLAG_DIRT_TURN;

    gripTurn = !dirtTurn;
  }
  if (m_motorKind == MOTOR_DIRT) {
    gripTurn = 0;
  }
  if (gripTurn && m_state->m_onGround) {
    int along = travel.Dot(*turnDir, 26) >> 14;
    int slip;

    along = CLAMP(along, -ONE, ONE);
    slip = (ONE - along) / 2;
    if (m_motor->m_usesSetup && m_motorKind == MOTOR_SUPERCROSS) {
      int tyres = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (tyres == MotorSetup::TYRES_MEDIUM) {
        slip = slip * FIXED(1.2) / ONE;
      } else if (tyres == MotorSetup::TYRES_SOFT) {
        slip = slip * FIXED(1.4) / ONE;
      }
      slip = CLAMP(slip, 0, ONE);
    }
    if (m_motorKind == MOTOR_DIRT && !m_brakeSlide) {
      slip *= 3;
      slip = CLAMP(slip, 0, FIXED(0.15));
    }
    if (m_motorKind == MOTOR_ROAD && m_speed < METRES_PER_SECOND(10)) {
      slip = slip * m_speed / METRES_PER_SECOND(10);
    }
    gripLimit = ONE - slip * 2;
    gripLimit = (gripLimit >> 1) + FIXED(0.5);
    if (m_motorKind == MOTOR_ROAD) {
      if (gripLimit < FIXED(0.6)) {
        gripLimit = FIXED(0.6);
      }
    } else if (gripLimit < FIXED(0.2)) {
      gripLimit = FIXED(0.2);
    }
    if (m_motorKind == MOTOR_DIRT) {
      if (m_brakeSlide) {
        int oldScale = m_moveScale;
        int scaleStep = (ONE - oldScale) / 32;

        if (scaleStep < 32) {
          scaleStep = 32;
        }
        m_moveScale = oldScale + scaleStep;
        m_moveScale = CLAMP(m_moveScale, 0, ONE);
        if (m_moveScale < gripLimit) {
          m_moveScale = gripLimit;
        }
      } else {
        int oldScale = m_moveScale;

        if (oldScale < gripLimit) {
          int scaleStep = (gripLimit - oldScale) / 64;

          if (scaleStep < 8) {
            scaleStep = 8;
          }
          m_moveScale = oldScale + scaleStep;
          m_moveScale = CLAMP(m_moveScale, 0, gripLimit);
        } else {
          m_moveScale = gripLimit;
        }
      }
    } else {
      m_moveScale = gripLimit;
    }
  } else {
    int oldScale = m_moveScale;

    if (oldScale != ONE) {
      if (m_state->m_onGround == 0 && m_motorKind == MOTOR_DIRT) {
        int scaleStep = (ONE - oldScale) / 16;

        if (scaleStep < 64) {
          scaleStep = 64;
        }
        if (oldScale + scaleStep > ONE) {
          scaleStep = ONE - oldScale;
        }
        m_velocity.MulFix(ONE - scaleStep);
        UpdateSpeed();
        m_moveScale += scaleStep;
      } else {
        m_velocity.MulFix(m_moveScale);
        UpdateSpeed();
        m_moveScale = ONE;
      }
    }
  }

  direction = travel;
  {
    int gripSpeed = m_motor->m_turnGripSpeed;

    if (gripSpeed <= 0) {
      grip = clampedShare * 2;
      grip = CLAMP(grip, m_motor->m_turnGripLo, m_motor->m_turnGripHi);
      if (m_tyreGrip) {
        grip += -m_tyreGrip * 61 / ONE; // worn tyres' grip lost
        grip = CLAMP(grip, 0, FIXED(0.99));
      }
    } else {
      int gripHigh = m_motor->m_turnGripHi;
      int gripMid = m_motor->m_turnGripMid;
      int gripLow = m_motor->m_turnGripLo;
      int gripSpeedDivisor = m_motor->m_turnGripSpeed;

      if (m_tyreGrip) {
        gripHigh += -m_tyreGrip * 61 / ONE;
        gripHigh = CLAMP(gripHigh, 0, FIXED(0.99));
      }
      if (clampedShare < gripSpeed) {
        grip = gripLow + (gripHigh - gripLow) * gripMid / ONE * speedShare /
                             gripSpeedDivisor;
      } else if (gripMid < ONE) {
        grip = gripHigh -
               (gripHigh - (gripLow + gripMid * (gripHigh - gripLow) / ONE)) *
                   (ONE - clampedShare) / (ONE - gripSpeed);
      } else {
        grip = gripHigh;
      }
    }
  }
  if (m_drifting) {
    grip = m_motor->m_driftGrip;
  }
  travel.MulFix(grip);
  turned = m_turnDir;
  turned.MulFix(ONE - grip);
  travel += turned;
  if (m_state->m_onGround) {
    int yawTurn;

    perp.vx = direction.vz;
    perp.vy = 0;
    perp.vz = -direction.vx;
    yawTurn = perp.Dot(travel, 26) >> 10;
    yawTurn = CLAMP(yawTurn, -FIXED(3.2), FIXED(3.2));
    if (m_motor->m_yawDamp) {
      yawTurn = MULSHIFT(yawTurn, ONE - m_motor->m_yawDamp, 12);
    }
    m_yawStep += yawTurn;
    if (m_motorKind == MOTOR_DIRT && !m_brakeSlide) {
      int sideForce = MULSHIFT(yawTurn, m_speed, 16) * SECONDS(1) / m_frameMs;

      if (abs(sideForce) > m_motor->m_force) {
        m_brakeSlide = 1;
      }
    }
  }
  {
    int leanShare, speedClamped, leanScale, lean;

    perp.vx = m_turnDir.vz;
    perp.vy = 0;
    perp.vz = -m_turnDir.vx;
    leanShare = travel.Dot(perp, 26) >> 14;
    speedClamped = clampedShare;
    speedClamped = CLAMP(speedClamped, FIXED(0.2), FIXED(0.95));
    leanScale = m_motor->m_leanSlowScale * (ONE - speedClamped) / ONE + ONE;
    leanShare = MULSHIFT(leanShare, leanScale, 12);
    leanShare = CLAMP(leanShare, -ONE, ONE);
    if (m_motorKind == MOTOR_ROAD && drift) {
      leanShare = MULSHIFT(leanShare, ONE - drift / 2, 12);
    }
    if (m_spinTime) {
      leanShare = leanShare * (ONE - (m_spinTime << 12) / SECONDS(1)) / ONE;
    }
    lean = -leanShare * m_motor->m_maxLean / ONE;
    if (m_spinTime) {
      lean = (m_lean + lean) / 2;
    }
    if (m_motorKind == MOTOR_DIRT && m_speed < METRES_PER_SECOND(16)) {
      lean = (m_lean + lean) / 2;
    }
    if (m_highside) {
      lean = m_lean - m_lean / (BIKE_HIGHSIDE_FRAMES - m_highsideFrame);
    }
    if (m_motorKind == MOTOR_ROAD && m_speed < METRES_PER_SECOND(10)) {
      lean = lean * m_speed / METRES_PER_SECOND(10);
    }
    lean = CLAMP(lean, -m_motor->m_maxLean, m_motor->m_maxLean);
    if (m_motor->m_flags & Motor::FLAG_LEAN_KICK) {
      m_leanKickEase.Step(m_frameMs);
      m_lean = lean;
      if (m_leanKickEase.m_value) {
        m_lean = lean + m_leanKickEase.m_value * m_leanKick / ONE;
      }
    } else {
      m_lean = lean;
    }
  }
  {
    int slide, turnSlide, steerShare;

    headingSide.vx = heading.vz;
    headingSide.vy = 0;
    headingSide.vz = -heading.vx;
    headingSide >>= 14;
    slide = travel.Dot(headingSide, 26);
    m_slide = slide;
    if (m_motorKind == MOTOR_ROAD && !m_highside &&
        m_speed > METRES_PER_SECOND(10) && abs(slide) > FIXED(0.6)) {
      m_entry->m_crashAsk = RaceEntry::CRASH_SLIDE;
    }
    if (m_motor->m_flags & Motor::FLAG_LEAN_KICK) {
      m_yawOffset = m_leanKickEase.m_value * m_leanKick / ONE;
    } else {
      m_yawOffset = 0;
    }
    turnSlide = turnDir->Dot(headingSide, 26);
    slide = MULSHIFT(ONE - drift, slide, 12) + MULSHIFT(drift, turnSlide, 12);
    if (m_spinTime) {
      slide = slide * (ONE - (m_spinTime << 12) / SECONDS(1)) / ONE;
    }
    if ((m_motor->m_flags & Motor::FLAG_LEAN_KICK) &&
        m_leanState != LEAN_NONE && m_leanState != LEAN_OFF_ROAD) {
      slide = CLAMP(slide, -ONE / 32, ONE / 32);
    }
    slide <<= 4;
    m_yaw += slide;
    steerShare = (m_steer << 12) / m_motor->m_steerScale;
    steerShare = CLAMP(steerShare, -ONE, ONE);
    {
      int speedFade = ONE - m_speed / 30; // none from 30 m/s

      if (speedFade < 0) {
        speedFade = 0;
      }
      steerShare = steerShare * speedFade / ONE;
    }
    if (abs(m_slide) > ONE / 256) {
      int slideSteer = m_slide * 3 / 4;

      if (m_motorKind == MOTOR_ROAD) {
        slideSteer *= 2;
      }
      if (m_motorKind == MOTOR_SUPERCROSS) {
        slideSteer *= 4;
      } else if (m_motorKind == MOTOR_DIRT) {
        slideSteer *= 2;
      }
      steerShare += slideSteer;
      steerShare = CLAMP(steerShare, -ONE, ONE);
    }
    m_steerAngle = (m_steerAngle + m_motor->m_maxSteer * steerShare / ONE) / 2;
  }
}

/* The clamps are nested ?:s (the power into its own variable, the low end
 * of high through high, the motor's bound compared as high > bound), the
 * three flag bytes read signed (s8 fields) and the targets stored in each arm
 * (one store after cross-jumping). Every arm reads the motor through m_motor
 * each time, with no local: GCSE's PRE then keeps the copies the original
 * makes in the m_16C tests' delay slots, and in arm 1 the copy reads 0x13C
 * and the load 0x120, as the original. The ratio is copied back into
 * speedShare (speedShare = clampedShare;) for the arm 1 term, which gives the
 * original's registers at the top. b is a const pointer: its stack home is
 * then unchanging, so local-alloc gives the low gear's 0x266 a second
 * REG_EQUIV (the m_08 it is stored to), and that keeps jump2's "x = a; goto l"
 * rewrite off it
 * (docs/matching_techniques.md, "A const pointer parameter"). */
/* The drift (m_drift, eased): how much CobjetMotoHumain::Turn slides the bike
 * along m_turnDir rather than its heading, its range from the speed and the
 * motor, its target set by the bike's state (m_drifting); the boost's and
 * the brake's slides (m_boostSlide, m_brakeSlide), and m_highside when one
 * ends at speed. */
int CobjetMotoHumain::Drift() {
  int speedShare = m_speed / (m_topSpeed / ONE);
  int clampedShare = speedShare < 0 ? 0 : (speedShare > ONE ? ONE : speedShare);
  int low, high, drifting;

  speedShare = clampedShare;
  low = 0;
  high = ONE;
  if (m_motorKind == MOTOR_SUPERCROSS) {

    low = m_motor->m_pitchLow;
    if (m_motor->m_usesSetup) {
      int tyres = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (tyres == MotorSetup::TYRES_MEDIUM) {
        low += FIXED(0.1);
      } else if (tyres == MotorSetup::TYRES_HARD) {
        low += FIXED(0.2);
      }
    }
    high = m_motor->m_pitchHigh;
  } else if (m_motorKind == MOTOR_DIRT) {
    low = m_motor->m_pitchLow;
    if (m_motor->m_usesSetup) {
      int tyres = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (tyres == MotorSetup::TYRES_MEDIUM) {
        low += FIXED(0.04);
      } else if (tyres == MotorSetup::TYRES_HARD) {
        low += FIXED(0.08);
      }
    }
    if (!m_brakeSlide) {
      int range = (m_motor->m_pitchHigh - low) * speedShare / ONE;
      int steerShare = (m_steer << 12) / m_motor->m_steerScale;

      int clamped =
          steerShare < -ONE ? -ONE : (steerShare > ONE ? ONE : steerShare);

      range = range * abs(clamped) / ONE;
      low += range;
    }
    high = m_motor->m_pitchHigh;
  } else if (m_motorKind == MOTOR_ROAD) {

    if (m_motor->m_flags & Motor::FLAG_LEAN_KICK) {
      int target = 0;
      int state = (s8)m_leanState;

      if (state == LEAN_OFF_ROAD) {
        target = FIXED(0.3);
      } else if (state) {
        target = FIXED(0.8);
      }
      m_leanDriftRange += (target - m_leanDriftRange) / 4;
      if (target < m_leanDriftRange) {
        m_leanDriftRange -= 2;
        if (m_leanDriftRange < target) {
          m_leanDriftRange = target;
        }
      } else if (m_leanDriftRange < target) {
        m_leanDriftRange += 2;
        if (target < m_leanDriftRange) {
          m_leanDriftRange = target;
        }
      }
      high = m_leanDriftRange;
      low = high;
    } else {
      if ((m_offRoad & OFF_ROAD_LOOSE) || (m_offRoad & OFF_ROAD_LOW_GRIP)) {
        high = clampedShare;
        high =
            high < FIXED(0.5)
                ? FIXED(0.5)
                : (high > m_motor->m_pitchHigh ? m_motor->m_pitchHigh : high);
      } else if (gRace->m_race->m_settings->m_discipline ==
                     RaceSettings::DISCIPLINE_DRAGSTER &&
                 m_spinTime > 0 && m_spin) {
        high = clampedShare;
        high =
            high < FIXED(0.5)
                ? FIXED(0.5)
                : (high > m_motor->m_pitchHigh ? m_motor->m_pitchHigh : high);
      }
      low = m_motor->m_pitchLow;
    }
  }
  if ((m_motor->m_flags & Motor::FLAG_RANDOM_DRIFT) && clampedShare > ONE) {
    m_randomDriftTimer -= m_frameMs;
    if (m_randomDriftTimer <= 0) {
      m_randomDriftTimer = (m_pos.vx + m_pos.vz) % SECONDS(1); // under a second
      if (!m_randomDrift && (m_pos.vy & 1)) {
        m_randomDrift = 1;
      } else {
        m_randomDrift = 0;
      }
    }
  } else {
    m_randomDrift = 0;
  }
  if (m_motorKind == MOTOR_DIRT) {
    if (m_braking) {
      m_brakeSlide = 1;
    } else if (m_brakeSlide) {
      Vector3 side;

      side.vy = 0;
      side.vx = m_velocity.vz;
      side.vz = -m_velocity.vx;
      side.SetExactLength(17);
      if (abs(m_heading.Dot(side, 17) >> 14) < ONE / 16) {
        m_brakeSlide = 0;
      }
    }
  } else if (m_topSpeed / 2 < m_speed && m_braking &&
             abs(m_lean) > FIXED(0.8)) {
    if (!m_lastBraking) {
      m_brakeSlide = 1;
    }
  } else if (!m_braking) {
    if (m_brakeSlide && m_topSpeed / 3 < m_speed) {
      m_highside = 1;
    }
    m_brakeSlide = 0;
  }
  if (m_motorKind == MOTOR_ROAD) {
    if (m_topSpeed / 3 < m_speed && m_boost && abs(m_lean) > FIXED(0.6)) {
      if (!m_lastBoost) {
        m_boostSlide = 1;
        m_boostSlideTime = 0;
      }
    } else if (!m_boost) {
      if (m_boostSlide) {
        m_highside = 1;
      }
      m_boostSlide = 0;
    }
    if (m_boostSlide) {
      m_boostSlideTime += m_frameMs;
      if (m_boostSlideTime > 450) { // ms
        m_boostSlide = 0;
        m_highside = 1;
      }
    }
  } else if (m_motorKind != MOTOR_DIRT) {

    if (m_state->m_onGround) {
      if (m_speed > METRES_PER_SECOND(0.25) && m_boost &&
          abs(m_lean) > FIXED(0.2)) {
        m_boostSlide = 1;
      } else if (!(m_state->m_buttons & MotoState::BUTTON_BOOST) ||
                 !m_throttleHeld) {
        if (m_boostSlide) {
          m_boostSlide = 0;
        }
      }
    } else {
      m_boostSlide = 0;
    }
  }
  drifting = 0;
  if ((m_offRoad & OFF_ROAD_LOOSE) || (m_offRoad & OFF_ROAD_LOW_GRIP)) {
    if (m_offRoadTime > 150) { // ms
      drifting = 1;
    }
    m_offRoadTime += m_frameMs;
  } else {
    m_offRoadTime = 0;
  }
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_DRAGSTER &&
      m_spinTime > 0 && m_spin) {
    drifting = 1;
  }
  if (m_randomDrift || (*(u32 *)&m_boostSlide & 0xFFFFFF) || m_wheelspin) {
    drifting = 1;
  }
  m_drifting = 0;
  if (drifting) {
    m_drifting = 1;
    m_drift.m_target = high;
    if (m_motorKind == MOTOR_ROAD) {
      if (*(u16 *)&m_boostSlide) {
        m_drift.m_rate = FIXED(0.2);
      } else {
        m_drift.m_rate = FIXED(0.4);
      }
    } else if (m_motorKind == MOTOR_DIRT) {
      if (m_brakeSlide) {
        m_drift.m_rate = FIXED(0.3);
      } else {
        m_drift.m_rate = FIXED(0.2);
      }
    } else if (m_motorKind == MOTOR_SUPERCROSS) {
      m_drift.m_rate = FIXED(0.2);
    } else {
      m_drift.m_rate = FIXED(0.25);
    }
  } else {
    m_drift.m_target = low;
    if (m_motorKind == MOTOR_ROAD) {
      m_drift.m_rate = FIXED(0.15);
    } else if (m_motorKind == MOTOR_SUPERCROSS) {
      m_drift.m_rate = FIXED(0.32);
    } else if (m_motorKind == MOTOR_DIRT) {
      m_drift.m_rate = FIXED(0.18);
    } else {
      m_drift.m_rate = FIXED(0.25);
    }
  }
  if (m_drift.m_target < low) {
    m_drift.m_target = low;
  }
  if (high < m_drift.m_target) {
    m_drift.m_target = high;
  }
  m_drift.m_lead = FIXED(0.5);
  m_drift.Step(m_frameMs);
  return m_drift.m_value;
}

/* The tyres' grip by the time ridden (above 3 m/s, with the motor's m_16C,
 * the first motor kind): tyres 0 from 1 down to -1 between 60 and 120
 * s, tyres 2 from -1 up to 1 over 120 s, tyres 1 nothing. */
void CobjetMotoHumain::TyreWear() {
  if (m_motorKind == MOTOR_ROAD && m_motor->m_usesSetup &&
      m_speed > METRES_PER_SECOND(3)) {
    int rideTime = m_tyreTime += m_frameMs;
    int tyres = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

    // rideTime / 60 is in thousandths of a minute
    if (tyres == MotorSetup::TYRES_SOFT) {
      if (rideTime < SECONDS(60)) {
        m_tyreGrip = ONE;
      } else if (rideTime < SECONDS(120)) {
        m_tyreGrip = ONE - ((rideTime / 60 - 1000) << 13) / 1000;
      } else {
        m_tyreGrip = -ONE;
      }
    } else if (tyres == MotorSetup::TYRES_HARD) {
      if (rideTime >= SECONDS(120)) {
        m_tyreGrip = ONE;
      } else {
        m_tyreGrip = ((rideTime / 60) << 12) / 1000 - ONE;
      }
    } else {
      m_tyreGrip = 0;
    }
  }
}

void CobjetMotoHumain::PlaceAt(Vector3 *pos, SVector *angles) {
  u16 idle;

  m_pos.Set(*pos);
  m_angles = *angles;
  Place();
  UpdateSpeed();
  idle = m_motor->m_idle;
  m_gear = 0;
  m_clutch = CLUTCH_NEUTRAL;
  m_placed = 1;
  m_justPlaced = 1;
  m_forwardSpeed = 0;
  m_accel = 0;
  m_engineSpeed = idle;
  MotoBase::ResetDrive(this);
  m_holdStill = 1;
  m_drive = 0;
  m_torqueBoost = ONE;
}

// Past this gear's upshift speed: the dashboard's shift light (chunk_57)
int CobjetMotoHumain::ShouldShiftUp() {
  if (m_motorKind == MOTOR_TRIAL) {
    return 0;
  }
  return m_speed > m_motor->m_upshift[m_gear];
}

// The bike put where other is (its position, angles and place on the track),
// for a bike replacing another (chunk_32)
void CobjetMotoHumain::PlaceFrom(CobjetMotoHumain *other) {
  SVector angles, read;

  m_pos.Set(other->m_pos);
  other->m_matp->AnglesYXZ(&read);
  angles = read;
  m_angles = angles;
  m_racePos.CopyFrom(&other->m_racePos);
  Place();
  m_lastPos.Set(other->m_lastPos);
  m_lastPos <<= 5;
  m_lastState->m_pos.Set(m_lastPos);
  CopyColl(other);
  m_justPlaced = 1;
}

/* chunk_17's head, to MatRotationSV (0x80033D1C), this file's deferred inline
 * (docs/source_files.md) */

/* The bike's object updated from its physics (bike.h;
 * docs/matching/issue-18-langimg-chunk17.md). */

// 2 pi is subtracted as anglePi * 2 in the first loop's body: the loop's own
// block doesn't know anglePi, so the product is hoisted, then folded to 0x6486
// in a register (subu), and the angle is reloaded at the loop's top. The
// factor's three products are written out, reading b->m_470 in each (an inline
// taking it as k swapped the copy's registers). The bike's state for the frame:
// its position and speeds from the frame's motion, its gear and engine speed,
// its angles wrapped to +-pi, and its model's matrix.
void CobjetMotoHumain::UpdateObject() {
  Vector3 *pos;
  int i;
  int j;
  int revs;
  int pi;
  int anglePi;
  SVector angles;
  SVector *anglesPtr;

  ShouldShiftUp();
  pos = &m_pos;
  m_lastPos.Set(*pos);
  KeepLast();
  m_sinceCrash += m_frameMs;
  pos->Set(m_state->m_pos);
  *pos >>= 5;
  m_baseVelocity.Set(m_velocity);
  m_baseVelocity >>= 5;
  m_rearPos.Set(m_rearWheel);
  m_rearPos >>= 5;
  m_frontPos.Set(m_frontWheel);
  m_frontPos >>= 5;
  if (!m_entry->m_crashAsk) {
    m_moveSpeed = m_speed;
    m_forwardSpeed = ForwardSpeed(0);
    if (m_moveScale != ONE) {
      m_moveSpeed = MULSHIFT(m_moveSpeed, m_moveScale, 12);
      m_forwardSpeed = MULSHIFT(m_forwardSpeed, m_moveScale, 12);
      m_wheelSpeed = MULSHIFT(m_wheelSpeed, m_moveScale, 12);
    }
  }
  {
    int wheels = m_state->m_frontDown != 0; // GROUND_FRONT

    if (m_state->m_backDown) {
      wheels |= GROUND_BACK;
    }
    m_onGround = wheels;
  }
  if (m_motorKind == MOTOR_ROAD) {
    m_forwardAxis.Set(m_heading);
  } else {
    m_forwardAxis.Set(m_forward);
  }
  m_forwardAxis >>= 14;
  if (m_motorKind == MOTOR_TRIAL) {
    m_gearShown = 2; // the dashboard's second gear, always
  } else {
    m_gearShown = m_gear + 1;
    if (m_automatic && !m_clutchIn) {
      m_gearShown = 0;
    }
  }
  {
    Motor *motor = m_motor;
    int engineSpeed = m_engineSpeed;
    int idleRevs = m_idleRevs;
    int idle = motor->m_idle;

    revs = idleRevs +
           ((engineSpeed - idle) << 12) / (idleRevs + (REVS(1.0) - idle));
    if (revs == idleRevs) {
      revs += rand() * 122 >> 15; // a flicker at idle, under 122
    }
  }
  m_revs = revs;
  m_revsShown = (m_revsShown + revs) / 2;
  if (m_motorKind != MOTOR_DIRT && m_onGround == GROUND_BOTH) {
    m_hudSpeed = m_forwardSpeed;
  } else {
    m_hudSpeed = m_moveSpeed;
  }
  if (m_motor->m_hudTopSpeed) {
    m_hudSpeed =
        m_hudSpeed * (m_motor->m_hudTopSpeed + 1) /
        (m_topSpeed * 36 / 0xA000); // the top speed in km/h (units.h's KMH)
  }
  m_barAngle = m_steerEased;
  m_stepped = 1;
  // radians to turns: by 2 pi (0x6488 in 4.12)
  m_angles.vz = ((m_lean + m_leanExtra) << 12) / 0x6488;
  m_angles.vx = (m_pitch << 12) / 0x6488;
  m_frontRiseSpeed =
      ((m_frontWheel.vy - m_lastFrontWheel.vy) >> 5) * SECONDS(1) / m_frameMs;
  i = 0;
  pi = FIXED16(3.14159); // as m_yaw
  if (m_yaw > pi) {
    int twoPi = pi * 2;

    while (m_yaw > pi && i < BIKE_ANGLE_WRAPS) {
      m_yaw -= twoPi;
      i++;
    }
  }
  if (m_yaw < -pi) {
    int twoPi = pi * 2;

    while (m_yaw < -pi && i < 2 * BIKE_ANGLE_WRAPS) {
      m_yaw += twoPi;
      i++;
    }
  }
  m_angles.vy = (((m_yaw >> 4) + m_yawOffset) << 12) / 0x6488;
  j = 0;
  anglePi = FIXED(3.14159); // pi in 4.12, though m_angles are turns
  if (m_angles.vy > anglePi) {
    while (m_angles.vy > anglePi && j < BIKE_ANGLE_WRAPS) {
      m_angles.vy -= anglePi * 2;
      j++;
    }
  }
  if (m_angles.vy < -anglePi) {
    int twoPi = anglePi * 2;

    while (m_angles.vy < -anglePi && j < 2 * BIKE_ANGLE_WRAPS) {
      m_angles.vy += twoPi;
      j++;
    }
  }
  anglesPtr = &angles;
  anglesPtr->Set(m_angles.vx, m_angles.vy, -m_angles.vz);
  m_mat.RotationYXZ(anglesPtr);
  *m_matp = m_mat;
  m_matp->SetTrans(m_pos);
  UpdateVelocity();
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
