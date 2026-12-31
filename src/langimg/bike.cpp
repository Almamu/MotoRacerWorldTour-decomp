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

// The pitch in the air, from the stick's pitch (pitchInput; analog when
// analog) or BUTTON_UP/BUTTON_DOWN into m_pitchRate (in freestyle, the stick
// sets the pitch itself); left alone (m_airPitch), the pitch follows the
// flight (the heading's slope against the move's), and it's kept within the
// motor's m_halfPi. In freestyle the scaled difference and its share of the
// input are in one variable (pitchStep), added to m_pitch as it is stored.
void CobjetMotoHumain::AirPitch(int pitchInput, int analog) {
  MotoState *state = m_state;
  int wraps;

  if (state->m_onGround) {
    if (state->m_buttons & MotoState::BUTTON_DOWN) {
      m_crouchReleased = 0;
    } else {
      m_crouchReleased = 1;
    }
    state = m_state;
    if (state->m_onGround) {
      return;
    }
  }
  if (!(state->m_buttons & MotoState::BUTTON_DOWN)) {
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
      if (analog) {
        if (gRace->m_race->m_settings->m_discipline ==
            RaceSettings::DISCIPLINE_FREESTYLE) {
          int deflection = abs(pitchInput);
          int pitchStep, pitch;

          if (deflection < BIKE_PITCH_DEAD_ZONE) {
            m_airPitch = 1;
            goto tail;
          }
          m_pitchRate = 0;
          pitchStep = 0;
          if (pitchInput > 0) {
            pitchStep = -ONE;
          } else if (pitchInput < 0) {
            pitchStep = ONE;
          }
          pitch = m_pitch;
          pitchStep = (pitchStep - pitch) / 32;
          pitchStep = pitchStep * deflection / BIKE_CONTROLS_AXIS_MAX;
          m_airPitch = 0;
          m_pitch = pitch + pitchStep;
        } else if (abs(pitchInput) < BIKE_PITCH_DEAD_ZONE) {
          m_airPitch = 1;
        } else {
          m_airPitch = 0;
          // 1.5 (3 << 11) at the stick's full deflection
          m_pitchRate =
              (m_pitchRate + -(pitchInput * 3 << 11) / BIKE_CONTROLS_AXIS_MAX) /
              2;
        }
        goto tail;
      }
      if (m_state->m_buttons & MotoState::BUTTON_DOWN) {
        m_airPitch = 0;
        m_pitchRate = (m_pitchRate - ONE) / 2;
        goto tail;
      }
    }
    if (m_state->m_buttons & MotoState::BUTTON_UP) {
      m_airPitch = 0;
      m_pitchRate = (m_pitchRate + ONE) / 2;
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
    int slopeDiff, clamped;

    m_pitchRate = 0;
    slopeDiff = (m_heading.vy >> 14) - (m_moveDir.vy >> 14);
    m_pitchTorque.vx = 0;
    if (slopeDiff >= -FIXED(0.4)) {
      if (slopeDiff < FIXED(0.4) + 1) {
        clamped = slopeDiff;
      } else {
        clamped = FIXED(0.4);
      }
    } else {
      clamped = -FIXED(0.4);
    }
    slopeDiff = clamped;
    m_pitch += slopeDiff * FIXED(0.09) / ONE;
  }
  wraps = 0;
  while (m_motor->m_halfPi < m_pitch && wraps < BIKE_PITCH_WRAPS) {
    m_pitch -= m_motor->m_halfPi;
    wraps++;
  }
  while (m_pitch < -m_motor->m_halfPi && wraps < 2 * BIKE_PITCH_WRAPS) {
    wraps++;
    m_pitch += m_motor->m_halfPi;
  }
  if (wraps >= BIKE_PITCH_WRAPS) {
    m_pitch = 0;
  }
}

// value clamped to 0..ONE: the inner test on a copy, so that all three arms go
// into one temporary (chunk_10's CobjetMotoHumain::EngineTorque has the same
// clamp)
static inline int Clamp1(int value) {
  int copy = value;

  return value < 0 ? 0 : copy <= ONE ? value : ONE;
}

/* on set in each arm (the copies' tails then cross-jump into the last's),
 * the slope shifted in place and negated in the product, the speed's
 * factor in a local of its own (docs/matching/issue-13-langimg-chunk12.md) */
/* The slope's pull along the ground's normal (front, back or both
 * wheels'), times a grip that depends on the speed, the motor's kind and
 * flags; in freestyle with the throttle held, or with the crouch forced, the
 * slope is first pushed towards level. The grips are tenths of m/s/s: 98 is
 * the gravity (9.8), 147 and 196 one and a half and two times it. */
void CobjetMotoHumain::GroundForce() {
  Vector3 normal, force;
  int down = 0;
  int grip, slope, forceSize, flat;

  m_groundLoad = 0;
  if (m_fallsWord) {
    if (m_state->m_frontDown || m_state->m_backDown) {
      down = 1;
      force.SetSum(m_frontNormal, m_rearNormal);
      normal.Set(force);
      normal.vy = 0;
      normal.SetLength(12);
    }
  } else {
    MotoState *state = m_state;

    if (state->m_frontDown) {
      if (state->m_backDown) {
        down = 1;
        normal.Copy(m_floorNormal);
      } else {
        down = 1;
        normal.Copy(m_frontNormal);
      }
    } else if (state->m_backDown) {
      down = 1;
      normal.Copy(m_rearNormal);
    }
  }
  if (!down) {
    return;
  }
  grip = 98;
  if (m_frontOnSurface4 && !m_crouchRate) {
    int share;

    if (m_speed > METRES_PER_SECOND(5)) {
      share = ONE / 4;
    } else {
      share = ONE - (m_speed / 5 * 3) / 4;
    }
    grip = share * grip / ONE;
  }
  if (m_motorKind != MOTOR_ROAD && m_boost) {
    grip = 147;
  }
  if (m_motorKind == MOTOR_TRIAL) {
    if (m_crouchRate > 0) {
      grip = 147;
    }
    if (m_boost) {
      grip = 196;
    }
  }
  flat = 0;
  slope = -normal.vy;
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_FREESTYLE &&
      m_throttleHeld) {
    slope += ONE;
    slope <<= 2;
    slope = Clamp1(slope) - ONE;
    flat = 1;
  }
  if (m_crouchForced) {
    slope += ONE;
    slope <<= 2;
    slope = Clamp1(slope) - ONE;
    flat = 1;
  }
  m_groundLoad = -slope * grip * m_motor->m_mass / 10;
  forceSize = grip * (m_motor->m_mass << 12) / 10;
  if (flat) {
    forceSize = m_groundLoad;
  }
  force = normal;
  force.MulShift(forceSize, 24);
  m_force += force;
}

void CobjetMotoHumain::ResetSuspension() {
  m_lastState->m_frontTravel = m_motor->m_frontRestTravel;
  m_state->m_frontTravel = m_motor->m_frontRestTravel;
  m_lastState->m_backTravel = m_motor->m_rearRestTravel;
  m_state->m_backTravel = m_motor->m_rearRestTravel;
}

/* The springs: each wheel's (front with the motor's m_frontStiffness and
 * m_frontDamping, rear with m_rearStiffness and m_rearDamping) stiffness and
 * damping, raised by the setup's suspension on the road bikes, two thirds of
 * it for a slow dirt or supercross bike whose rider looks back (m_lookBlend
 * under ONE), into the force's y; then the crouch's rate's change pushes it
 * too, and the trial bikes in the air braking get a push along their
 * heading. */
void CobjetMotoHumain::Springs() {
  int lookingBack = 0;
  int kind;
  MotoState *state;
  int crouchForce;

  // the dirt and supercross bikes
  if ((u8)(m_motorKind - MOTOR_DIRT) < 2 && m_speed <= METRES_PER_SECOND(1)) {
    lookingBack = m_entry->m_rider.m_lookBlend < ONE;
  }
  state = m_state;
  if (state->m_frontDown) {
    Motor *motor = m_motor;
    int stiffness = motor->m_frontStiffness;
    int damping = motor->m_frontDamping;

    if (motor->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      if (motor->m_config.m_setups[motor->m_setup].m_suspension ==
          MotorSetup::SUSPENSION_MEDIUM) {
        stiffness += 1000;
        damping += 100;
      } else if (motor->m_config.m_setups[motor->m_setup].m_suspension ==
                 MotorSetup::SUSPENSION_HARD) {
        stiffness += 2000;
        damping += 200;
      }
    }
    if (lookingBack) {
      stiffness = stiffness * 2 / 3;
    }
    m_force.vy +=
        stiffness * (motor->m_frontRestTravel - state->m_frontTravel) /
            0x20000 +
        (-damping * (state->m_frontTravel - m_lastState->m_frontTravel) /
             m_dt >>
         5);
  }
  kind = m_motorKind;
  state = m_state;
  if ((s8)kind) {
    crouchForce = m_crouchRate - m_lastCrouchRate;
    if (crouchForce) {
      Motor *motor = m_motor;

      crouchForce = crouchForce * motor->m_mass / m_dt;
      if (state->m_onGround) {
        if (crouchForce < 0) {
          m_force.vy += crouchForce * FIXED(0.9) / ONE;
        } else {
          int share = ONE;

          if (motor->m_usesSetup) {
            if ((s8)kind == MOTOR_SUPERCROSS &&
                gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
              share = FIXED(0.8);
            } else if (motor->m_config.m_setups[motor->m_setup].m_suspension ==
                       MotorSetup::SUSPENSION_SOFT) {
              share = FIXED(1.2);
            } else if (motor->m_config.m_setups[motor->m_setup].m_suspension ==
                       MotorSetup::SUSPENSION_HARD) {
              share = FIXED(0.8);
            }
          }
          if ((s8)m_motorKind == MOTOR_TRIAL) {
            share = ONE;
          }
          m_force.vy += crouchForce * share / ONE;
        }
      }
    }
    kind = m_motorKind;
    state = m_state;
    if ((s8)kind == MOTOR_TRIAL && !state->m_onGround && m_braking &&
        crouchForce > 0) {
      Vector3 push;

      push = m_heading;
      push >>= 14;
      Vector3 back = -push;
      push.Set(back);
      push.MulFix(crouchForce << 1);
      m_force += push;
    }
  }
  state = m_state;
  if (state->m_backDown) {
    Motor *motor = m_motor;
    int stiffness = motor->m_rearStiffness;
    int damping = motor->m_rearDamping;

    if (motor->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      if (motor->m_config.m_setups[motor->m_setup].m_suspension ==
          MotorSetup::SUSPENSION_MEDIUM) {
        stiffness += 1000;
        damping += 100;
      } else if (motor->m_config.m_setups[motor->m_setup].m_suspension ==
                 MotorSetup::SUSPENSION_HARD) {
        stiffness += 2000;
        damping += 200;
      }
    }
    if (lookingBack) {
      stiffness = stiffness * 2 / 3;
    }
    m_force.vy +=
        stiffness * (motor->m_rearRestTravel - state->m_backTravel) / 0x20000 +
        (-damping * (state->m_backTravel - m_lastState->m_backTravel) / m_dt >>
         5);
  }
}

/* A wheel's suspension travel (the front's with front set, else the
 * rear's) from the wheel's height: its speed limited both ways (not on the
 * road bikes), then kept within the motor's range, the wheel moved with
 * it. */
void CobjetMotoHumain::SuspensionTravel(int front) {
  if (front) {
    m_nextState->m_frontTravel =
        m_frontWheel.vy - m_frontGroundY + m_motor->m_frontTravelHalf;
    if (m_motorKind != MOTOR_ROAD && m_nextState->m_frontDown) {
      MotoState *next = m_nextState;
      int dt2 = m_dt2;
      int startTravel = m_state->m_frontTravel;
      int travelStep = next->m_frontTravel - startTravel;
      int perDt = 0x4000000 / dt2;
      int travelRate = MULSHIFT(travelStep, MULSHIFT(perDt, perDt, 13), 13);
      Motor *motor = m_motor;

      if (motor->m_compressRate < travelRate) {
        next->m_frontTravel =
            startTravel + MULSHIFT(motor->m_compressRate, dt2 * dt2, 26);
      } else if (travelRate < -motor->m_extendRate) {
        next->m_frontTravel =
            startTravel + MULSHIFT(-motor->m_extendRate, dt2 * dt2, 26);
        m_frontWheel.vy = m_nextState->m_frontTravel + m_frontGroundY -
                          m_motor->m_frontTravelHalf;
      }
    }
    if (m_nextState->m_frontTravel < m_motor->m_frontTravelMin) {
      m_nextState->m_frontTravel = m_motor->m_frontTravelMin;
      m_frontWheel.vy = m_nextState->m_frontTravel + m_frontGroundY -
                        m_motor->m_frontTravelHalf;
    } else {
      MotoState *next = m_nextState;
      int top = m_motor->m_frontTravelRange - m_motor->m_frontTravelTopGap;

      if (top < next->m_frontTravel) {
        next->m_frontTravel = top;
      }
    }
  } else {
    m_nextState->m_backTravel =
        m_rearWheel.vy - m_rearGroundY + m_motor->m_rearTravelHalf;
    if (m_motorKind != MOTOR_ROAD && m_nextState->m_backDown) {
      MotoState *next = m_nextState;
      int dt2 = m_dt2;
      int startTravel = m_state->m_backTravel;
      int travelStep = next->m_backTravel - startTravel;
      int perDt = 0x4000000 / dt2;
      int travelRate = MULSHIFT(travelStep, MULSHIFT(perDt, perDt, 13), 13);
      Motor *motor = m_motor;

      if (motor->m_compressRate < travelRate) {
        next->m_backTravel =
            startTravel + MULSHIFT(motor->m_compressRate, dt2 * dt2, 26);
      } else if (travelRate < -motor->m_extendRate) {
        next->m_backTravel =
            startTravel + MULSHIFT(-motor->m_extendRate, dt2 * dt2, 26);
        m_rearWheel.vy = m_nextState->m_backTravel + m_rearGroundY -
                         m_motor->m_rearTravelHalf;
      }
    }
    if (m_nextState->m_backTravel < m_motor->m_rearTravelMin) {
      m_nextState->m_backTravel = m_motor->m_rearTravelMin;
      m_rearWheel.vy =
          m_nextState->m_backTravel + m_rearGroundY - m_motor->m_rearTravelHalf;
    } else {
      MotoState *next = m_nextState;
      int top = m_motor->m_rearTravelRange - m_motor->m_rearTravelTopGap;

      if (top < next->m_backTravel) {
        next->m_backTravel = top;
      }
    }
  }
}

/* The old chunk_13 (docs/source_files.md) */

/* The game's code built with GCC 2.91.66: more of the bike
 * (docs/matching/issue-14-langimg-chunk13.md). */

