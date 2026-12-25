#ifndef LANGIMG_MOTOR_H
#define LANGIMG_MOTOR_H

#include "common.h"

extern "C" {
// A bike's motor (0x198 bytes): its power curve, gears, mass and setup.
// Road speeds are m/s in 4.12 (positions are in 1/32); an engine speed ("rpm")
// is a fraction of the redline in 4.12, 0x1000 at m_redline. MotorInit derives
// the constants from the definition, MotorApplySetup from the setup chosen.
// Plain names: no class is known.
struct Motor {
    int m_invCircumference; // 0x1000000 / the wheel's circumference
    int m_04;
    int m_08;
    int m_0C;
    int m_powerLo, m_powerLoSlope; // 0x10: the power below m_peakRpm: a line, lo + rpm * slope
    int m_powerHi, m_powerHiSlope; // 0x18: and above it
    int m_20;                      // 0x20: flags
    s8 m_24;                       // 0x24: its kind
    s8 m_gears;                    // 0x25
    short m_idle;                  // 0x26: the idle engine speed (the torque's lowest)
    int m_topSpeed;                // 0x28: the top road speed
    int m_power0;                  // 0x2C: the power curve's points: at 0 rpm,
    int m_30;
    int m_redline;      // the redline, in rpm
    int m_powerRedline; // at the redline
    int m_peakRpm;      // and at its peak, in rpm (between them, the two lines)
    int m_peakPower;
    int m_44;
    int m_48;
    int m_4C;         // 0x4C: the grip's force on the ground
    int m_50;         // 0x50: on the rear wheel
    int m_horsepower; // the peak power in hp (x 736 for watts)
    int m_58;         // 0x58: the engine speed range eased over, from the limit
    int m_5C;         // and how fast
    u8 m_60[2];
    short m_wheelRadius; // the forces at the wheel divide by it
    int m_64;
    int m_68;
    int m_ratio[6];   // 0x6C: the gears' ratios
    int m_upshift[6]; // 0x84: the road speed to shift up at, per gear
    int m_9C;
    int m_A0;
    int m_A4, m_A8;
    int m_AC;
    int m_B0;
    int m_B4;
    int m_B8;
    int m_BC; // 0xBC: the front wheel's lowest travel (the highest: m_AC - m_C0)
    int m_C0;
    int m_C4; // the rear's (the highest: m_B0 - m_C8)
    int m_C8;
    int m_CC; // the travel's speed limits, extending
    int m_D0; // and compressing
    int m_D4;
    int m_D8;
    int m_DC;
    int m_E0, m_E4; // the front and rear springs' stiffness
    int m_E8, m_EC; // and damping
    int m_F0;
    int m_F4;
    int m_F8;
    int m_FC;
    int m_100;
    int m_104; // the grip's ends, 0x104 and 0x10C
    int m_108;
    int m_10C;
    short m_110;
    short m_112;
    int m_114;
    int m_118;
    int m_11C;
    int m_120;
    short m_124;
    short m_126;
    int m_128;
    int m_12C;
    short m_130;
    short m_132;
    int m_134;
    short m_138;
    short m_13A; // the engine pitch's low end
    short m_13C; // and its high end
    u8 m_13E[0x2];
    int m_140;
    int m_144;
    short m_mass; // the forces divide by it
    short m_14A;
    short m_14C;
    short m_14E;
    int m_150;
    int m_154;
    short m_158;
    short m_rollingResistance; // 0x15A: a force against the motion
    int m_15C;
    int m_drag; // the air's: times the speed squared
    u8 m_164[4];
    short m_168;
    u8 m_16A[2];
    int m_16C;
    int m_setup; // which setup of the two at 0x17C: 0 the default, 1 the player's
    u8 m_174[0x11];
    struct {
        u8 m_00;
        u8 m_01[10];
    } m_185[1]; // 11 bytes each
};

// The derived constants (the curve's lines, inertias, ...), then MotorSetUpshifts
void MotorInit(Motor *m);
// The force at the wheel of a torque in a gear (90% of it through the drive)
int MotorWheelForce(Motor *m, int x, int gear);
// The torque at an engine speed: the power curve's over the angular speed
u32 MotorTorque(Motor *m, int x);
// The engine speed of a road speed in a gear (0 when stopped), and back
int MotorSpeedToRpm(Motor *m, int x, int gear);
int MotorRpmToSpeed(Motor *m, int x, int gear);
// Each of the 6 gears' road speed at the redline, 0 for those it doesn't have
void MotorGearTopSpeeds(Motor *m, int *out);
// The road speeds to shift up at: the gear's redline, or where the next pulls harder
void MotorSetUpshifts(Motor *m);
// The speed after each of n steps of dt ms from a standstill, full throttle
// and shifting up at m_upshift; returns the last
int MotorSimAccel(Motor *m, int *out, int dt, int n);
}

#endif
