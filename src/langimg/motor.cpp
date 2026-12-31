#include "langimg/motor.h"
#include "common.h"
#include "langimg/gamestate.h"
#include "langimg/strutil.h"
#include "langimg/units.h"
#include "mulshift.h"

/* The motor: its derived constants, torque curve, gears and the runs of its
 * stats, GCC 2.91.66, -G5956, split addresses, -fmove-all-movables
 * -fwritable-strings (bike.cpp's flags): its own file between the vectors'
 * (vector3.cpp) and the bike's (bike.cpp); its functions run across the old
 * 8 KB cut (Motor::Torque, then Motor::SpeedToRpm; docs/source_files.md,
 * docs/matching/issue-9-langimg-chunk08.md). It has no data of its own.
 */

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

  m_halfPi = FIXED(PI / 2);
  m_pitchInertia = MULSHIFT(massLength, m_bodyLength, 12) / 12;
  m_pitchInertia += MULSHIFT((int)m_cogHeight, (int)m_cogHeight, 12);
  massOffset = mass * m_cogOffset;
  m_pitchInertia += MULSHIFT(massOffset, m_cogOffset, 12);
  m_pitchInertiaBase = MULSHIFT(massLength, m_bodyLength, 12) / 12;
  m_pitchInertiaBase += MULSHIFT(massOffset, m_cogOffset, 12);
  radius = m_wheelRadius;
  circumference = radius * (2 * FIXED(PI)); // pi truncated, then doubled
  m_halfWheelbase = m_wheelbase / 2;
  m_gravity = m_gravityG * 98 / 10;
  m_frontTravelHalf = m_frontTravelRange / 2;
  m_rearTravelHalf = m_rearTravelRange / 2;
  m_invCircumference = ONE * ONE / (circumference / ONE);
  // pi, shifted, over a minute's seconds
  m_speedPerRpm = MULSHIFT(FIXED(PI) << 12, radius, 12) / 60;
  m_rearWheelInertia = m_rearRadius * m_rearRadius / ONE * 4 / 3;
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
    // the rpm in radians per second
    register u32 angularSpeed asm("$6") =
        MULSHIFT(scaled << 12, FIXED(2 * PI / 60), shift); // the original's $a2
    u32 inverse = 0x80000000u / angularSpeed;

    return (u32)MULSHIFT(power << 12, inverse, shift) >> 7;
  }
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

  for (i = 0; i < MOTOR_PARTS_MAX_GEARS; i++) {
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
  for (i = 0; i < MOTOR_PARTS_MAX_GEARS; i++) {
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
      // just under the redline
      if (SpeedToRpm(shiftAt, gear) > REVS(255.0 / 256)) {
        shiftAt = RpmToSpeed(REVS(255.0 / 256), gear);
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

    distance += speed * dt / SECONDS(1);
    shown = SpeedInUnits(speed);
    inKmh = gGameState.m_settings.m_speedUnits;
    if (!stats->m_speed1Time && shown >= stats->m_speed1) {
      int rate = (speed - prevSpeed) * SECONDS(1) / dt;
      int target;

      stats->m_speed1Time = time;
      if (inKmh) {
        target = KMH(stats->m_speed1);
      } else {
        target = MPH(stats->m_speed1);
      }
      stats->m_speed1Time -= (speed - target) * SECONDS(1) / rate;
    }
    if (!stats->m_speed2Time && shown >= stats->m_speed2) {
      int rate = (speed - prevSpeed) * SECONDS(1) / dt;
      int target;

      stats->m_speed2Time = time;
      if (inKmh) {
        target = KMH(stats->m_speed2);
      } else {
        target = MPH(stats->m_speed2);
      }
      stats->m_speed2Time -= (speed - target) * SECONDS(1) / rate;
    }
    if (shown >= stats->m_rangeLo && shown < stats->m_rangeHi) {
      stats->m_rangeTime += dt;
    }
    if (stats->m_dist1Time <= 0 && distance / METRES(1) >= stats->m_dist1) {
      int rate = (distance - prevDistance) * SECONDS(1) / dt;

      stats->m_dist1Time = time;
      stats->m_dist1Speed = speed;
      stats->m_dist1Time =
          time - (distance - (stats->m_dist1 << 12)) * SECONDS(1) / rate;
    }
    if (stats->m_dist2 && stats->m_dist2Time <= 0 &&
        distance / METRES(1) >= stats->m_dist2) {
      int rate = (distance - prevDistance) * SECONDS(1) / dt;

      stats->m_dist2Time = time;
      stats->m_dist2Speed = speed;
      stats->m_dist2Time =
          time - (distance - (stats->m_dist2 << 12)) * SECONDS(1) / rate;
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
    int resistance = MULSHIFT(MULSHIFT(speed, speed, 12), m_drag, 12) / ONE +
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