/* A wheel's ground: its place coll moved to pos; off the surface (the move
 * clamped onto a wall's edge, not -1), pos at the wheel's ground height
 * groundY (not under 0), the normal straight up, and 0; on it, pos on the face
 * (its height if faceHeight, else pushed out of it), its normal, and 1.
 * CModuleMr3::RaceEntryStep does the same inline. */
int CobjetMotoHumain::GroundAt(CollPos *coll, Vector3 *pos, Vector3 *normal,
                               int groundY, int faceHeight) {
  Vector3 faceNormal, start;
  int onFace = 1;

  start = *pos;
  if (coll->Move(pos) != -1) {
    pos->Set(start);
    pos->vy = groundY;
    if (groundY < 0) {
      pos->vy = 0;
    }
    faceNormal.Set(0, ONE << 14, 0); // the normals' 4.26
    onFace = 0;
  } else if (faceHeight) {
    pos->vy = coll->m_face->Height(pos, &faceNormal);
  } else {
    coll->m_face->PushOut(pos, pos, &faceNormal);
  }
  normal->Set(faceNormal);
  return onFace;
}

/* The bike's wheels on the ground (from chunk_38): the front and back
 * contacts' points (frontPoint, rearPoint) and normals (frontNormal,
 * rearNormal), each taken when its normal points up. On a dirt or supercross
 * bike moving or on the ground with the front down, a wheelie or stoppie by
 * the slope across the bike (m_sideSlope) tilts the front point, which is then
 * put back on the ground. On the trial bikes, a step too high for a wheel
 * (frontBlocked, rearBlocked) bounces the velocity off it, and
 * m_falls[FALL_FRONT_WALL]/[FALL_BACK_WALL] hold the wheels back at a wall.
 * Then the wheels are kept within the suspension's travel (the other wheel
 * moved when one is pushed up), the middle set between them, a fall asked
 * (m_falls[FALL_FRONT_LANDING]/[FALL_BACK_LANDING]) when a wheel lands, the
 * ground's pitch (m_groundPitch), the ground's normal under the higher wheel
 * (m_groundNormal) and the pitch. */
void CobjetMotoHumain::GroundContacts(Vector3 *frontPos,
                                      Vector3 *frontFaceNormal,
                                      Vector3 *rearPos,
                                      Vector3 *rearFaceNormal) {
  Vector3 frontNormal;
  Vector3 rearNormal;
  Vector3 frontPoint;
  Vector3 rearPoint;
  Vector3 lastFrontNormal;
  Vector3 lastRearNormal;
  Vector3 frontMove; // the front wheel's move (then where it starts)
  Vector3 rearStart; // across the move (then where the rear wheel starts)
  Vector3 dir;
  Vector3 delta;
  Vector3 result;
  Vector3 probe;
  Vector3 probeNormal;
  Vector3 middle;
  int lastFrontGroundY;
  int lastRearGroundY;
  int hardHit;
  int stepHeight;
  int stepLength;
  int moved;

  frontNormal = *frontFaceNormal;
  frontNormal >>= 14;
  rearNormal = *rearFaceNormal;
  rearNormal >>= 14;
  frontPoint = *frontPos;
  frontPoint <<= 5;
  rearPoint = *rearPos;
  rearPoint <<= 5;
  lastFrontNormal = m_frontNormal;
  lastRearNormal = m_rearNormal;
  lastFrontGroundY = m_frontGroundY;
  lastRearGroundY = m_rearGroundY;
  if (frontNormal.vy > 0) {
    m_frontNormal.Set(frontNormal);
    m_frontGroundY = frontPoint.vy;
  }
  if (rearNormal.vy > 0) {
    m_rearNormal.Set(rearNormal);
    m_rearGroundY = rearPoint.vy;
  }
  m_sideSlopeOn = 0;
  m_sideSlope = 0;
  if (m_frontGroundY + m_motor->m_frontTravelHalf >= m_frontWheel.vy) {
    m_nextState->m_frontDown = 1;
  } else {
    m_nextState->m_frontDown = 0;
  }
  if (m_motorKind != MOTOR_ROAD && m_motorKind != MOTOR_TRIAL &&
      (m_throttleHeld || m_speed > METRES_PER_SECOND(6)) &&
      m_nextState->m_frontDown) {
    int sideSlope, slopeLimit, slopeSize, sign, outward, midY;
    Vector3 *deltaRef;
    Vector3 *resultRef;
    Vector3 *middleRef;

    frontMove.SetDiff(m_frontWheel, m_lastFrontWheel);
    frontMove >>= 5;
    rearStart.vx = frontMove.vz;
    rearStart.vy = 0;
    rearStart.vz = -frontMove.vx;
    rearStart.SetLength(12);
    sideSlope = rearStart.Dot(m_frontNormal, 12);
    slopeLimit = FIXED(1.0 / 3);
    if (m_motorKind == MOTOR_DIRT) {
      slopeLimit = FIXED(0.4);
    }
    slopeSize = sideSlope >= 0 ? sideSlope : -sideSlope;
    if (slopeSize > slopeLimit) {
      // A copy of slopeSize for the limit's test and the other arm's
      // difference, in $a3 as the original's (kept by OPAQUE, a workaround:
      // CSE merges it with slopeSize), made before the sign (its do { } while
      // (0), a workaround too, keeps sched1 from moving it above the copy;
      // docs/decomp.md, "Steering that stays")
      int slopeSizeCopy = slopeSize;

      OPAQUE(slopeSizeCopy);
      do {
        sign = 0;
      } while (0);
      if (sideSlope < 0) {
        sign = -1;
      } else if (sideSlope > 0) {
        sign = 1;
      }
      if (m_motorKind == MOTOR_DIRT) {
        if (slopeSizeCopy < slopeLimit + FIXED(0.3)) {
          sideSlope =
              (slopeSize - slopeLimit) * (slopeLimit + FIXED(0.3)) / FIXED(0.3);
          goto neg;
        }
      } else {
        sideSlope = ((slopeSizeCopy - slopeLimit) << 12) / (ONE - slopeLimit);
      neg:
        if (sign < 0) {
          sideSlope = -(sideSlope >= 0 ? sideSlope : -sideSlope);
        }
      }
      dir.Set(m_frontNormal);
      dir.vy = 0;
      dir.SetLength(12);
      delta.SetDiff(m_frontWheel, m_lastFrontWheel);
      frontMove.Set(delta);
      outward = frontMove.Dot(dir, 12);
      if (outward > 0) {
        if (m_motorKind == MOTOR_DIRT) {
          sideSlope = sideSlope * 2 / 3;
        } else {
          sideSlope = sideSlope / 2;
        }
      }
      m_lastFrontOnSurface1 = m_frontOnSurface1;
      {
        int surface = FrontSurface();

        slopeSize = sideSlope >= 0 ? sideSlope : -sideSlope;
        if (surface == 1) {
          m_frontOnSurface1 = surface;
        } else {
          m_frontOnSurface1 = 0;
        }
      }
      if (m_frontOnSurface1) {
        sideSlope = slopeSize * 3 / 2;
      } else if (m_motorKind == MOTOR_DIRT) {
        if (slopeSize > FIXED(0.4)) {
          sideSlope = (slopeSize - FIXED(0.4)) * 3 + FIXED(0.4);
        }
      } else if (slopeSize > ONE / 2) {
        sideSlope = slopeSize * 4 - FIXED(1.5);
      }
      if (sideSlope > ONE) {
        sideSlope = ONE;
      }
      if (sign < 0 && sideSlope > 0) {
        sideSlope = -sideSlope;
      }
      m_sideSlope = sideSlope;
      {
        // The product in a local after the store, so the store is scheduled
        // after the mflo (in the quotient's bgez's delay slot) and &result
        // after the division
        int push = (outward >= 0 ? outward : -outward) *
                   (sideSlope >= 0 ? sideSlope : -sideSlope) / ONE;

        resultRef = &result;
        deltaRef = &delta;
        resultRef->SetMul(push, dir);
      }
      deltaRef->SetDiv(*resultRef, ONE);
      resultRef->SetSum(m_frontWheel, *deltaRef);
      m_frontWheel.Set(result);
      probe = m_frontWheel;
      probe >>= 5;
      if (GroundAt((CollPos *)m_frontColl, &probe, &probeNormal, m_frontGroundY,
                   1)) {
        frontNormal.Set(probeNormal);
        frontNormal >>= 14;
        m_frontNormal.Set(frontNormal);
        frontPoint.Set(probe);
        frontPoint <<= 5;
        m_frontGroundY = frontPoint.vy;
        if (m_motorKind != MOTOR_DIRT) {
          m_frontWheel.vy = frontPoint.vy;
        }
      }
      midY = m_nextState->m_pos.vy;
      middleRef = &middle;
      Vector3 wheelSum = m_rearWheel + m_frontWheel;
      middleRef->SetDiv(wheelSum, 2);
      m_nextState->m_pos.Set(middle);
      if (m_motorKind == MOTOR_DIRT) {
        m_nextState->m_pos.vy = midY;
      }
      m_sideSlopeOn = 1;
    }
  }
  {
    int frontBlocked;
    int rearBlocked;

    frontBlocked = 0;
    rearBlocked = 0;
    frontMove = m_frontWheel;
    rearStart = m_rearWheel;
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
      hardHit = 0;
      stepHeight = 0;
      stepLength = m_speed * m_dt / ONE;
      stepLength <<= 5;
      if (m_frontNormal.vy < FIXED(2.0 / 3)) {
        int fwdSpeed = ForwardSpeed(0);

        if (fwdSpeed > 0) {
          int wheelY = m_frontWheel.vy;
          int stepMax = stepLength * 4;

          if (wheelY < lastFrontGroundY) {
            wheelY = lastFrontGroundY;
          }
          stepHeight = m_frontGroundY - wheelY;
          if (m_boostButton) {
            stepMax = stepLength << 6;
          }
          if (m_frontNormal.vy < FIXED(1.0 / 3) &&
              stepHeight > POSITION(0.125)) {
            frontBlocked = 1;
          } else if ((fwdSpeed > METRES_PER_SECOND(8) - 1 ||
                      !m_nextState->m_backDown) &&
                     (stepHeight > POSITION(0.5) || stepHeight > stepMax)) {
            frontBlocked = 1;
          }
        }
      } else {
        int rise = m_frontGroundY - m_frontWheel.vy;

        if (ForwardSpeed(0) > METRES_PER_SECOND(1) && rise > POSITION(0.5) &&
            stepLength * 2 < rise && !m_falls[FALL_BACK_WALL]) {
          frontBlocked = 1;
          hardHit = 1;
        }
      }
      if (!frontBlocked) {
        if (stepHeight > POSITION(0.5)) {
          int wheelY = m_frontWheel.vy;

          if (wheelY < lastFrontGroundY) {
            wheelY = lastFrontGroundY;
          }
          m_frontGroundY = wheelY + POSITION(0.5);
        }
      }
      if (frontBlocked) {
        if (m_nextState->m_backDown) {
          Vector3 *deltaRef = &delta;
          Vector3 *dirRef = &dir;

          m_frontGroundY = lastFrontGroundY;
          m_frontWheel.Set(m_lastFrontWheel);
          m_placedFrontWheel.Set(m_frontWheel);
          m_nextState->m_pos.vy += stepLength;
          deltaRef->SetDiff(m_frontWheel, m_nextState->m_pos);
          dirRef->SetDiff(m_nextState->m_pos, *deltaRef);
          m_rearWheel.Set(dir);
          m_pitchTorque.vx += stepLength / 3;
          delta.SetNeg(m_velocity);
          dir.SetDiv(delta, 2);
          m_velocity.Set(dir);
          if (ForwardSpeed(0) < METRES_PER_SECOND(4)) {
            dir.SetMul(-4, m_heading);
            m_velocity.Set(dir);
            m_velocity >>= 9;
          }
        } else {
          int intoFace;

          if (lastFrontGroundY < m_frontGroundY) {
            m_frontGroundY = lastFrontGroundY;
          }
          if (hardHit || (intoFace = m_frontNormal.Dot(m_velocity, 12)) > 0) {
            m_velocity.vx = -m_velocity.vx / 2;
            m_velocity.vz = -m_velocity.vz / 2;
          } else {
            /* &delta and &result in registers of their own before the
             * second call, &delta in $s3: the bike's pointer then
             * skips it */
            Vector3 *deltaRef;
            Vector3 *resultRef;

            dir = m_frontNormal;
            dir.MulFix(intoFace);
            deltaRef = &delta;
            resultRef = &result;
            probe.SetMul(3, dir);
            resultRef->SetDiv(probe, 2);
            deltaRef->SetDiff(m_velocity, *resultRef);
            m_velocity.Set(delta);
          }
        }
        UpdateSpeed();
        m_falls[FALL_FRONT_WALL] = 0;
      }
      hardHit = 0;
      if (m_rearNormal.vy < FIXED(1.0 / 3)) {
        int facing;

        dir = m_heading;
        dir.vy = 0;
        delta = m_velocity;
        delta.vy = 0;
        facing = m_rearNormal.Dot(m_heading, 26);
        if (dir.Dot(delta, 26) < 0 && facing > 0) {
          rearBlocked = 0;
          if (m_rearGroundY - m_rearWheel.vy > POSITION(1.0 / 32)) {
            rearBlocked = 1;
          }
        }
      } else {
        int rise = m_rearGroundY - m_rearWheel.vy;

        if (ForwardSpeed(0) < -METRES_PER_SECOND(1) && rise > POSITION(0.5) &&
            stepLength * 2 < rise && !m_falls[FALL_FRONT_WALL]) {
          rearBlocked = 1;
          hardHit = 1;
        }
      }
      if (rearBlocked && !frontBlocked) {
        int intoFace;

        if (hardHit || (intoFace = m_rearNormal.Dot(m_velocity, 12)) > 0) {
          dir.vx = -m_velocity.vx / 2;
          dir.vy = m_velocity.vy;
          dir.vz = -m_velocity.vz / 2;
        } else {
          Vector3 *resultRef;
          Vector3 *probeRef;

          delta = m_rearNormal;
          delta.MulFix(intoFace);
          resultRef = &result;
          probeRef = &probe;
          probeNormal.SetMul(3, delta);
          probeRef->SetDiv(probeNormal, 2);
          resultRef->SetDiff(m_velocity, *probeRef);
          dir.Set(result);
        }
        if (m_nextState->m_frontDown) {
          m_velocity.Set(dir);
          m_velocity.ScaleToLength(VELOCITY(0.5), 24);
        } else {
          m_velocity.Set(dir);
        }
        UpdateSpeed();
        if (m_speed < METRES_PER_SECOND(0.5)) {
          m_velocity.ScaleToLength(VELOCITY(0.5), 24);
          UpdateSpeed();
        }
      }
      if (m_frontNormal.vy < ONE / 4) {
        int facing = m_frontNormal.Dot(m_heading, 26);
        int fwdSpeed = ForwardSpeed(0);

        if (facing > 0 && (fwdSpeed > 0 || m_falls[FALL_FRONT_WALL])) {
          if (m_state->m_onGround) {
            m_falls[FALL_FRONT_WALL] = 1;
          }
        } else {
          m_falls[FALL_FRONT_WALL] = 0;
        }
      } else if (m_falls[FALL_FRONT_WALL] &&
                 m_frontWheel.vy <= m_frontGroundY &&
                 m_frontGroundY - POSITION(1.0 / 3) < m_frontWheel.vy) {
        m_falls[FALL_FRONT_WALL] = 0;
      }
      if (m_rearNormal.vy < ONE / 4) {
        if (m_rearNormal.Dot(m_heading, 26) < 0) {
          int fwdSpeed = ForwardSpeed(0);

          if (m_state->m_onGround && fwdSpeed < METRES_PER_SECOND(1) &&
              fwdSpeed >= -(METRES_PER_SECOND(2) - 1)) {
            m_falls[FALL_BACK_WALL] = 1;
          }
        } else {
          m_falls[FALL_BACK_WALL] = 0;
        }
      } else if (m_falls[FALL_BACK_WALL] && m_rearWheel.vy <= m_rearGroundY &&
                 m_rearGroundY - POSITION(1.0 / 3) < m_rearWheel.vy) {
        m_falls[FALL_BACK_WALL] = 0;
      }
      if (m_falls[FALL_FRONT_WALL] && lastFrontGroundY < m_frontGroundY) {
        m_frontGroundY = lastFrontGroundY;
        m_frontNormal.Set(lastFrontNormal);
        if (ForwardSpeed(0) > 0 && m_frontWheel.vy < m_rearWheel.vy) {
          dir.SetDiff(m_lastFrontWheel, m_frontWheel);
          dir.vy = 0;
          if (m_frontNormal.Dot(dir, 17) > 0) {
            m_frontWheel += dir;
            m_state->m_pos += dir;
            m_rearWheel += dir;
          }
        }
      }
      if (m_falls[FALL_BACK_WALL] && lastRearGroundY < m_rearGroundY) {
        m_rearGroundY = lastRearGroundY;
        m_rearNormal.Set(lastRearNormal);
        if (m_frontWheel.vy > m_rearWheel.vy) {
          dir.SetDiff(m_lastRearWheel, m_rearWheel);
          dir.vy = 0;
          if (m_rearNormal.Dot(dir, 17) > 0) {
            m_frontWheel += dir;
            m_state->m_pos += dir;
            m_rearWheel += dir;
          }
        }
      }
    }
    SuspensionTravel(1);
    moved = 0;
    {
      Motor *motor = m_motor;
      int groundY = m_frontGroundY;
      int wheelY = m_frontWheel.vy;
      int lowest = motor->m_frontTravelMin + groundY - motor->m_frontTravelHalf;

      if (lowest >= wheelY) {
        m_frontWheel.vy = lowest;
        m_nextState->m_frontDown = 1;
        if (m_motorKind != MOTOR_ROAD) {
          // the front wheel read first, as the original loads it
          int frontY = m_frontWheel.vy;
          int midY = m_nextState->m_pos.vy;
          int rearY = m_rearWheel.vy;

          m_rearWheel.vy = midY - (frontY - midY);
          if (rearY < m_rearWheel.vy) {
            m_rearWheel.vy = rearY;
          } else {
            moved = 1;
          }
        }
      } else if (groundY + motor->m_frontTravelHalf -
                     motor->m_frontTravelTopGap >=
                 wheelY) {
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
      Motor *motor = m_motor;
      int groundY = m_rearGroundY;
      int wheelY = m_rearWheel.vy;
      int lowest = motor->m_rearTravelMin;
      lowest += groundY;
      lowest -= motor->m_rearTravelHalf;

      if (lowest >= wheelY) {
        m_rearWheel.vy = lowest;
        m_nextState->m_backDown = 1;
        if (m_motorKind != MOTOR_ROAD) {

          if (!m_nextState->m_frontDown) {
            int liftBoth = m_velocity.vy > -VELOCITY(1);

            if (!m_lastState->m_onGround && m_airTime > 200) {
              liftBoth = 0;
            }
            if (m_braking) {
              liftBoth = 0;
            }
            if (liftBoth) {
              int rise = m_rearWheel.vy - rearStart.vy;

              if (rise > 0) {
                m_nextState->m_pos.vy += rise;
                m_frontWheel.vy += rise;
              }
            } else {
              int frontY = m_frontWheel.vy;
              int mirroredY = m_nextState->m_pos.vy +
                              (m_nextState->m_pos.vy - m_rearWheel.vy);

              m_frontWheel.vy = mirroredY;
              if (frontY < mirroredY) {
                m_frontWheel.vy = frontY;
              } else {
                Motor *frontMotor = m_motor;
                int frontGroundY = m_frontGroundY;
                int frontLowest = frontMotor->m_frontTravelMin + frontGroundY -
                                  frontMotor->m_frontTravelHalf;

                moved = 1;
                if (frontLowest >= mirroredY) {
                  m_frontWheel.vy = frontLowest;
                  m_nextState->m_frontDown = 1;
                } else if (frontGroundY + frontMotor->m_frontTravelHalf -
                               frontMotor->m_frontTravelTopGap >=
                           mirroredY) {
                  m_nextState->m_frontDown = 1;
                } else {
                  m_nextState->m_frontDown = 0;
                }
              }
            }
          }
        }
      } else if (groundY + motor->m_rearTravelHalf -
                     motor->m_rearTravelTopGap >=
                 wheelY) {
        m_nextState->m_backDown = 1;
      } else {
        m_nextState->m_backDown = 0;
      }
    }
    if (!m_landingFalls) {
      if (m_motorKind == MOTOR_TRIAL) {
        if (!frontBlocked) {
          int rise =
              (m_rearWheel.vy + m_frontWheel.vy) / 2 - m_nextState->m_pos.vy;

          if (rise >= 0) {
            m_nextState->m_pos.vy += rise;
          }
        }
      } else if (m_nextState->m_backDown || m_nextState->m_frontDown) {
        m_nextState->m_pos.vy = (m_rearWheel.vy + m_frontWheel.vy) / 2;
      }
    } else if (m_falls[FALL_FRONT_LANDING] && m_nextState->m_frontDown) {
      m_entry->m_crashAsk = RaceEntry::CRASH_FRONT_WHEEL;
      m_falls[FALL_FRONT_LANDING] = 0;
      m_falls[FALL_FRONT_WALL] = 0;
      m_falls[FALL_BACK_WALL] = 0;
    } else if (m_falls[FALL_BACK_LANDING] && m_nextState->m_backDown) {
      m_entry->m_crashAsk = RaceEntry::CRASH_BACK_WHEEL;
      m_falls[FALL_BACK_LANDING] = 0;
      m_falls[FALL_FRONT_WALL] = 0;
      m_falls[FALL_BACK_WALL] = 0;
    }
    {
      int len;

      dir.SetDiff(m_frontWheel, m_rearWheel);
      dir.vy = m_frontGroundY - m_rearGroundY;
      dir >>= 5;
      len = dir.Length();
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
      int pitch;

      result.SetDiff(m_frontWheel, m_rearWheel);
      delta.Set(result);
      delta.SetLength(17);
      delta.vy >>= 5;
      pitch = -delta.vy;
      {
        int clamped = pitch < -FIXED(0.9)  ? -FIXED(0.9)
                      : pitch > FIXED(0.9) ? FIXED(0.9)
                                           : pitch;

        m_pitch = clamped;
      }
    }
  }
}

