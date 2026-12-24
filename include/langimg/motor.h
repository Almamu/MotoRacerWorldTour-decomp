#ifndef LANGIMG_MOTOR_H
#define LANGIMG_MOTOR_H

#include "common.h"

extern "C" {
// A motor's curves and gears (fields named by use)
struct Motor {
    int m_00;
    int m_04;
    int m_08;
    int m_0C;
    int m_10, m_14; // 0x10: below m_3C, a line: m_10 + x * m_14
    int m_18, m_1C; // 0x18: above
    int m_20;       // 0x20: flags
    s8 m_24;        // 0x24: its kind
    s8 m_gears;     // 0x25
    short m_26;     // 0x26: the lowest x
    int m_28;       // 0x28: the top engine speed
    int m_2C;       // 0x2C: the curve: its value at 0, at m_3C and at m_34
    int m_30;
    int m_34;
    int m_38;
    int m_3C;
    int m_40;
    int m_44;
    int m_48;
    int m_4C; // 0x4C: the grip's force on the ground
    int m_50; // 0x50: on the rear wheel
    int m_54;
    int m_58; // 0x58: the engine speed range eased over, from the limit
    int m_5C; // and how fast
    u8 m_60[2];
    short m_62;
    int m_64;
    int m_68;
    int m_ratio[6];   // 0x6C: the gears' ratios
    int m_upshift[6]; // 0x84: the engine speed to shift up at, per gear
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
    short m_148;
    short m_14A;
    short m_14C;
    short m_14E;
    int m_150;
    int m_154;
    short m_158;
    short m_15A; // 0x15A: rolling resistance
    int m_15C;
    int m_160;
    u8 m_164[4];
    short m_168;
    u8 m_16A[2];
    int m_16C;
    int m_170; // which of the entries at 0x185
    u8 m_174[0x11];
    struct {
        u8 m_00;
        u8 m_01[10];
    } m_185[1]; // 11 bytes each
};

int func_800236F0(Motor *m, int x, int gear);
void func_8002385C(Motor *m);
void func_8002320C(Motor *m);
int func_80023E48(Motor *m, int *out, int dt, int n);
int func_80023788(Motor *m, int x, int gear);
void func_800237E8(Motor *m, int *out);
int func_8002357C(Motor *m, int x, int gear);
u32 func_800235F8(Motor *m, int x);
}

#endif
