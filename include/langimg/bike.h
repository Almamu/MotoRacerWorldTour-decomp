#ifndef LANGIMG_BIKE_H
#define LANGIMG_BIKE_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/race.h"
#include "langimg/motor.h"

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
        int m_00; // the buttons: 1 throttle, 2 brake, 4/8 steer, 0x10/0x20 shift up/down
        u8 m_bytes[4];
    };
    Vector3 m_pos;
    int m_onGround, m_frontDown, m_backDown; // a wheel down, the front, the back
    int m_frontTravel, m_backTravel;         // the suspension's travel
};

// A position and its frame (0x20 bytes)
struct Frame {
    int m_00, m_04;
    Vector3 m_08;
    u8 m_14[0xC];
};

// An animation channel (0x1C bytes)
struct AnimChan {
    int m_00; // the value
    int m_04; // the target
    int m_08;
    int m_0C;
    u8 m_10[0xC];
};

// What owns the bike (its m_54)
struct BikeOwner {
    u8 m_pad0[0x43];
    s8 m_43; // its index in the race
    u8 m_pad44[0x143];
    s8 m_187;
    u8 m_188;
    s8 m_189;
    u8 m_pad18A[0x17A];
    SVECTOR m_304;
    u8 m_pad30C[0x1EE];
    short m_4FA;
    u8 m_pad4FC[0x68];
    int m_564;
};