/* On both wheels (CobjetMotoHumain::Landing): a velocity going into the
 * ground (of normal normal) turned along it, by share of the difference (the
 * suspension's share, all of it in some cases), less a margin by the motor's
 * kind and setup; its length kept if it grew (or if keepLength), and cut at
 * speed by the motor's m_dropLoss. 1 when it changed. */
int CobjetMotoHumain::FollowGround(Vector3 *velocity, Vector3 normal, int share,
                                   int keepLength) {
  int changed;
  int dot = velocity->Dot(normal, 12);

  changed = 0;
  if (dot < 0) {
    int len = velocity->ExactLength();
    int planeVy = 0; // the y that puts the velocity in the ground's plane
    int oldVy, push;
    int margin, kind, divisor;

    if (normal.vy) {
      planeVy = -MathShlDiv(MULSHIFT(velocity->vx, normal.vx, 12) +
                                MULSHIFT(velocity->vz, normal.vz, 12),
                            12, normal.vy);
    }
    oldVy = velocity->vy;
    push = planeVy - oldVy;
    if (gRace->m_race->m_settings->m_discipline ==
        RaceSettings::DISCIPLINE_FREESTYLE) {
      if (push > VELOCITY(0.5)) {
        push -= VELOCITY(0.5);
      } else {
        push = 0;
      }
      if (m_groundTime >= 200) {
        if (normal.vy >= 0xFC1) { // about level
          share = ONE / 8;
        } else {
          share = ONE;
        }
      } else {
        share = ONE / 8;
      }
    }
    kind = m_motorKind;
    if (kind == MOTOR_DIRT) {
      share = ONE;
      margin = 8; // m/s (<< 17 to the velocity's units)
      divisor = 8;
      if (m_motor->m_usesSetup) {
        int suspension =
            m_motor->m_config.m_setups[m_motor->m_setup].m_suspension;

        if (suspension == MotorSetup::SUSPENSION_SOFT) {
          margin = 6;
        } else if (suspension == MotorSetup::SUSPENSION_MEDIUM) {
          margin = 8;
          divisor = 7;
        } else if (suspension == MotorSetup::SUSPENSION_HARD) {
          margin = 10;
          divisor = 6;
        }
      }
      if (push > margin << 17) {
        push -= margin << 17;
      } else {
        push /= divisor;
      }
    } else if (kind == MOTOR_TRIAL) {
      share = ONE;
      if (push > VELOCITY(8)) {
        push -= VELOCITY(8);
      } else {
        push /= 16;
      }
    }
    if (push) {
      if (share != ONE) {
        push = MULSHIFT(push, share, 12);
      }
      if (push) {
        int grew, newLen;

        changed = 1;
        velocity->vy = oldVy + push;
        newLen = velocity->ExactLength();
        grew = newLen ? (keepLength || newLen > len + VELOCITY(1.0 / 16)) : 0;
        if (grew) {
          velocity->ScaleToLength(len, 24);
          if (m_speed > METRES_PER_SECOND(5)) {
            int loss = push >> 5;

            loss = ONE - loss / m_motor->m_dropLoss;

            if (loss < FIXED(0.75)) {
              loss = FIXED(0.75);
            }
            {
              int vy = velocity->vy;

              velocity->MulFix(loss);
              velocity->vy = vy;
            }
          }
        }
      }
    }
  }
  return changed;
}

/* The same on one wheel: the velocity's vertical part eased towards the
 * ground's plane, by less off the road. 1 when it changed. */
int CobjetMotoHumain::FollowGround1(Vector3 *velocity, Vector3 normal) {
  int changed = 0;
  int len, push;

  if (velocity->Dot(normal, 17)) {
    len = velocity->ExactLength();
    push = 0;
    if (normal.vy) {
      push = -MathShlDiv(MULSHIFT(velocity->vx, normal.vx, 12) +
                             MULSHIFT(velocity->vz, normal.vz, 12),
                         12, normal.vy);
    }
    push -= velocity->vy;
    if (m_offRoad) {
      push /= 16;
    } else if (push > 0) {
      if (push > VELOCITY(8)) {
        push -= VELOCITY(8);
      } else if (push > VELOCITY(0.5)) {
        push /= 5;
      } else {
        push >>= 6;
      }
    } else if (push < -VELOCITY(3)) {
      push = -VELOCITY(3);
    } else if (push < -VELOCITY(0.5)) {
      push /= 2;
    } else {
      push /= 64;
    }
    if (push) {
      velocity->vy += push;
      if (velocity->ExactLength() > VELOCITY(1)) {
        velocity->ScaleToLength(len, 25);
      }
      changed = 1;
    }
  }
  return changed;
}

