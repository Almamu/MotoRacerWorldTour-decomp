#include "common.h"
#include "langimg/motor.h"
#include "langimg/vecmath.h"
#include "mulshift.h"

/* The game's code built with GCC 2.91.66: MotorConfig::ApplySetup, alone
 * between the bike model's file (chunk_42, which ends with its copy of
 * Matrix::Rotation) and the rumble's -G0 file (chunk_44b); it reads no global,
 * so its -G0 build is the same and it may be the rumble file's first function
 * (docs/source_files.md). (docs/matching/issue-45-langimg-chunk44.md) */

/* The motor set up from setup's choices of the parts: each gear's ratio (the
 * gearbox's, final drive's and wheel's factors multiplied, in 4096ths), the
 * gear count, and its power curve's points (from the peak power, 736 W to the
 * hp) scaled by the engine's. */
void MotorConfig::ApplySetup(int setup, Motor *motor) {
  int gear = 0;
  MotorSetup *choice = &m_setups[setup];

  if (m_gearCount > 0) {
    int *ratio = motor->m_ratio;

    do {
      MotorParts *parts = m_parts;

      *ratio++ = MathShlDiv(parts->m_gearbox[gear][choice->m_gearbox[gear]][0] *
                                parts->m_finalDrive[choice->m_finalDrive][0] *
                                parts->m_wheel[choice->m_wheel][0],
                            12,
                            parts->m_gearbox[gear][choice->m_gearbox[gear]][1] *
                                parts->m_finalDrive[choice->m_finalDrive][1] *
                                parts->m_wheel[choice->m_wheel][1]);
      gear++;
    } while (gear < m_gearCount);
  }
  {
    int watts = motor->m_horsepower * 736;
    int idleRpm;

    motor->m_gears = m_gearCount;
    motor->m_peakPower = watts;
    {
      int scale = m_parts->m_curve[MotorParts::CURVE_PEAK][choice->m_engine].a;

      motor->m_peakPower = MULSHIFT(motor->m_peakPower, scale, 12);
    }
    {
      int scale = m_parts->m_curve[MotorParts::CURVE_PEAK][choice->m_engine].b;

      motor->m_peakRpm = MULSHIFT(motor->m_redline, scale, 12);
    }
    motor->m_powerRedline = watts;
    {
      int scale =
          m_parts->m_curve[MotorParts::CURVE_REDLINE][choice->m_engine].a;

      motor->m_powerRedline = MULSHIFT(motor->m_powerRedline, scale, 12);
    }
    motor->m_power0 = watts;
    {
      int scale = m_parts->m_curve[MotorParts::CURVE_IDLE][choice->m_engine].a;

      motor->m_power0 = MULSHIFT(motor->m_power0, scale, 12);
    }
    {
      int scale = m_parts->m_curve[MotorParts::CURVE_IDLE][choice->m_engine].b;

      idleRpm = MULSHIFT(motor->m_redline, scale, 12);
    }
    motor->m_idle = idleRpm;
    motor->m_idle = (motor->m_idle << 12) / motor->m_redline;
  }
  motor->Init();
}