// CobjetMotoHumain (0x5D4 bytes); its base class is func_80062E40's (not named)
struct CobjetMotoHumain {
    u8 m_pad0[0x34];
    MATRIX *m_34; // its model's matrix
    u8 m_pad38[0xB];
    s8 m_43; // its index in the race
    u8 m_pad44[0xC];
    void *m_vtable;
    BikeOwner *m_54;
    s8 m_58; // the motor's kind
    s8 m_59;
    u8 m_5A;
    u8 m_5B;
    u8 m_5C;
    u8 m_5D;
    u8 m_5E;
    u8 m_5F;
    u8 m_60;
    u8 m_61;
    u8 m_pad62[0x2];
    Vector3 m_pos;
    short m_rx;
    short m_ry;
    short m_rz; // its angles
    u8 m_pad76[0x2];
    Vector3 m_lastPos;
    u8 m_pad84[0x18];
    Vector3 m_9C;
    u8 m_padA8[0xC];
    Vector3 m_B4;
    u8 m_padC0[0xC];
    int m_CC;
    u8 m_padD0[0x4];
    int m_D4; // an angle, with its rate at 0xD8
    int m_D8;
    int m_DC; // another, with its rate at 0xE0
    int m_E0;
    int m_E4; // the drive wheel's speed (MotoMatchEngineSpeed takes the engine's from it)
    int m_E8;
    int m_EC;
    short m_F0;
    short m_F2;
    int m_accel;
    int m_F8;
    Vector3 m_FC;
    u8 m_pad108[0x8];
    int m_110;
    u8 m_pad114[0x4];
    int m_topSpeed; // the top speed (the motor's, higher in a mode)
    Vector3 m_11C;  // its velocity
    u8 m_pad128[0x6];
    short m_12E;
    short m_130;
    short m_132;
    int m_134;
    u8 m_pad138[0xC];
    int m_144;
    u8 m_148;
    s8 m_149; // on the ground
    s8 m_braking;
    u8 m_pad14B[0x1];
    s8 m_14C;
    u8 m_pad14D[0x2];
    s8 m_14F;
    u8 m_pad150[0x4];
    int m_154;
    u8 m_pad158[0x5C];
    RacePos m_1B4; // its place on the track
    u8 m_pad220[0xC];
    Frame *m_22C;
    Frame *m_230;
    Vector3 m_frontWheel;
    Vector3 m_rearWheel;
    int m_frontGroundY;
    int m_rearGroundY;
    Vector3 m_frontNormal;
    Vector3 m_rearNormal;
    MATRIX m_mat; // its rotation and position
    short m_28C;
    short m_clutchIn;
    int m_dt;        // the frame's length in s (4.12)
    int m_dt2;       // and twice it
    short m_frameMs; // in ms
    short m_29A;
    int m_speed;        // its speed
    Vector3 m_velocity; // (1/32 units; m_11C is it in units)
    Vector3 m_2AC;
    int m_2B8;
    short m_2BC; // the engine speed
    short m_2BE;
    int m_drive;
    int m_tractionLimit;
    int m_shift;  // gears to change by
    int m_clutch; // the gearbox's state
    int m_2D0;
    int m_2D4;
    int m_2D8;
    s8 m_2DC;
    s8 m_2DD;
    s8 m_2DE;
    s8 m_2DF;
    s8 m_2E0;
    s8 m_2E1;
    s8 m_2E2;
    u8 m_2E3;
    int m_2E4;
    int m_2E8;
    int m_2EC;
    int m_2F0;
    Vector3 m_2F4; // the force on it
    Vector3 m_300;
    Vector3 m_30C;
    Vector3 m_318;
    int m_fwdSpeedValid;
    int m_fwdSpeed;
    int m_32C;
    Vector3 m_330; // its heading
    Vector3 m_33C;
    Vector3 m_348;
    Vector3 m_354;
    Vector3 m_moveDir;
    Vector3 m_step;
    AnimChan m_steerChan;
    int m_394; // its angle
    int m_398;
    int m_lean;
    int m_3A0;
    s8 m_3A4;
    s8 m_3A5;
    u8 m_pad3A6[0x2];
    int m_3A8;
    int m_3AC;
    int m_pitch;
    int m_3B4;
    Vector3 m_3B8;
    Vector3 m_3C4;
    Vector3 m_3D0;
    Vector3 m_3DC;
    Vector3 m_3E8;
    u8 m_3F4;
    u8 m_3F5;
    s8 m_automatic;
    s8 m_3F7;
    short m_throttleRamp;
    short m_gear; // the gear
    int m_3FC;
    int m_pitchRate; // with 0x404 and 0x408, zeroed as a vector
    int m_404;
    int m_408;
    s8 m_40C;
    s8 m_40D;
    u8 m_40E;
    s8 m_40F;
    s8 m_410;
    s8 m_411;
    s8 m_412;
    u8 m_pad413[0x1];
    s8 m_414;
    s8 m_415;
    u8 m_416;
    u8 m_417;
    int m_418;
    int m_41C;
    int m_420;
    int m_424;
    short m_throttle;
    short m_42A;
    int m_brakeTime;
    int m_430;
    int m_434;
    int m_438;
    s8 m_43C;
    s8 m_43D;
    short m_43E;
    int m_440;
    int m_444;
    int m_448;
    int m_44C;
    int m_450;
    int m_454;
    int m_458;
    Vector3 m_45C;
    int m_steerRate;
    int m_steer;
    int m_470;
    int m_474;
    int m_478;
    int m_47C;
    int m_480;
    int m_484;
    int m_488;
    s8 m_48C;    // a state
    s8 m_48D;    // the last one
    short m_48E; // the frames in it
    int m_490;
    int m_494;
    int m_498;
    AnimChan m_49C;
    AnimChan m_4B8;
    int m_4D4;
    u8 m_4D8;
    s8 m_4D9;
    u8 m_4DA;
    u8 m_4DB;
    int m_4DC;
    AnimChan m_wobble;
    int m_wobbleTime;
    int m_500;
    int m_504;
    int m_508;
    int m_50C;
    int m_510;
    int m_514;
    int m_518;
    Vector3 m_51C;
    s8 m_528;
    s8 m_529;
    s8 m_52A;
    s8 m_52B;
    s8 m_52C
        [4]; // 0x52C/0x52D: a fall on the front/back wheel's landing; 0x52E/0x52F: held at a wall
    int m_530;
    AnimChan m_534;
    int m_550; // the channel's state
    int m_554;
    int m_558;
    int m_55C; // the last m_554
    Frame m_560;
    Frame m_580;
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

// The race's state, as far as it's read here
struct RaceState {
    u8 m_00[0x52C];
    int m_state; // 0x52C
};
struct RaceHolder {
    int m_00;
    u8 m_04[0xC];
    RaceState *m_10;
};
struct Game {
    u8 m_00[0xC4];
    int m_C4[8];
    u8 m_E4[0x220];
    int m_304;
    u8 m_308[0x44];
    int m_34C;
    u8 m_350[0x28];
    RaceHolder *m_378;
};
extern Game *gRace;
extern int D_800D5FD4;
// CobjetMotoHumain's vtable, constructor and destructor, written as plain
// functions on a struct under their mangled names (docs/decomp.md, "Headers")
extern u8 gMotoHumainVtable[] __asm__("_vt.16CobjetMotoHumain");

CobjetMotoHumain *MotoHumainInit(CobjetMotoHumain *b) __asm__("__16CobjetMotoHumain");
void MotoSetMotor(CobjetMotoHumain *b);
void MotoHumainDelete(CobjetMotoHumain *b, int flags) __asm__("_._16CobjetMotoHumain");
void MotoPlace(CobjetMotoHumain *b);
void MotoStateClear(CobjetMotoHumain *b, MotoState *m);
void func_80024C90(CobjetMotoHumain *b);
void MotoYawFromHeading(CobjetMotoHumain *b);
void MotoFrameEnd(CobjetMotoHumain *b);
void MotoGravity(CobjetMotoHumain *b);
void func_80062E40(CobjetMotoHumain *b);
void func_80062EEC(CobjetMotoHumain *b, int flags);
AnimChan *func_8006BB70(AnimChan *c); // its constructor
Frame *func_8001A62C(Frame *f);
void func_8001A63C(Frame *f, int flags);
void func_80033720(CobjetMotoHumain *b);
}

#endif