// The rate's old value saved before the rate is computed: with the store in
// between, the channel's value is read again after its test, as the original.
// The Ease's rates and leads are tuning values.
void CobjetMotoHumain::CrouchStep(int pitchInput, int analog) {
  if (m_motorKind != MOTOR_ROAD) {
    int lastValue, held, rate;
    u8 kind;

    m_crouch.m_rate = 0x428;
    m_crouch.m_lead = 0x249;
    held = (m_state->m_buttons & MotoState::BUTTON_DOWN) != 0;
    lastValue = m_crouch.m_value;
    if (held && analog && pitchInput < BIKE_CONTROLS_AXIS_MAX / 2) {
      held = 0;
    }
    kind = m_motorKind;
    if ((u32)(kind - MOTOR_DIRT) < 2 && m_braking) { // the dirt bikes
      if (m_frontNormal.vy < 0xF80 || m_rearNormal.vy < 0xF80) {
        m_crouchForced = 1;
      }
      if ((s8)kind == MOTOR_DIRT && m_speed <= METRES_PER_SECOND(15) - 1) {
        m_crouchForced = 0;
      }
    }
    if (m_crouchForced) {
      held = 1;
    }
    if (m_state->m_onGround) {
      if (held && (!m_crouchState ||
                   (m_crouchState == CROUCH_RISING && m_crouchRate > 0 &&
                    m_crouchRate - m_lastCrouchRate < 0))) {
        m_crouchState = CROUCH_GOING_DOWN;
      }
      if (m_crouchState == CROUCH_GOING_DOWN) {
        if (held) {
          if (m_crouchForced && m_speed <= METRES_PER_SECOND(8) - 1) {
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
        m_crouch.m_target = ONE;
        m_crouch.Step(m_frameMs);
      } else if (m_crouchState == CROUCH_RISING) {
        m_crouch.m_lead = 0x400;
        m_crouch.m_rate = 0x451;
        m_crouch.m_target = ONE;
        m_crouch.Step(m_frameMs);
      }
    } else {
      m_crouch.m_lead = 0x400;
      m_crouch.m_rate = 0x451;
      m_crouchState = CROUCH_RISING;
      m_crouch.m_target = ONE;
      m_crouch.Step(m_frameMs);
    }
    // rising, either way
    if ((u32)(m_crouchState - CROUCH_RISING) < 2 && m_crouch.m_value > 0xFE0) {
      m_crouch.m_value = ONE;
      m_crouchState = CROUCH_UP;
    }
    m_lastCrouchRate = m_crouchRate;
    rate = ((m_crouch.m_value - lastValue) << 12) / m_dt;
    m_crouchRate = rate;
    if (m_state->m_onGround) {
      m_flatTakeoff = 0;
      if (!m_nextState->m_onGround) {
        if (rate) {
          m_takeoffCrouchRate = rate;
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

// Small speeds (within 0.01 m/s) cut to 0
static inline int DeadZone(int speed) {
  return speed < -VELOCITY(0.01)      ? speed
         : speed < VELOCITY(0.01) + 1 ? 0
                                      : speed;
}

/* A landing's speed gained or lost (m/s in 4.12, below 0 lost), shown on the
 * bike's screen as "+n" in green or "-n" in red, in the units chosen, when it's
 * big enough (not in freestyle or trial), for the bike's race entry (its index
 * in the race, its screen's). The thresholds are whole units: 6 km/h, 4 mph
 * (and 6 to be shown). */
void RaceEntry::ShowLandingSpeed(int speed) {
  CModuleMr3 *race = gRace;
  int index = m_index;

  if (!race->m_replaying && gGameState.m_mode != GameState::MODE_TRIAL &&
      gGameState.m_mode != GameState::MODE_FREESTYLE && race && index != -1) {
    char sign = '+';
    int colour = RGB(0, 0xFF, 0);
    int shown;

    if (speed < 0) {
      speed = -speed;
      colour = RGB(0xFF, 0, 0);
      sign = '-';
    }
    gTextWork[0] = sign;
    shown = SpeedInUnits(speed);
    // km/h or mph, read through gGameStatePtr (as the original: a load, not a
    // la)
    if (((GameState *)gGameStatePtr)->m_settings.m_speedUnits) {
      if (shown < 6) {
        return;
      }
      sprintf(&gTextWork[1], "%d KMH", shown);
    } else if (shown >= 4) {
      sprintf(&gTextWork[1], "%d MPH", shown);
    }
    if (shown >= 6) {
      HudText *text;

      gHudVisibleList->RemoveId(index + 1);
      // the screen's middle (a fraction of its width, << 12), 0x38 pixels down
      text = gHudVisibleList->AddText(gRace->m_hudScreen[index], gTextWork,
                                      (ONE / 2) << 12, 0x38, colour, index + 1);
      if (text) {
        text->m_font = 18; // Vrm::s_table's
        text->m_align = Font::ANCHOR_X_MIDDLE;
        text->m_life = SECONDS(2);
        text->m_mask = CModule::FLAG_VISIBLE;
      }
    }
  }
}

/* The bike's state on the ground stepped: its landing measured (the fall's
 * slope m_takeoffSlope, the shake m_landingJolt), whether it crashes (its
 * entry's m_crashAsk: RaceEntry::CRASH_*), the landing's loss or boost from the
 * landing's slope, then CobjetMotoHumain::CrouchStep, and on the ground the
 * suspension's grip handed to CobjetMotoHumain::FollowGround (on both wheels)
 * or CobjetMotoHumain::FollowGround1 (on one). The wheels' fractions: the
 * first in a variable of its own (frontCompression, so that it stays local to
 * the block) and each divisor in its own (frontRange, rearRange). The
 * MOTOR_SUPERCROSS test's constant is a local set just before the velocity's
 * address (velocity): it is then loaded ahead of m_motorKind and gets the
 * original's $a1, and velocity stays right after the second division (the
 * halving's sra goes in the test's delay slot). The second argument is copied
 * into a local for CobjetMotoHumain::CrouchStep (the two arguments' saved
 * registers come out as the original's). The second normal's sum is in a block
 * of its own, so its address is taken after the call (an inline's parameter
 * would be computed before it and kept in $s0), with an unused vector before it
 * so that it lands at 0x40, past the 0x30 the argument copy for
 * CobjetMotoHumain::FollowGround1 takes again. The pitch's limits are 4.12
 * radians, the crash's grace and air times ms. */
void CobjetMotoHumain::Landing(int pitchInput, int analog) {
  Vector3 normal;
  MotoState *next, *nextAfter;
  Motor *motor;
  int analogCopy = analog;

  if (m_motorKind == MOTOR_ROAD) {
    int surface;

    // surfaces 1 to 3: off the road
    if ((surface = FrontSurface()) < 4 && surface > 0) {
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
  next = m_nextState;
  m_unused144 = 0;
  if (next->m_frontDown && next->m_backDown) {
    next->m_onGround = 1;
  } else if (next->m_frontDown || next->m_backDown) {
    next->m_onGround = 1;
  } else {
    next->m_onGround = 0;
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
    int crash = 0;
    int crashKind = RaceEntry::CRASH_FRONT_WHEEL;
    int crashGrace;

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
        if (m_takeoffPitch < -FIXED(0.9) && m_velocity.vy < -VELOCITY(5) &&
            m_airTime > 300) {
          crash = 1;
          crashKind = RaceEntry::CRASH_BACK_WHEEL;
        }
      }
    }
    if (m_inAir && m_nextState->m_frontDown && m_nextState->m_backDown) {
      int volume;
      u8 kind;

      m_inAir = 0;
      m_groundTime = 0;
      if (m_airTime > 200) {
        m_landed = 1;
      }
      volume = abs(m_takeoffSlope) * (m_speed / ONE) / 8 * 255 / ONE;
      if (volume > 255) {
        volume = 255;
      }
      m_landVolume = volume;
      kind = m_motorKind;
      m_landingBoost = 0;
      m_landingJolt = 0;
      m_landingLoss = 0;
      if (m_motorKind != MOTOR_ROAD && m_motorKind != MOTOR_TRIAL) {
        int pitchChange = m_pitch - m_takeoffPitch;
        int landTime = m_touchdownTime + m_frameMs;
        int pitchRate = pitchChange * SECONDS(1) / landTime;
        int minAirTime;

        int rateLimit = 15000;

        if (!gGameState.m_difficulty) {
          rateLimit = 27000;
        }
        Motor *setupMotor = m_motor;

        if (setupMotor->m_usesSetup &&
            setupMotor->m_config.m_setups[setupMotor->m_setup].m_suspension ==
                MotorSetup::SUSPENSION_SOFT) {
          rateLimit += 10000;
          pitchChange -= pitchChange / 5;
        }
        if ((s8)kind == MOTOR_DIRT) {
          rateLimit += 12000;
        }
        if (abs(pitchRate) > rateLimit || pitchChange < -3600) {
          crash = 1;
          crashKind = RaceEntry::CRASH_FRONT_WHEEL;
        } else if (pitchChange > 2600) {
          crash = 1;
          crashKind = RaceEntry::CRASH_BACK_WHEEL;
        }
        if (!crash) {

          Vector3 normalSum = m_frontNormal + m_rearNormal;
          normal.Set(normalSum);
          normal.SetLength(12);
          if (normal.vy > 0xFE0 &&
              abs(m_frontGroundY - m_rearGroundY) < POSITION(0.125)) {
            int changeSize = abs(pitchChange);

            if (changeSize > 400) {
              int lossScale = 3200;

              if (pitchChange > 0) {
                lossScale = 2200;
              }
              m_landingLoss = ((changeSize - 400) << 11) / lossScale;
              m_landingLoss = m_landingLoss < 0         ? 0
                              : m_landingLoss > ONE / 2 ? ONE / 2
                                                        : m_landingLoss;
            }
          } else if (m_pitch > 0 || m_frontGroundY < m_rearGroundY) {
            if (m_throttleHeld && m_airTime > 200) {
              m_landingLoss = -abs(m_pitch);
              m_landingLoss = m_landingLoss < -ONE ? -ONE
                              : m_landingLoss > 0  ? 0
                                                   : m_landingLoss;
            }
          } else if (m_pitch < 0 && m_airTime > 200) {
            int slopeSum = m_takeoffSlope + m_pitch;

            m_landingLoss =
                abs(slopeSum) / 2 + abs(pitchChange * slopeSum / 2) / ONE;
            m_landingLoss = m_landingLoss < 0         ? 0
                            : m_landingLoss > ONE / 2 ? ONE / 2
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
        minAirTime = SECONDS(1);
        if (m_speed) {
          minAirTime = 6000 / m_speed / ONE;
        }
        minAirTime = minAirTime < 180          ? 180
                     : minAirTime > SECONDS(1) ? SECONDS(1)
                                               : minAirTime;
        if (m_airTime < minAirTime) {
          crash = 0;
        }
      }
      if (gRace->m_race->m_settings->m_discipline ==
              RaceSettings::DISCIPLINE_TRIAL &&
          (m_frontWheel.vy < POSITION(0.1) || m_rearWheel.vy < POSITION(0.1)) &&
          m_airTime > 180) {
        crash = 1;
        crashKind = m_velocity.Dot(m_heading, 26) > 0
                        ? RaceEntry::CRASH_FRONT_WHEEL
                        : RaceEntry::CRASH_BACK_WHEEL;
        // surface 6: m_surface6Armed's (its meaning isn't known)
        if (!m_surface6Armed || (FrontSurface() != 6 && RearSurface() != 6) ||
            m_entry->PathDone()) {
          crash = 0;
        }
      }
    }
    crashGrace = m_motorKind == MOTOR_TRIAL ? SECONDS(2) : SECONDS(3);
    if (crash) {
      if ((u32)m_sinceCrash < (u32)crashGrace) {
        crash = 0;
      }
      if (crash) {
        m_inAir = 0;
        m_groundTime = 0;
        ((SVector *)&normal)->Zero();
        m_entry->m_crashAsk = crashKind;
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
  CrouchStep(pitchInput, analogCopy);
  nextAfter = m_nextState;
  if (nextAfter->m_frontDown && nextAfter->m_backDown) {
    if (m_motorKind != MOTOR_ROAD) {
      Vector3 *velocity;
      int followShare, grip, shareMax, rearCompression, frontRange,
          frontCompression, rearRange;

      {
        Vector3 unused UNUSED;

        Vector3 normalSum = m_frontNormal + m_rearNormal;
        normal.Set(normalSum);
      }
      normal.SetLength(12);
      motor = m_motor;
      frontRange = motor->m_frontTravelRange - motor->m_frontTravelTopGap -
                   motor->m_frontTravelMin;
      frontCompression =
          ((m_nextState->m_frontTravel - motor->m_frontTravelMin) << 12) /
          frontRange;
      rearRange = motor->m_rearTravelRange - motor->m_rearTravelTopGap -
                  motor->m_rearTravelMin;
      rearCompression =
          ((m_nextState->m_backTravel - motor->m_rearTravelMin) << 12) /
          rearRange;
      int supercross = MOTOR_SUPERCROSS; // in a register, as the original
      velocity = &m_velocity;
      frontCompression = ONE - frontCompression;
      rearCompression = ONE - rearCompression;
      followShare = (rearCompression + frontCompression) / 2;
      if (m_motorKind == supercross) {
        shareMax = ONE;
        if (motor->m_usesSetup) {
          if (gGameState.m_mode == GameState::MODE_QUICK_ARCADE) {
            shareMax = FIXED(0.3);
          } else {
            int suspension =
                motor->m_config.m_setups[motor->m_setup].m_suspension;

            if (suspension == MotorSetup::SUSPENSION_SOFT) {
              shareMax = ONE / 2;
            } else if (suspension == MotorSetup::SUSPENSION_MEDIUM) {
              shareMax = FIXED(0.4);
            } else {
              shareMax = FIXED(0.3);
            }
          }
        }
        if (m_speed < METRES_PER_SECOND(6) || followShare < FIXED(0.75)) {
          followShare = 0;
        } else {
          followShare = (followShare - FIXED(0.75)) * 4;
          if (shareMax < followShare) {
            followShare = shareMax;
          }
        }
      } else {
        followShare += ONE / 2;
        followShare = followShare < 0     ? 0
                      : followShare > ONE ? ONE
                                          : followShare;
        if (m_groundTime < 200 || normal.vy > 0xF80) {
          followShare = ONE / 32;
        }
      }
      if (m_crouchForced && followShare > FIXED(2.0 / 3)) {
        followShare = FIXED(2.0 / 3);
      }
      grip = followShare < 0 ? 0 : followShare > ONE ? ONE : followShare;
      if (FollowGround(velocity, normal, grip, 0)) {
        UpdateSpeed();
      }
      if (m_groundTime < 400 && !m_entry->m_crashAsk) {
        int loss, speedChange;

        if (m_airBraked && m_speed) {
          m_airBraked = 0;
          // 1.4 m/s off, as a share of the speed
          m_landingLoss -= (METRES_PER_SECOND(1.4) << 12) / m_speed;
        }
        loss = m_landingLoss;
        // shown from a change of 2 or 3 (4.12 m/s)
        if (loss <= 0) {
          speedChange = m_speed * -loss / ONE;
          if (speedChange >= 2) {
            m_entry->ShowLandingSpeed(speedChange);
          }
        } else {
          speedChange = m_speed * loss / ONE;
          if (speedChange >= 3) {
            m_entry->ShowLandingSpeed(-speedChange);
          }
        }
        if (m_landingLoss) {
          velocity->MulFix(ONE - m_landingLoss);
          m_landingLoss = 0;
          UpdateSpeed();
        }
      } else {
        m_landingLoss = 0;
      }
    } else if (m_speed > 0) {
      Vector3 *frontNormal = &m_frontNormal;
      Vector3 *velocity = &m_velocity;
      int frontInto = frontNormal->Dot(*velocity, 17);
      Vector3 *rearNormal = &m_rearNormal;

      if (rearNormal->Dot(*velocity, 17) < frontInto) {
        normal.Set(*frontNormal);
      } else {
        normal.Set(*rearNormal);
      }
      if (FollowGround1(velocity, normal)) {
        UpdateSpeed();
      }
    }
  }
  m_floorNormal.Set(m_groundNormal);
}

void CobjetMotoHumain::UpdateSpeed() {
  Vector3 *velocity;

  m_velocity.vx = DeadZone(m_velocity.vx);
  m_velocity.vy = DeadZone(m_velocity.vy);
  m_velocity.vz = DeadZone(m_velocity.vz);
  velocity = &m_velocity;
  m_speed = velocity->Length() >> 5;
  if ((m_lastState->m_onGround || m_state->m_onGround) &&
      m_topSpeed < m_speed) {
    m_speed = m_topSpeed;
    velocity->ScaleToLength(abs(m_topSpeed << 5), 24);
  }
  if (m_speed) {
    m_fwdSpeedValid = 0;
  } else {
    SetForwardSpeed(0);
    m_fwdSpeedValid = 1;
    m_velocity.Zero();
  }
}

int CobjetMotoHumain::ForwardSpeed(MotoState *state) {
  Vector3 forward, normal;
  int speed;

  if (!state) {
    if (m_fwdSpeedValid) {
      return m_fwdSpeed;
    }
    state = m_state;
  }
  if (!m_speed) {
    m_fwdSpeedValid = 1;
    return 0;
  }
  forward = m_forward;
  forward >>= 14;
  if (state->m_onGround) {
    if (state->m_backDown) {
      normal.Set(m_rearNormal);
    } else if (state->m_frontDown) {
      normal.Set(m_frontNormal);
    }
    forward.PlaneY(normal);
    forward.SetExactLength(12);
  }
  m_fwdSpeed = speed = m_velocity.Dot(forward, 12) >> 5;
  m_fwdSpeedValid = 1;
  if (m_speed < abs(speed)) {
    if (speed < 0) {
      m_fwdSpeed = -m_speed;
    } else {
      m_fwdSpeed = m_speed;
    }
  }
  return m_fwdSpeed;
}

void CobjetMotoHumain::SetForwardSpeed(int speed) { m_fwdSpeed = speed; }

void CobjetMotoHumain::SteerHeading() {
  m_steerHeading.Set(m_heading);
  if ((u32)((u8)m_motorKind - MOTOR_DIRT) < 2 && m_steerAngle) {
    m_steerHeading.TurnSide(26, m_steerAngle, 12);
  }
}

// The two axes along the ground the velocity is split on
// (CobjetMotoHumain::VelocityStep): for the second and third motor kinds from
// the heading, otherwise m_forward and m_up
void CobjetMotoHumain::GroundAxes(Vector3 *a, Vector3 *c) {
  if ((u32)((u8)m_motorKind - MOTOR_DIRT) < 2) {
    Vector3 h, u, w;
    Vector3 *pw = &w;
    Vector3 *pu = &u;

    h = m_heading;
    a->Set(h);
    pw->SetPerpY(*a);
    pu->SetNeg(*pw);
    pu->SetExactLength(26);
    pw->SetCrossShiftCall(*pu, *a, 26);
    c->Set(w);
    c->SetExactLength(26);
  } else {
    a->Set(m_forward);
    c->Set(m_up);
  }
}

/* The value at p brought towards 0 by k, scaled by how far the heading's
 * side is from the vector between 0x254 and 0x260 (their dot product);
 * past 0 it stops there. Each new value is stored and tested in one
 * statement (`t = *p = ...`), as the original keeps it in one register. */
void CobjetMotoHumain::SlopeDamp(int *p, int k) {
  Vector3 a;
  int dot, v, t;

  a.vy = 0;
  a.vx = m_heading.vz;
  a.vz = -m_heading.vx;
  Vector3 d = m_frontNormal + m_rearNormal;
  d.SetLength(12);
  dot = a.Dot(d, 26);
  v = *p;
  if (v > 0) {
    if (dot >= 0) {
      t = *p = v - MULSHIFT(abs(k), 0x1000 - dot / 2, 12);
      if (t < 0) {
        *p = 0;
      }
    } else {
      t = *p = v - abs(k);
      if (t < 0) {
        *p = 0;
      }
      if (*p) {
        *p -= MULSHIFT(*p, dot * dot / 4096, 12);
      }
    }
  } else if (v < 0) {
    if (dot <= 0) {
      t = *p = v + MULSHIFT(abs(k), dot / 2 + 0x1000, 12);
      if (t > 0) {
        *p = 0;
      }
    } else {
      t = *p = v + abs(k);
      if (t > 0) {
        *p = 0;
      }
      if (*p) {
        *p -= MULSHIFT(*p, dot * dot / 4096, 12);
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
 * (m_lastVelocity) along the heading gives 0x0F4. `pt` only for the final sum:
 * as a pointer set before the two additions it takes $s0, and `&s` $s1, as the
 * original's. */
void CobjetMotoHumain::VelocityStep() {
  Vector3 f, a, c, pa, pc, n, pn, t;
  int dn;
  int k = m_motor->m_mass * 1000;
  int q = k / m_frameMs;
  Vector3 *v;

  f.vx = MathShlDiv(m_force.vx * m_frameMs, 17, k);
  f.vy = (m_force.vy << 14) / q * 8;
  f.vz = MathShlDiv(m_force.vz * m_frameMs, 17, k);
  v = &m_velocity;
  *v += f;
  if (!m_state->m_onGround) {
    UpdateSpeed();
    f.vz = (m_drag.vz << 12) / q;
    if (m_speed > 0) {
      m_speed -= f.vz;
      if (m_speed < 0) {
        m_speed = 0;
      }
    } else if (m_speed < 0) {
      m_speed += f.vz;
      if (m_speed > 0) {
        m_speed = 0;
      }
    }
    v->ScaleToLength(abs(m_speed << 5), 24);
  } else {
    int da, dc, on;
    Vector3 *pt;

    a.Zero();
    c.Zero();
    GroundAxes(&a, &c);
    da = v->Dot(a, 26);
    pa = a;
    pa.MulShift(da, 26);
    dc = v->Dot(c, 26);
    pc = c;
    pc.MulShift(dc, 26);
    n.SetCrossShiftCall(c, a, 26);
    dn = v->Dot(n, 26);
    pn = n;
    pn.MulShift(dn, 26);
    f.vx = MathShlDiv(m_drag.vx, 17, q);
    f.vy = 0;
    f.vz = MathShlDiv(m_drag.vz, 17, q);
    if (da > 0) {
      da -= abs(f.vz);
      if (da < 0) {
        da = 0;
      }
    } else if (da < 0) {
      da += abs(f.vz);
      if (da > 0) {
        da = 0;
      }
    }
    if (m_motorKind != MOTOR_ROAD) {
      SlopeDamp(&dn, f.vx);
    } else if (dn > 0) {
      dn -= abs(f.vx);
      if (dn < 0) {
        dn = 0;
      }
    } else if (dn < 0) {
      dn += abs(f.vx);
      if (dn > 0) {
        dn = 0;
      }
    }
    if (m_state->m_frontDown && m_state->m_backDown) {
      if (m_gearTopSpeed << 5 < da) {
        da = m_gearTopSpeed << 5;
      }
      if (m_topSpeed << 5 < dn) {
        dn = m_topSpeed << 5;
      }
    }
    if (m_frontOnSurface4) {
      if (m_surface4Speed < 0) {
        m_surface4Speed = da;
        if (da > 0x120000) {
          m_surface4Speed = 0x120000;
        }
      } else if (da < m_surface4Speed ||
                 (m_surface4Speed < 0x80000 && m_surface4Speed < da)) {
        m_surface4Speed = da;
      }
      if (m_surface4Speed < 0x60000) {
        m_surface4Speed = 0x60000;
      }
      if (m_surface4Speed < da) {
        da -= (da - m_surface4Speed) / 3;
      }
    } else {
      m_surface4Speed = -1;
    }
    pa.Set(a);
    pa.MulShift(da, 26);
    on = 0;
    if (!m_frontOnSurface1 &&
        (m_motorKind != MOTOR_DIRT || m_speed <= 0xA000)) {
      on = 1;
    }
    if (m_speed > 0x1000) {
      on = 1;
    }
    if (on && m_yawStep) {
      int m = MULSHIFT(da, m_yawStep, 16);

      if (m) {
        t = n;
        t.MulShift(m, 26);
        pa += t;
        pa.ScaleToLength(abs(da), 26);
      }
    }
    pn.Set(n);
    pn.MulShift(dn, 26);
    if ((m_motor->m_flags & 8 || m_motorKind == MOTOR_DIRT) && on &&
        m_yawStep && abs(m_slide) < 0x851) {
      int m = MULSHIFT(dn, m_yawStep, 16);

      if (m) {
        t.SetNeg(a);
        t.MulShift(m, 26);
        pn += t;
        pn.ScaleToLength(abs(dn), 26);
      }
    }
    pt = &t;
    Vector3 s = pa + pn;
    pt->SetSum(s, pc);
    m_velocity.Set(t);
  }
  UpdateSpeed();
  a.SetDiff(*v, m_lastVelocity);
  c = m_heading;
  c >>= 14;
  m_accel = c.Dot(a, 17);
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
    int f = m_accel;
    int o = f;
    int p;
    short h;

    if (m_motorKind == MOTOR_ROAD && !m_state->m_frontDown && f < 0) {
      f /= 2;
    }
    if (f > 0x64000) {
      f = 0x64000;
    }
    if (f < -0x64000) {
      f = -0x64000;
    }
    if (!m_offRoad && m_speed > 0x1000 && m_boost &&
        o < m_motor->m_boostPitch &&
        gRace->m_race->m_settings->m_discipline !=
            RaceSettings::DISCIPLINE_DRAGSTER) {
      f += m_motor->m_boostPitch;
    }
    h = m_motor->m_cogHeight / 2;
    p = f * m_motor->m_mass;
    if (m_motorKind == MOTOR_ROAD) {
      if (m_offRoad) {
        h /= 2;
      }
    } else if (m_steerHeld) {
      p /= 3;
    }
    m_pitchTorque.vx -= MULSHIFT(p, h, 24);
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
 * motor's wheelbase, kept within +-0xC00) and the pitch asked for (by the
 * motor's kind, the bike's state and the race's) share the bike's weight
 * between the wheels; each wheel on the ground pushes its spring (its
 * stiffness and damping, raised by the tuning entry) into the forces at
 * m_pitchDamping and m_pitchTorque. */
void CobjetMotoHumain::SuspensionPitch() {
  Motor *m = m_motor;
  int c, g, w, t, k, f, x;
  int ka, kd;

  // The heights' difference goes through t, which is set again below: one
  // variable for both makes it one pseudo with a long life, so CSE keeps it
  // (not the division's own result) and global alloc gives it the
  // original's $a2. Written as three statements, the subtraction and the
  // shift go into it too and the shift left into a temporary ($v0).
  t = m_frontWheel.vy - m_rearWheel.vy;
  t >>= 5;
  t = (t << 12) / m->m_wheelbase;
  c = t < -0xC00 ? -0xC00 : t > 0xC00 ? 0xC00 : t;
  if (!m_nextState->m_frontDown && !m_nextState->m_backDown) {
    return;
  }
  g = m->m_mass * 98 / 10;
  w = m->m_halfWheelbase * 1000;
  w /= m_frameMs;
  if (m_motorKind == MOTOR_TRIAL) {
    k = 0x1000 - abs(c) / 2;
  } else {
    k = 0x1000 - abs(c);
  }
  g = g * k / 4096;
  t = 0;
  if (m_motorKind == MOTOR_TRIAL) {
    if (m_braking && m_speed > 0x1000) {
      t = -0x199;
    } else if (m_boost) {
      t = -0x666 - m_pitch;
      if (t >= 0x19A) {
        t = 0x199;
      }
    }
    if (m_crouchRate > 0) {
      t = 0;
    }
    t = t < -0x999 ? -0x999 : t > 0x999 ? 0x999 : t;
  } else if (m_motorKind == MOTOR_ROAD) {
    if (m_nextState->m_frontDown != m_nextState->m_backDown &&
        (m_braking || m_offRoad) && m_speed > 0x2000) {
      t = -0x800;
    } else if (m_boost && !*(s8 *)&m_boostSlide) {
      t = -0x599 - m_pitch * 2 / 3;
    } else if (m_braking && m_topSpeed / 2 < m_speed) {
      t = -0x3D7;
    }
  } else if (m_nextState->m_frontDown != m_nextState->m_backDown && m_braking &&
             m_speed > 0x2000) {
    t = -0x4CC;
  }
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_DRAGSTER &&
      m_boost) {
    t += 0x999;
  }
  if (m_motorKind != MOTOR_ROAD && (u32)m_sinceHit < 100) {
    t = m_motorKind == MOTOR_DIRT ? 0x333 : 0x666;
  }
  t = t < -0x1000 ? -0x1000 : t > 0x1000 ? 0x1000 : t;
  f = -(g * (0x1000 - t) / 4096);
  f <<= 12;
  if (m_nextState->m_backDown) {
    ka = m_motor->m_rearStiffness;
    kd = m_motor->m_rearDamping;
    x = m_motor->m_rearRestTravel - m_nextState->m_backTravel;
    x >>= 5;
    if (m_motor->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      int e = m_motor->m_config.m_setups[m_motor->m_setup].m_suspension;

      if (e == 1) {
        ka += 1000;
        kd += 100;
      } else if (e == 2) {
        ka += 2000;
        kd += 200;
      }
    }
    ka *= x;
    if (m_nextState->m_frontDown || f + ka > 0) {
      // The travel's change read before f += ka: the add then comes
      // after the multiply, as the original's
      int v = m_nextState->m_backTravel - m_state->m_backTravel;
      f += ka;
      int p = -kd * v;
      MULSHIFT_TO(p, p, w, 13);
      m_pitchDamping.vx += MULSHIFT(p, (int)m_motor->m_halfWheelbase, 29);
    } else {
      f = 0;
    }
  }
  m = m_motor;
  m_pitchTorque.vx += MULSHIFT(f, (int)m->m_halfWheelbase, 24);
  f = g * (t + 0x1000) / 4096;
  f <<= 12;
  if (m_nextState->m_frontDown) {
    ka = m->m_frontStiffness;
    x = m->m_frontRestTravel - m_nextState->m_frontTravel;
    kd = m->m_frontDamping;
    x >>= 5;
    if (m->m_usesSetup && m_motorKind == MOTOR_ROAD) {
      int e = m->m_config.m_setups[m->m_setup].m_suspension;

      if (e == 1) {
        ka += 1000;
        kd += 100;
      } else if (e == 2) {
        ka += 2000;
        kd += 200;
      }
    }
    ka = -ka * x;
    if (m_nextState->m_backDown || f + ka < 0) {
      f += ka;
      int p = kd * (m_nextState->m_frontTravel - m_state->m_frontTravel);
      MULSHIFT_TO(p, p, w, 13);
      m_pitchDamping.vx += MULSHIFT(p, (int)m_motor->m_halfWheelbase, 29);
    } else {
      f = 0;
    }
  }
  m_pitchTorque.vx += MULSHIFT(f, (int)m_motor->m_halfWheelbase, 24);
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
        m_leanKickEase.m_lead = 0x800;
        m_leanKickEase.m_rate = 0x800;
        m_leanKickEase.m_target = 0;
      }
      m_leanState = LEAN_OFF_ROAD;
      m_leanStateTime = 0;
    } else if (m_lastLeanState == LEAN_NONE ||
               m_lastLeanState == LEAN_OFF_ROAD) {
      int go = 0;

      if (m_lastLeanState == LEAN_OFF_ROAD) {
        go = 1;
        m_leanState = LEAN_KICKED;
        m_leanKick = m_lean / 3;
      } else if (m_lastLeanState == LEAN_NONE && m_leanStateTime > 400 &&
                 m_speed > 0x1E000) {
        u8 lean = m_boost;

        if ((m_boost && !m_lastBoost) || (m_braking && !m_lastBraking)) {
          int r = m_lean;
          int a = abs(r);

          if (a >= 0x734 && (!lean || a < 0x99A) && (!m_braking || a < 0xCCD)) {
            int q;
            int x;

            go = 1;
            q = m_speed / (m_topSpeed / 4096);
            if (r > 0) {
              x = q / 4;
            } else {
              x = -q / 4;
            }
            m_leanKick = x;
            m_leanState = LEAN_KICKED;
          }
        }
      }
      if (go) {
        m_leanKickEase.m_lead = 0x800;
        m_leanStateTime = 0;
        m_leanKickEase.m_rate = 0xE66;
        m_leanKickEase.m_target = 0x1000;
      }
    } else if (m_lastLeanState == LEAN_KICKED) {
      if ((!m_boost && !m_braking) ||
          abs(m_leanKickEase.m_value - m_leanKickEase.m_target) < 16) {
        m_leanState = LEAN_BACK;
        m_leanStateTime = 0;
        m_leanKickEase.m_lead = 0xAAA;
        m_leanKickEase.m_rate = 0xD99;
        m_leanKickEase.m_target = 0;
      }
    } else if (m_lastLeanState == LEAN_BACK) {
      if (abs(m_leanKickEase.m_value - m_leanKickEase.m_target) < 16) {
        int go = 0;

        if (m_boost || m_braking) {
          int h, q, c;

          go = 1;
          h = m_leanKick / 2;
          m_leanKick = h;
          q = m_speed / (m_topSpeed / 4096) / 4;
          if (h < -q) {
            c = -q;
          } else if (h <= q) {
            c = h;
          } else {
            c = q;
          }
          m_leanKick = c;
          if (abs(c) < 0x80) {
            go = 0;
          }
        }
        if (go) {
          m_leanState = LEAN_KICKED;
          m_leanKickEase.m_lead = 0x800;
          m_leanStateTime = 0;
          m_leanKickEase.m_rate = 0xE66;
          m_leanKickEase.m_target = 0x1000;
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
  Motor *m;
  int k, o, n, v, d, old, lim, cross;

  LeanStep();
  i = 0;
  pi = 0x3243F;
  m_steerEased = (m_steerAngle + m_steerEased) / 2;
  while (m_yaw > pi && i < 100) {
    m_yaw -= pi * 2;
    i++;
  }
  while (m_yaw < -pi && i < 200) {
    m_yaw += pi * 2;
    i++;
  }
  m = m_motor;
  k = m->m_pitchInertia >> 12;
  if (m_frontOnSurface4) {
    o = MULSHIFT(k, 0x666, 12);
  }
  o = m_pitchRate + m_pitchTorque.vx * m_dt / k;
  m_pitchRate = o;
  m_pitchRate += m_pitchDamping.vx * m_dt / (m->m_pitchInertia >> 12);
  if ((m_pitchRate < 0 || o < 0) && (m_pitchRate > 0 || o > 0)) {
    m_pitchRate = 0;
  }
  v = m_pitchRate;
  if (v) {
    n = v < -0x14000 ? -0x14000 : v > 0x14000 ? 0x14000 : v;
    m_pitchRate = n;
    v = n;
  }
  d = v * m_frameMs / 1000;
  cross = 0;
  old = m_pitch;
  m_pitch = old + d;
  lim = 0xA0D;
  if (m_motorKind == MOTOR_TRIAL) {
    lim = 0x1921;
  } else if (m_motorKind == MOTOR_SUPERCROSS) {
    lim = 0x141B;
  } else if (m_motorKind != MOTOR_ROAD) {
    lim = 0xC90;
  }
  while (m_pitch > lim) {
    m_pitch = lim;
    if (m_motorKind != MOTOR_ROAD) {
      m_falls[0] = 1;
    }
    if (m_pitchRate > 0) {
      m_pitchRate = 0;
    }
  }
  while (m_pitch < -lim) {
    m_pitch = -lim;
    if (m_motorKind == MOTOR_TRIAL) {
      m_falls[1] = 1;
    }
  }
  d = m_pitch - old;
  if (d > 0) {
    if (old < m_groundPitch && m_groundPitch < m_pitch) {
      cross = 1;
    }
  } else if (d < 0 && !m_boost) {
    if (m_pitch < m_groundPitch && m_groundPitch < old) {
      cross = 1;
    }
  }
  if (m_nextState->m_frontDown && m_nextState->m_backDown && cross) {
    m_pitchRate = m_pitchRate < -0x1000  ? -0x1000
                  : m_pitchRate > 0x1000 ? 0x1000
                                         : m_pitchRate;
  }
  if (m_motorKind == MOTOR_TRIAL && m_nextState->m_frontDown &&
      !m_nextState->m_backDown && d > 0 && m_rearWheel.vy > m_frontWheel.vy) {
    m_nextState->m_pos.vy += d * 32;
  }
}

// On the ground (not the first motor kind), the next state's move kept within
// this frame's step (m_step, CobjetMotoHumain::Move) and a margin
void CobjetMotoHumain::LimitStep() {
  if (gRace->m_race->m_settings->m_discipline !=
          RaceSettings::DISCIPLINE_FREESTYLE &&
      m_motorKind != MOTOR_ROAD && m_nextState->m_onGround &&
      m_speed > 0x1000) {
    Vector3 d = m_nextState->m_pos - m_state->m_pos;
    int a = (int)d.LengthSq(0x11);
    // signed: the original shifts with sra
    int l = (int)m_step.LengthSq(0x14) >> 3;

    if (l + 0x80 < a) {
      l = m_step.ExactLength();

      Vector3 e = d;
      e.ScaleToLength(l >> 3, 0x11);
      m_nextState->m_pos.Set(m_state->m_pos + e);
    }
  }
}

void CobjetMotoHumain::SurfaceGrip() {
  int kind = m_motorKind;

  if (kind == MOTOR_ROAD) {
    int r = RearSurface();
    int g = 0x1000;

    switch (r) {
    case 1:
      m_offRoad = OFF_ROAD_LOW_GRIP;
      g = 0x4CC;
      break;
    case 3:
      if (gGameState.m_track != 8) {
        m_offRoad = OFF_ROAD_LOW_GRIP | OFF_ROAD_LOOSE;
        g = 0x333;
        break;
      }
    case 0:
    case 4:
      m_offRoad = 0;
      g = 0x1000;
      break;
    case 2:
    case 5:
      m_offRoad = OFF_ROAD_LOOSE;
      g = 0x333;
      break;
    default:
      m_offRoad = 0;
      break;
    }
    m_tractionLimit =
        MULSHIFT(m_motor->m_traction * g / 4096, m_motor->m_mass * 10, 12);
  } else if (kind == MOTOR_TRIAL) {
    int r1 = FrontSurface();
    int r2 = RearSurface();

    m_offRoad = 0;
    m_onSurface6 = 0;
    if ((r1 == 6 || r2 == 6) && m_pos.vy < 0x1000) {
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
    int r = FrontSurface();

    m_faceHeight = 1;
    m_frontOnSurface4 = 0;
    m_offRoad = 0;
    switch (r) {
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
 * b->m_motor at each use, never kept in a local: GCSE then makes the reads
 * after the draw block's stores the original's reloads, and the 0xD8 read the
 * original's copy of the first one. */
void CobjetMotoHumain::PoseParts(RaceEntry *r, int draw) {
  MotoState *m = m_nextState;
  int f = m->m_frontTravel;
  int a, e, g;

  if (m_motorKind == MOTOR_SUPERCROSS) {
    int lim = m_motor->m_frontTravelRange - 0x7AE1;

    if (lim < f) {
      f = lim;
    }
    if (f < 0xA3D) {
      f = 0xA3D;
    }
  }
  f -= m_motor->m_frontTravelHalf;
  a = -m_motor->m_frontTravelHalf;
  if (f >= a) {
    if (f <= m_motor->m_frontTravelHalf) {
      a = f;
    } else {
      a = m_motor->m_frontTravelHalf;
    }
  }
  e = (a - m_motor->m_frontPoseTravel);
  e >>= 9;
  if (draw) {
    Vector3 v;

    v.Set(0, 0, e);
    {
      Vector3 *d = &r->m_anim.m_chans[22].m_offset;

      d->vx = v.vx;
      d->vy = 0;
      d->vz = e;
    }
  }
  g = m_nextState->m_backTravel - m_motor->m_rearTravelHalf;
  {
    int c = -m_motor->m_rearTravelHalf;

    if (g >= c) {
      c = m_motor->m_rearTravelHalf;
      if (g <= c) {
        c = g;
      }
    }
    g = c;
  }
  if ((u8)m_motorKind != MOTOR_ROAD) {
    int h = m_motor->m_rearTravelHalf / 2;

    if (h < g) {
      g = h;
    }
  }
  {
    int p =
        (m_motor->m_rearPoseTravel - g) * m_motor->m_rearPoseScale / 4096 >> 5;

    p = (p << 12) / 0x6488;
    if (draw) {
      SVector s;

      s.Set(p, 0, 0);
      r->m_anim.m_chans[21].m_angles = s;
    }
  }
  {
    int t = m_steerEased;
    int ro;

    t = -t;
    ro = -m_motor->m_maxSteer;
    if (t >= ro) {
      if (t <= m_motor->m_maxSteer) {
        ro = t;
      } else {
        ro = m_motor->m_maxSteer;
      }
    }
    ro = (ro << 12) / 0x6488;
    if (draw) {
      SVector s;

      s.Set(0, 0, ro);
      r->m_anim.m_chans[1].m_angles = s;
    }
  }
  if (m_nextState->m_backDown) {
    m_rearWheelRate = (m_wheelSpeed << 8) / (m_motor->m_rearRadius >> 4);
  } else if (m_state->m_buttons & MotoState::BUTTON_BRAKE) {
    m_rearWheelRate = 0;
  }
  m_rearWheelAngle += m_rearWheelRate * m_dt / 4096;
  if (draw) {
    SVector s;

    s.Set((m_rearWheelAngle << 12) / 0x6488, 0, 0);
    r->m_anim.m_chans[23].m_angles = s;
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
  m_frontWheelAngle += m_frontWheelRate * m_dt / 4096;
  if (draw) {
    SVector s;

    s.Set((m_frontWheelAngle << 12) / 0x6488, 0, 0);
    r->m_anim.m_chans[24].m_angles = s;
  }
}

// The bike's speed (0x29C)
static inline int SpeedOf(CobjetMotoHumain *b) { return b->m_speed; }

/* A bike hitting another (chunk_38's two bikes' models): its velocity
 * set to p, its position this frame redone from it, an impact's spin
 * started; m_5B and m_5D the impact and the speed it lost (0-255, the
 * pad's vibration); with f, its entry's m_crashAsk set (it crashes). */
void CobjetMotoHumain::SetHitVelocity(Vector3 *p, int f) {
  int old = SpeedOf(this);
  int d;

  m_velocity.Set(*p);
  m_velocity <<= 5;
  UpdateSpeed();
  Vector3 u = *p * m_dt / 0x1000;
  u <<= 5;
  m_state->m_pos.Set(m_lastState->m_pos + u);
  m_pos.Set(m_state->m_pos);
  m_pos >>= 5;
  m_matp->SetTrans(m_pos);
  ImpactSpin(0, 1);
  old -= SpeedOf(this);
  m_landed = 1;
  d = abs(old) / 8 * 255 / 4096;
  if (d > 255) {
    d = 255;
  }
  m_bumpVolume = d;
  if (f) {
    int k = gRace->m_race->m_settings->m_discipline;

    if (k == RaceSettings::DISCIPLINE_SPEED ||
        k == RaceSettings::DISCIPLINE_DRAGSTER ||
        k == RaceSettings::DISCIPLINE_TRAFFIC) {
      m_entry->m_crashAsk = RaceEntry::CRASH_THROWN;
    } else {
      m_entry->m_crashAsk = RaceEntry::CRASH_BACK_WHEEL;
    }
  }
}

void CobjetMotoHumain::SetFrameTime(short v) {
  m_frameMs = v;
  m_dt = (m_frameMs << 12) / 1000;
  m_dt2 = (m_frameMs << 13) / 1000;
}

// Off the road (Rumble::Update shakes the pad by the speed there)
int CobjetMotoHumain::OffRoad() { return m_offRoad != 0; }

// The steering's state cleared: m_turnDir along the heading, nothing steered
void CobjetMotoHumain::TurnReset() {
  m_turnDir.Set(m_heading);
  m_turnDir.vy = 0;
  m_turnDir.SetExactLength(0x1A);
  m_steerRate = 0;
  m_steer = 0;
  m_moveScale = 0x1000;
  m_unused474 = 0;
  m_randomDrift = 0;
  m_randomDriftTimer = 0;
  m_offRoadTime = 0;
  m_offWheelsTime = 0;
  m_dragScale = 0x1000;
}

int CobjetMotoHumain::Wobble() {
  int r;

  m_wobble.Step(m_frameMs);
  m_wobbleTime -= m_frameMs;
  if (m_wobbleTime <= 0) {
    if (m_wobble.m_target > 0) {
      m_wobble.m_target = -0x1000;
    } else {
      m_wobble.m_target = 0x1000;
    }
    m_wobble.m_lead = 0x555;
    m_wobble.m_rate = 0xB33;
    m_wobbleTime = (m_pos.vx + m_pos.vz) % 1000;
  }
  r = 0;
  if (m_motorKind == MOTOR_ROAD) {
    if ((m_offRoad & OFF_ROAD_LOOSE) || (m_offRoad & OFF_ROAD_LOW_GRIP)) {
      int k = (m_speed * 2) / (m_topSpeed / 4096);

      if (k > 0x1000) {
        k = 0x1000;
      }
      r = m_wobble.m_value * k / 8192;
    } else if (m_braking) {
      r = m_wobble.m_value * m_speed / m_topSpeed / 16;
    }
  } else if (m_frontOnSurface4) {
    r = m_wobble.m_value / 3;
  } else if (m_groundTime < 600) {
    if (m_landingJolt) {
      int t = m_landingJolt;

      if (m_speed < 0x5000) {
        t = t * m_speed / 0x5000;
      }
      r = m_wobble.m_value * t / 8192;
    }
  } else if ((u32)m_sinceHit < 1200) {
    r = m_wobble.m_value / 8;
  } else if (m_motorKind == MOTOR_DIRT && !m_braking && m_speed > 0x3000) {
    int k = ((m_speed - 0x3000) * 2) / (m_topSpeed / 4096);

    if (k > 0x1000) {
      k = 0x1000;
    }
    r = m_wobble.m_value * k / 32768;
  }
  if (r) {
    r = MULSHIFT(r, m_motor->m_steerScale, 12);
  }
  return r;
}

void CobjetMotoHumain::SteerAnalog(int x, int f) {
  int v = (x << 12) / 127;

  if (f) {
    m_steerChan.m_target = v;
    m_steerChan.m_value = v;
  } else {
    m_steerChan.m_rate = 0x800;
    m_steerChan.m_lead = 0xA3D;
    if (!v) {
      m_steerChan.m_rate = 0xC00;
      m_steerChan.m_lead = 0x614;
    }
    m_steerChan.m_target = v;
    m_steerChan.Step(m_frameMs);
  }
  m_steer = MULSHIFT(m_steerChan.m_value, m_motor->m_steerScale, 12);
}

void CobjetMotoHumain::SteerDigital(int x, int f) {
  Motor *m = m_motor;
  int fl = m_state->m_buttons;
  int a = m->m_steerReturn / 256;
  int c = m->m_steerAccel / 256;
  int d = m->m_steerRateMax / 256;
  int v, k;

  if (f) {
    m_steerRate = 0;
    m_steer = MULSHIFT((x << 12) / 127, m->m_steerScale, 12);
    return;
  }
  if (fl & MotoState::BUTTON_RIGHT) {
    if (m_motorKind != MOTOR_DIRT || (m->m_flags & Motor::FLAG_QUICK_REVERSE)) {
      if (m_steer < 0) {
        m_steer = -m_steer;
      }
    }
    k = d;
    v = m_steerRate + c * m_frameMs / 10;
    if (v < k) {
      k = v;
    }
    m_steerRate = k;
    v = m_steer + k * m_frameMs / 10;
    k = m_motor->m_steerScale;
    if (v < k) {
      k = v;
    }
    m_steer = k;
  } else if (fl & MotoState::BUTTON_LEFT) {
    if (m_motorKind != MOTOR_DIRT || (m->m_flags & Motor::FLAG_QUICK_REVERSE)) {
      if (m_steer > 0) {
        m_steer = -m_steer;
      }
    }
    k = d;
    v = m_steerRate + c * m_frameMs / 10;
    if (v < k) {
      k = v;
    }
    m_steerRate = k;
    v = m_steer - k * m_frameMs / 10;
    k = -m_motor->m_steerScale;
    if (k < v) {
      k = v;
    }
    m_steer = k;
  } else {
    int g, q;

    if (m_motorKind == MOTOR_DIRT && m_brakeSlide) {
      m_steer = 0;
      return;
    }
    q = m_accel / 6;
    g = MULSHIFT(q, a, 12);
    if (g < a) {
      g = a;
    }
    if (m_drifting) {
      int s = m_speed / (m_topSpeed / 4096);

      if (s < 0x333) {
        g = g * (0x1000 - s) / 4096;
      } else {
        g = 0;
      }
    }
    m_steerRate = 0;
    if (m_steer > 0) {
      m_steer -= g * m_frameMs / 10;
      if (m_steer < 0) {
        m_steer = 0;
      }
    } else if (m_steer < 0) {
      m_steer += g * m_frameMs / 10;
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
 * the motor read through b->m_motor at every use, its m_130 read again for
 * the blend's divisor (z2), u set in each arm's body (so PRE keeps the
 * join's own), &p50/&p70 in pointers before VecMulToK, the m_20 test in a
 * block local, and the spin arm's pointer through u behind OPAQUE. */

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
  int t = m_speed / (m_topSpeed / 4096);
  int r = t < 0 ? 0 : (t > 0x1000 ? 0x1000 : t);
  int drift;
  Vector3 h, d, w, v, p50, p60, p70, p80;
  int dot, q, lim, sc, f, force, e, a, c, ok;
  Vector3 *u;

  t = r;
  drift = Drift();
  h = m_heading;
  d = h;
  d >>= 14;
  dot = m_velocity.Dot(d, 17);
  w = m_velocity;
  m_dragScale = 0;
  if (dot < 0x20000) {
    int g;

    dot >>= 5;
    g = CLAMP(dot, 0, 0x1000);
    w.MulFix(g);
  }
  if (m_motorKind == MOTOR_DIRT) {
    m_dragScale = 0x1000;
  } else if (m_throttleHeld) {
    if (m_motorKind != MOTOR_ROAD && m_boostSlide) {
      m_dragScale = dot / 2;
    } else {
      m_dragScale = 0;
    }
  } else {
    m_dragScale = 0x1000 - dot * 2;
  }
  m_dragScale = CLAMP(m_dragScale, 0, 0x1000);
  v.SetShr(h, 8);
  w += v;
  w.vy = 0;
  w.SetExactLength(26);

  {
    int p = m_motor->m_turnRateTop;

    if (m_motorKind == MOTOR_DIRT && m_brakeSlide) {
      p = p * 3 / 2;
    }
    q = m_motor->m_turnRateLow + (p - m_motor->m_turnRateLow) * t / 4096;
  }
  if ((m_motor->m_flags & Motor::FLAG_LEAN_KICK) && m_leanState != LEAN_NONE &&
      m_leanState != LEAN_OFF_ROAD) {
    q = q * 0x4CC / 4096;
  } else {
    if (m_state->m_onGround == 0) {
      m_offWheelsTime += m_frameMs;
      if (m_motorKind == MOTOR_TRIAL) {
        q = q * 0x1666 / 4096;
      } else {
        q = q * 0x385 / 4096;
      }
    } else if (m_state->m_frontDown != m_state->m_backDown) {
      m_offWheelsTime += m_frameMs;
      if (m_offWheelsTime > 300) {
        q = q * 0x4CC / 4096;
      }
    } else {
      m_offWheelsTime = 0;
    }
  }
  sc = 0x1000;
  if (m_speed < 0x4000) {
    sc = m_speed / 4;
  }
  f = q * m_frameMs / 1000;
  e = Wobble();
  a = 0;
  if (m_wheelspin) {
    a = 0x1000 - (m_throttleTime << 12) / 4000;
    if (m_state->m_buttons & MotoState::BUTTON_LEFT) {
      a = -a;
    }
    a = MULSHIFT(a, m_motor->m_steerScale, 12);
  }
  c = 0;
  if (m_sideSlopeOn && m_motorKind == MOTOR_SUPERCROSS) {
    c = MULSHIFT(m_sideSlope * 0xB33 / 4096, m_motor->m_steerScale, 12);
  }
  force = (m_steer + e + a + c) * f;
  if (sc != 0x1000) {
    force = MULSHIFT(force, sc, 12);
  }

  if (m_highside) {
    if (m_speed >= 0x1000) {
      Vector3 *q,
          *s; // &p50 and &p70 in registers before the calls, as the original's

      v = m_velocity;
      v.ScaleToLength(0x4000000, 17);
      if (m_highsideFrame == 0) {
        m_steer = -m_steer;
        p50.SetPerpY(m_velocity);
        if (p50.Dot(h, 26) > 0) {
          p60.SetNeg(p50);
          p50.Set(p60);
        }
        p50.SetExactLength(26);
        m_highsideDir.Set(p50);
      }
      u = &m_turnDir;
      q = &p50;
      s = &p70;
      p80.SetMul(10 - m_highsideFrame, *u);
      s->SetDiv(p80, 11 - m_highsideFrame);
      Vector3 p90 = m_highsideDir / (11 - m_highsideFrame);
      q->SetSum(*s, p90);
      u->Set(p50);
      u->SetExactLength(26);
      m_highsideFrame++;
      if (m_highsideFrame == 11) {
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
      Vector3 *n;
      int k;

      // The original computes the pointer into u's $s5 and copies it to n's
      // $s1. OPAQUE keeps the two apart: without it CSE takes n for u (or
      // combine folds the copy away)
      u = &m_turnDir;
      OPAQUE(u);
      n = u;
      v = h;
      p50.vx = v.vz;
      p50.vy = 0;
      p50.vz = -v.vx;
      k = n->Dot(p50, 26);
      if ((m_spin < 0 && k > 0) || (m_spin > 0 && k < 0)) {
        m_turnDir.Set(v);
        m_turnDir.vy = 0;
        m_turnDir.SetExactLength(26);
      }
      if ((m_spin < 0 && m_steer > 0) || (m_spin > 0 && m_steer < 0)) {
        m_steer = 0;
      } else if (abs(force) >= 0x418A) {
        m_turnDir.TurnSide(26, force * 4, 26);
        m_turnDir.vy = 0;
        m_turnDir.SetExactLength(26);
      }
    } else if (abs(force) >= 0x418A) {
      u = &m_turnDir;
      u->TurnSide(26, force * 4, 26);
      m_turnDir.vy = 0;
      u->SetExactLength(26);
    }
  }

  u = &m_turnDir;
  {
    int fl = m_motor->m_flags & 8; // a local, so its load gets $v0 first

    ok = !fl;
  }
  if (m_motorKind == MOTOR_DIRT) {
    ok = 0;
  }
  if (ok && m_state->m_onGround) {
    int k = w.Dot(*u, 26) >> 14;
    int g;

    k = CLAMP(k, -0x1000, 0x1000);
    g = (0x1000 - k) / 2;
    if (m_motor->m_usesSetup && m_motorKind == MOTOR_SUPERCROSS) {
      int n = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (n == 1) {
        g = g * 0x1333 / 4096;
      } else if (n == 0) {
        g = g * 0x1666 / 4096;
      }
      g = CLAMP(g, 0, 0x1000);
    }
    if (m_motorKind == MOTOR_DIRT && !m_brakeSlide) {
      g *= 3;
      g = CLAMP(g, 0, 0x266);
    }
    if (m_motorKind == MOTOR_ROAD && m_speed < 0xA000) {
      g = g * m_speed / 40960;
    }
    lim = 0x1000 - g * 2;
    lim = (lim >> 1) + 0x800;
    if (m_motorKind == MOTOR_ROAD) {
      if (lim < 0x999) {
        lim = 0x999;
      }
    } else if (lim < 0x333) {
      lim = 0x333;
    }
    if (m_motorKind == MOTOR_DIRT) {
      if (m_brakeSlide) {
        int o = m_moveScale;
        int dd = (0x1000 - o) / 32;

        if (dd < 32) {
          dd = 32;
        }
        m_moveScale = o + dd;
        m_moveScale = CLAMP(m_moveScale, 0, 0x1000);
        if (m_moveScale < lim) {
          m_moveScale = lim;
        }
      } else {
        int o = m_moveScale;

        if (o < lim) {
          int dd = (lim - o) / 64;

          if (dd < 8) {
            dd = 8;
          }
          m_moveScale = o + dd;
          m_moveScale = CLAMP(m_moveScale, 0, lim);
        } else {
          m_moveScale = lim;
        }
      }
    } else {
      m_moveScale = lim;
    }
  } else {
    int o = m_moveScale;

    if (o != 0x1000) {
      if (m_state->m_onGround == 0 && m_motorKind == MOTOR_DIRT) {
        int dd = (0x1000 - o) / 16;

        if (dd < 64) {
          dd = 64;
        }
        if (o + dd > 0x1000) {
          dd = 0x1000 - o;
        }
        m_velocity.MulFix(0x1000 - dd);
        UpdateSpeed();
        m_moveScale += dd;
      } else {
        m_velocity.MulFix(m_moveScale);
        UpdateSpeed();
        m_moveScale = 0x1000;
      }
    }
  }

  v = w;
  {
    int z = m_motor->m_turnGripSpeed;

    if (z <= 0) {
      sc = r * 2;
      sc = CLAMP(sc, m_motor->m_turnGripLo, m_motor->m_turnGripHi);
      if (m_tyreGrip) {
        sc += -m_tyreGrip * 61 / 4096;
        sc = CLAMP(sc, 0, 0xFD7);
      }
    } else {
      int hi = m_motor->m_turnGripHi;
      int k = m_motor->m_turnGripMid;
      int lo = m_motor->m_turnGripLo;
      int z2 = m_motor->m_turnGripSpeed;

      if (m_tyreGrip) {
        hi += -m_tyreGrip * 61 / 4096;
        hi = CLAMP(hi, 0, 0xFD7);
      }
      if (r < z) {
        sc = lo + (hi - lo) * k / 4096 * t / z2;
      } else if (k < 0x1000) {
        sc = hi -
             (hi - (lo + k * (hi - lo) / 4096)) * (0x1000 - r) / (0x1000 - z);
      } else {
        sc = hi;
      }
    }
  }
  if (m_drifting) {
    sc = m_motor->m_driftGrip;
  }
  w.MulFix(sc);
  p50 = m_turnDir;
  p50.MulFix(0x1000 - sc);
  w += p50;
  if (m_state->m_onGround) {
    int k;

    p60.vx = v.vz;
    p60.vy = 0;
    p60.vz = -v.vx;
    k = p60.Dot(w, 26) >> 10;
    k = CLAMP(k, -0x3333, 0x3333);
    if (m_motor->m_yawDamp) {
      k = MULSHIFT(k, 0x1000 - m_motor->m_yawDamp, 12);
    }
    m_yawStep += k;
    if (m_motorKind == MOTOR_DIRT && !m_brakeSlide) {
      int x = MULSHIFT(k, m_speed, 16) * 1000 / m_frameMs;

      if (abs(x) > m_motor->m_force) {
        m_brakeSlide = 1;
      }
    }
  }
  {
    int k, rr, z, y;

    p60.vx = m_turnDir.vz;
    p60.vy = 0;
    p60.vz = -m_turnDir.vx;
    k = w.Dot(p60, 26) >> 14;
    rr = r;
    rr = CLAMP(rr, 0x333, 0xF33);
    z = m_motor->m_leanSlowScale * (0x1000 - rr) / 4096 + 0x1000;
    k = MULSHIFT(k, z, 12);
    k = CLAMP(k, -0x1000, 0x1000);
    if (m_motorKind == MOTOR_ROAD && drift) {
      k = MULSHIFT(k, 0x1000 - drift / 2, 12);
    }
    if (m_spinTime) {
      k = k * (0x1000 - (m_spinTime << 12) / 1000) / 4096;
    }
    y = -k * m_motor->m_maxLean / 4096;
    if (m_spinTime) {
      y = (m_lean + y) / 2;
    }
    if (m_motorKind == MOTOR_DIRT && m_speed < 0x10000) {
      y = (m_lean + y) / 2;
    }
    if (m_highside) {
      y = m_lean - m_lean / (11 - m_highsideFrame);
    }
    if (m_motorKind == MOTOR_ROAD && m_speed < 0xA000) {
      y = y * m_speed / 40960;
    }
    y = CLAMP(y, -m_motor->m_maxLean, m_motor->m_maxLean);
    if (m_motor->m_flags & Motor::FLAG_LEAN_KICK) {
      m_leanKickEase.Step(m_frameMs);
      m_lean = y;
      if (m_leanKickEase.m_value) {
        m_lean = y + m_leanKickEase.m_value * m_leanKick / 4096;
      }
    } else {
      m_lean = y;
    }
  }
  {
    int dl, d2, o;

    p70.vx = h.vz;
    p70.vy = 0;
    p70.vz = -h.vx;
    p70 >>= 14;
    dl = w.Dot(p70, 26);
    m_slide = dl;
    if (m_motorKind == MOTOR_ROAD && !m_highside && m_speed > 0xA000 &&
        abs(dl) >= 0x99A) {
      m_entry->m_crashAsk = RaceEntry::CRASH_SLIDE;
    }
    if (m_motor->m_flags & Motor::FLAG_LEAN_KICK) {
      m_yawOffset = m_leanKickEase.m_value * m_leanKick / 4096;
    } else {
      m_yawOffset = 0;
    }
    d2 = u->Dot(p70, 26);
    dl = MULSHIFT(0x1000 - drift, dl, 12) + MULSHIFT(drift, d2, 12);
    if (m_spinTime) {
      dl = dl * (0x1000 - (m_spinTime << 12) / 1000) / 4096;
    }
    if ((m_motor->m_flags & Motor::FLAG_LEAN_KICK) &&
        m_leanState != LEAN_NONE && m_leanState != LEAN_OFF_ROAD) {
      dl = CLAMP(dl, -0x80, 0x80);
    }
    dl <<= 4;
    m_yaw += dl;
    o = (m_steer << 12) / m_motor->m_steerScale;
    o = CLAMP(o, -0x1000, 0x1000);
    {
      int z = 0x1000 - m_speed / 30;

      if (z < 0) {
        z = 0;
      }
      o = o * z / 4096;
    }
    if (abs(m_slide) > 16) {
      int n = m_slide * 3 / 4;

      if (m_motorKind == MOTOR_ROAD) {
        n *= 2;
      }
      if (m_motorKind == MOTOR_SUPERCROSS) {
        n *= 4;
      } else if (m_motorKind == MOTOR_DIRT) {
        n *= 2;
      }
      o += n;
      o = CLAMP(o, -0x1000, 0x1000);
    }
    m_steerAngle = (m_steerAngle + m_motor->m_maxSteer * o / 4096) / 2;
  }
}

/* The clamps are nested ?:s (the power into its own variable, the low end
 * of hi through hi, the motor's bound compared as hi > bound), the three
 * flag bytes read signed (s8 fields) and the targets stored in each arm (one
 * store after cross-jumping). Every arm reads the motor through b->m_motor
 * each time, with no local: GCSE's PRE then keeps the copies the original
 * makes in the m_16C tests' delay slots, and in arm 1 the copy reads 0x13C
 * and the load 0x120, as the original. The ratio is copied back into s
 * (s = r;) for the arm 1 term, which gives the original's registers at the
 * top. b is a const pointer: its stack home is then unchanging, so
 * local-alloc gives the low gear's 0x266 a second REG_EQUIV (the m_08 it is
 * stored to), and that keeps jump2's "x = a; goto l" rewrite off it
 * (docs/matching_techniques.md, "A const pointer parameter"). */
/* The drift (m_drift, eased): how much CobjetMotoHumain::Turn slides the bike
 * along m_turnDir rather than its heading, its range from the speed and the
 * motor, its target set by the bike's state (m_drifting); the boost's and
 * the brake's slides (m_boostSlide, m_brakeSlide), and m_highside when one
 * ends at speed. */
int CobjetMotoHumain::Drift() {
  int s = m_speed / (m_topSpeed / 4096);
  int r = s < 0 ? 0 : (s > 0x1000 ? 0x1000 : s);
  int lo, hi, f;

  s = r;
  lo = 0;
  hi = 0x1000;
  if (m_motorKind == MOTOR_SUPERCROSS) {

    lo = m_motor->m_pitchLow;
    if (m_motor->m_usesSetup) {
      int k = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (k == 1) {
        lo += 0x199;
      } else if (k == 2) {
        lo += 0x333;
      }
    }
    hi = m_motor->m_pitchHigh;
  } else if (m_motorKind == MOTOR_DIRT) {
    lo = m_motor->m_pitchLow;
    if (m_motor->m_usesSetup) {
      int k = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

      if (k == 1) {
        lo += 0xA3;
      } else if (k == 2) {
        lo += 0x147;
      }
    }
    if (!m_brakeSlide) {
      int d = (m_motor->m_pitchHigh - lo) * s / 4096;
      int q = (m_steer << 12) / m_motor->m_steerScale;

      int c = q < -0x1000 ? -0x1000 : (q > 0x1000 ? 0x1000 : q);

      d = d * abs(c) / 4096;
      lo += d;
    }
    hi = m_motor->m_pitchHigh;
  } else if (m_motorKind == MOTOR_ROAD) {

    if (m_motor->m_flags & Motor::FLAG_LEAN_KICK) {
      int tgt = 0;
      int st = (s8)m_leanState;

      if (st == 3) {
        tgt = 0x4CC;
      } else if (st) {
        tgt = 0xCCC;
      }
      m_leanDriftRange += (tgt - m_leanDriftRange) / 4;
      if (tgt < m_leanDriftRange) {
        m_leanDriftRange -= 2;
        if (m_leanDriftRange < tgt) {
          m_leanDriftRange = tgt;
        }
      } else if (m_leanDriftRange < tgt) {
        m_leanDriftRange += 2;
        if (tgt < m_leanDriftRange) {
          m_leanDriftRange = tgt;
        }
      }
      hi = m_leanDriftRange;
      lo = hi;
    } else {
      if ((m_offRoad & OFF_ROAD_LOOSE) || (m_offRoad & OFF_ROAD_LOW_GRIP)) {
        hi = r;
        hi = hi < 0x800
                 ? 0x800
                 : (hi > m_motor->m_pitchHigh ? m_motor->m_pitchHigh : hi);
      } else if (gRace->m_race->m_settings->m_discipline ==
                     RaceSettings::DISCIPLINE_DRAGSTER &&
                 m_spinTime > 0 && m_spin) {
        hi = r;
        hi = hi < 0x800
                 ? 0x800
                 : (hi > m_motor->m_pitchHigh ? m_motor->m_pitchHigh : hi);
      }
      lo = m_motor->m_pitchLow;
    }
  }
  if ((m_motor->m_flags & Motor::FLAG_RANDOM_DRIFT) && r > 0x1000) {
    m_randomDriftTimer -= m_frameMs;
    if (m_randomDriftTimer <= 0) {
      m_randomDriftTimer = (m_pos.vx + m_pos.vz) % 1000;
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
      Vector3 w;

      w.vy = 0;
      w.vx = m_velocity.vz;
      w.vz = -m_velocity.vx;
      w.SetExactLength(17);
      if (abs(m_heading.Dot(w, 17) >> 14) < 0x100) {
        m_brakeSlide = 0;
      }
    }
  } else if (m_topSpeed / 2 < m_speed && m_braking && abs(m_lean) >= 0xCCD) {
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
    if (m_topSpeed / 3 < m_speed && m_boost && abs(m_lean) >= 0x99A) {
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
      if (m_boostSlideTime >= 0x1C3) {
        m_boostSlide = 0;
        m_highside = 1;
      }
    }
  } else if (m_motorKind != MOTOR_DIRT) {

    if (m_state->m_onGround) {
      if (m_speed > 0x400 && m_boost && abs(m_lean) >= 0x334) {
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
  f = 0;
  if ((m_offRoad & OFF_ROAD_LOOSE) || (m_offRoad & OFF_ROAD_LOW_GRIP)) {
    if (m_offRoadTime >= 0x97) {
      f = 1;
    }
    m_offRoadTime += m_frameMs;
  } else {
    m_offRoadTime = 0;
  }
  if (gRace->m_race->m_settings->m_discipline ==
          RaceSettings::DISCIPLINE_DRAGSTER &&
      m_spinTime > 0 && m_spin) {
    f = 1;
  }
  if (m_randomDrift || (*(u32 *)&m_boostSlide & 0xFFFFFF) || m_wheelspin) {
    f = 1;
  }
  m_drifting = 0;
  if (f) {
    m_drifting = 1;
    m_drift.m_target = hi;
    if (m_motorKind == MOTOR_ROAD) {
      if (*(u16 *)&m_boostSlide) {
        m_drift.m_rate = 0x333;
      } else {
        m_drift.m_rate = 0x666;
      }
    } else if (m_motorKind == MOTOR_DIRT) {
      if (m_brakeSlide) {
        m_drift.m_rate = 0x4CC;
      } else {
        m_drift.m_rate = 0x333;
      }
    } else if (m_motorKind == MOTOR_SUPERCROSS) {
      m_drift.m_rate = 0x333;
    } else {
      m_drift.m_rate = 0x400;
    }
  } else {
    m_drift.m_target = lo;
    if (m_motorKind == MOTOR_ROAD) {
      m_drift.m_rate = 0x266;
    } else if (m_motorKind == MOTOR_SUPERCROSS) {
      m_drift.m_rate = 0x51E;
    } else if (m_motorKind == MOTOR_DIRT) {
      m_drift.m_rate = 0x2E1;
    } else {
      m_drift.m_rate = 0x400;
    }
  }
  if (m_drift.m_target < lo) {
    m_drift.m_target = lo;
  }
  if (hi < m_drift.m_target) {
    m_drift.m_target = hi;
  }
  m_drift.m_lead = 0x800;
  m_drift.Step(m_frameMs);
  return m_drift.m_value;
}

/* The tyres' grip by the time ridden (above 3 m/s, with the motor's m_16C,
 * the first motor kind): tyres 0 from 1 down to -1 between 60 and 120
 * s, tyres 2 from -1 up to 1 over 120 s, tyres 1 nothing. */
void CobjetMotoHumain::TyreWear() {
  if (m_motorKind == MOTOR_ROAD && m_motor->m_usesSetup && m_speed > 0x3000) {
    int t = m_tyreTime += m_frameMs;
    int k = m_motor->m_config.m_setups[m_motor->m_setup].m_tyres;

    if (k == 0) {
      if (t <= 59999) {
        m_tyreGrip = 0x1000;
      } else if (t <= 119999) {
        m_tyreGrip = 0x1000 - ((t / 60 - 1000) << 13) / 1000;
      } else {
        m_tyreGrip = -0x1000;
      }
    } else if (k == 2) {
      if (t > 119999) {
        m_tyreGrip = 0x1000;
      } else {
        m_tyreGrip = ((t / 60) << 12) / 1000 - 0x1000;
      }
    } else {
      m_tyreGrip = 0;
    }
  }
}

void CobjetMotoHumain::PlaceAt(Vector3 *p, SVector *r) {
  u16 e;

  m_pos.Set(*p);
  m_angles = *r;
  Place();
  UpdateSpeed();
  e = m_motor->m_idle;
  m_gear = 0;
  m_clutch = CLUTCH_NEUTRAL;
  m_placed = 1;
  m_justPlaced = 1;
  m_forwardSpeed = 0;
  m_accel = 0;
  m_engineSpeed = e;
  MotoBase::ResetDrive(this);
  m_holdStill = 1;
  m_drive = 0;
  m_torqueBoost = 0x1000;
}

// Past this gear's upshift speed: the dashboard's shift light (chunk_57)
int CobjetMotoHumain::ShouldShiftUp() {
  if (m_motorKind == MOTOR_TRIAL) {
    return 0;
  }
  return m_speed > m_motor->m_upshift[m_gear];
}

// The bike put where s is (its position, angles and place on the track), for
// a bike replacing another (chunk_32)
void CobjetMotoHumain::PlaceFrom(CobjetMotoHumain *s) {
  SVector r, a;

  m_pos.Set(s->m_pos);
  s->m_matp->AnglesYXZ(&a);
  r = a;
  m_angles = r;
  m_racePos.CopyFrom(&s->m_racePos);
  Place();
  m_lastPos.Set(s->m_lastPos);
  m_lastPos <<= 5;
  m_lastState->m_pos.Set(m_lastPos);
  CopyColl(s);
  m_justPlaced = 1;
}

/* chunk_17's head, to MatRotationSV (0x80033D1C), this file's deferred inline
 * (docs/source_files.md) */

/* The bike's object updated from its physics (bike.h;
 * docs/matching/issue-18-langimg-chunk17.md). */

// 2 pi is subtracted as sp * 2 in the first loop's body: the loop's own block
// doesn't know sp, so the product is hoisted, then folded to 0x6486 in a
// register (subu), and the angle is reloaded at the loop's top. The factor's
// three products are written out, reading b->m_470 in each (an inline taking it
// as k swapped the copy's registers). The bike's state for the frame: its
// position and speeds from the frame's motion, its gear and engine speed, its
// angles wrapped to +-pi, and its model's matrix.
void CobjetMotoHumain::UpdateObject() {
  Vector3 *pos;
  int i;
  int n;
  int s;
  int pi;
  int sp;
  SVector r;
  SVector *rp;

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
    if (m_moveScale != 0x1000) {
      m_moveSpeed = MULSHIFT(m_moveSpeed, m_moveScale, 12);
      m_forwardSpeed = MULSHIFT(m_forwardSpeed, m_moveScale, 12);
      m_wheelSpeed = MULSHIFT(m_wheelSpeed, m_moveScale, 12);
    }
  }
  {
    int f = m_state->m_frontDown != 0;

    if (m_state->m_backDown) {
      f |= GROUND_BACK;
    }
    m_onGround = f;
  }
  if (m_motorKind == MOTOR_ROAD) {
    m_forwardAxis.Set(m_heading);
  } else {
    m_forwardAxis.Set(m_forward);
  }
  m_forwardAxis >>= 14;
  if (m_motorKind == MOTOR_TRIAL) {
    m_gearShown = 2;
  } else {
    m_gearShown = m_gear + 1;
    if (m_automatic && !m_clutchIn) {
      m_gearShown = 0;
    }
  }
  {
    Motor *m = m_motor;
    int x = m_engineSpeed;
    int cur = m_idleRevs;
    int lo = m->m_idle;

    s = cur + ((x - lo) << 12) / (cur + (0x1000 - lo));
    if (s == cur) {
      s += rand() * 122 >> 15;
    }
  }
  m_revs = s;
  m_revsShown = (m_revsShown + s) / 2;
  if (m_motorKind != MOTOR_DIRT && m_onGround == GROUND_BOTH) {
    m_hudSpeed = m_forwardSpeed;
  } else {
    m_hudSpeed = m_moveSpeed;
  }
  if (m_motor->m_hudTopSpeed) {
    m_hudSpeed =
        m_hudSpeed * (m_motor->m_hudTopSpeed + 1) / (m_topSpeed * 36 / 40960);
  }
  m_barAngle = m_steerEased;
  m_stepped = 1;
  m_angles.vz = ((m_lean + m_leanExtra) << 12) / 25736;
  m_angles.vx = (m_pitch << 12) / 25736;
  m_frontRiseSpeed =
      ((m_frontWheel.vy - m_lastFrontWheel.vy) >> 5) * 1000 / m_frameMs;
  i = 0;
  pi = 0x3243F;
  if (m_yaw > pi) {
    int t = pi * 2;

    while (m_yaw > pi && i < 100) {
      m_yaw -= t;
      i++;
    }
  }
  if (m_yaw < -pi) {
    int t = pi * 2;

    while (m_yaw < -pi && i < 200) {
      m_yaw += t;
      i++;
    }
  }
  m_angles.vy = (((m_yaw >> 4) + m_yawOffset) << 12) / 25736;
  n = 0;
  sp = 0x3243;
  if (m_angles.vy > sp) {
    while (m_angles.vy > sp && n < 100) {
      m_angles.vy -= sp * 2;
      n++;
    }
  }
  if (m_angles.vy < -sp) {
    int t = sp * 2;

    while (m_angles.vy < -sp && n < 200) {
      m_angles.vy += t;
      n++;
    }
  }
  rp = &r;
  rp->Set(m_angles.vx, m_angles.vy, -m_angles.vz);
  m_mat.RotationYXZ(rp);
  *m_matp = m_mat;
  m_matp->SetTrans(m_pos);
  UpdateVelocity();
}

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
