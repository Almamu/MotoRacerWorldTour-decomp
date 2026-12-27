#ifndef LANGIMG_BIKE_H
#define LANGIMG_BIKE_H

#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/mr3.h"
#include "langimg/motor.h"
#include "langimg/collision.h"
#include "langimg/ease.h"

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

// CobjetMotoHumain (0x5D4 bytes); its base class is func_80062E40's (not named)
struct CobjetMotoHumain {
    u8 m_pad0[0x34];
    MATRIX *m_34; // its model's matrix
    u8 m_pad38[0xB];
    s8 m_43; // its index in the race
    u8 m_pad44[0xC];
    void *m_vtable;
    RaceEntry *m_54; // its race entry
    s8 m_58;         // the motor's kind
    s8 m_59;
    u8 m_5A;
    s8 m_5B; // landed (chunk_44)
    u8 m_5C;
    u8 m_5D;
    u8 m_5E;
    u8 m_5F;
    u8 m_60;
    s8 m_61; // put back on the track (chunk_38)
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
    int m_D0;
    int m_frontWheelAngle; // the wheels' turns, the model's wheels spun by them (MotoPoseParts)
    int m_frontWheelRate;  // the forward speed over the front wheel's radius
    int m_rearWheelAngle;
    int m_rearWheelRate; // m_E4 over the back wheel's radius
    int m_E4;         // the drive wheel's speed (MotoMatchEngineSpeed takes the engine's from it)
    int m_sinceCrash; // ms since it crashed or was put back (no crash in the first 2-3 s)
    int m_sinceHit;   // ms since its last impact (MotoHitWall)
    short m_spinTime; // an impact's spin (MotoImpactSpin): the ms left, from 1000
    short m_spin;     // and the turn left, spent into m_yaw (MotoSpinStep)
    int m_accel;
    int m_F8;
    Vector3 m_FC;
    int m_108;
    int m_10C; // a speed (the pad's vibration, chunk_44)
    int m_110;
    u8 m_pad114[0x4];
    int m_topSpeed; // the top speed (the motor's, higher in a mode)
    Vector3 m_11C;  // its velocity
    int m_128;
    s8 m_12C; // its gear, as the dashboard shows it (chunk_57)
    u8 m_pad12D[0x1];
    short m_12E;
    short m_130;
    short m_132;
    int m_134;
    Vector3 m_138;
    int m_144;
    u8 m_148;
    s8 m_throttleHeld; // the throttle held, without the brake (chunk_11)
    s8 m_braking;
    u8 m_pad14B[0x1];
    s8 m_14C;
    u8 m_pad14D[0x2];
    s8 m_offRoad; // the ground under it by its grip (MotoSurfaceGrip): 0 the road, 1-3 off it
    u8 m_pad150[0x4];
    int m_154;
    s8 m_158;
    u8 m_pad159[0x1];
    short m_cockpitPitch; // the cockpit view's pitch, smoothed (cockpit.h's CockpitAngles)
    u8 m_pad15C[0x58];
    RacePos m_1B4;       // its place on the track
    CollPos *m_bodyColl; // where its body is on the collision surface (chunk_38)
    CollPos *m_224;
    CollPos *m_228;
    CollPos *m_frontColl; // where its wheels are
    CollPos *m_rearColl;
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
    s8 m_lastThrottleHeld; // m_throttleHeld, m_braking and m_boost in the last frame
    s8 m_lastBraking;
    s8 m_2DE;
    s8 m_boost; // the boost: the 0x80 button ("BOOST" in the menus' controls) with the throttle
    s8 m_2E0;   // the boost lifting the front wheel
    s8 m_lastBoost;
    s8 m_2E2;
    u8 m_2E3;
    int m_heat;       // the engine's heat, 0x333-0x1000, up with the boost and the revs (the
                      // dashboard's bar, chunk_57)
    int m_overheated; // from 0x1000 until under 0xCCC: the torque / 8, the boost off, the alarm
    int m_2EC;
    int m_torqueBoost;      // the torque's factor (4.12): 2 with the boost, less at speed
    Vector3 m_force;        // the force on it
    Vector3 m_drag;         // x across, z along
    Vector3 m_pitchTorque;  // x: the torque on its pitch (springs, weight, acceleration)
    Vector3 m_pitchDamping; // x: the springs' damping's
    int m_fwdSpeedValid;
    int m_fwdSpeed;
    int m_32C;
    Vector3 m_330; // its heading
    Vector3 m_33C;
    Vector3 m_348;
    Vector3 m_354;
    Vector3 m_moveDir;
    Vector3 m_step;
    Ease m_steerChan;
    int m_yaw; // its heading's angle (radians, 16 fraction bits; m_ry from it)
    int m_lastYaw;
    int m_lean;
    int m_3A0;
    s8 m_3A4;
    s8 m_3A5;
    u8 m_pad3A6[0x2];
    int m_3A8;
    int m_yawStep; // this frame's turn (MotoTurnMove turns a slow bike's move by it)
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
    short m_landingLoss; // the speed a landing takes (4.12; below 0 it gains; MotoShowLandingSpeed)
    int m_brakeTime;
    int m_airTime;    // ms in the air
    int m_groundTime; // ms since it landed
    int m_438;
    s8 m_43C; // in the air, until both wheels land
    s8 m_43D; // the pitch left to follow the flight (MotoAirPitch)
    short m_43E;
    int m_slide; // its turned velocity across the heading (MotoTurn)
    int m_444;
    int m_448;
    int m_44C;
    int m_450;
    int m_454;
    int m_458;
    Vector3 m_turnDir; // where the steering turns the velocity (MotoTurn)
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
    Ease m_49C;
    Ease m_4B8;
    int m_4D4;
    u8 m_4D8;
    s8 m_4D9;
    u8 m_4DA;
    u8 m_4DB;
    int m_4DC;
    Ease m_wobble;
    int m_wobbleTime;
    int m_tyreGrip; // -0x1000 to 0x1000, by the tyres and the time (MotoTyreWear)
    int m_tyreTime; // ms ridden faster than 3 m/s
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
    Ease m_534;
    int m_550; // the channel's state
    int m_554;
    int m_558;
    int m_55C;               // the last m_554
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

extern int gGameCheats;
// CobjetMotoHumain's vtable, constructor and destructor, written as plain
// functions on a struct under their mangled names (docs/decomp.md, "Headers")
extern u8 gMotoHumainVtable[] __asm__("_vt.16CobjetMotoHumain");

CobjetMotoHumain *MotoHumainInit(CobjetMotoHumain *b) __asm__("__16CobjetMotoHumain");
void MotoSetMotor(CobjetMotoHumain *b);
void MotoHumainDelete(CobjetMotoHumain *b, int flags) __asm__("_._16CobjetMotoHumain");
void MotoPlace(CobjetMotoHumain *b);
void MotoReset(CobjetMotoHumain *b);
void MotoStateClear(CobjetMotoHumain *b, MotoState *m);
void MotoSaveWheelColl(CobjetMotoHumain *b);
void MotoYawFromHeading(CobjetMotoHumain *b);
void MotoFrameEnd(CobjetMotoHumain *b);
void MotoGravity(CobjetMotoHumain *b);
void func_80062E40(CobjetMotoHumain *b);
void func_80062EEC(CobjetMotoHumain *b, int flags);
// chunk_17: the object's fields from the frame's physics: its position, speeds, gear and revs
// shown, its angles (wrapped to +-pi) and its model's matrix
void MotoUpdateObject(CobjetMotoHumain *b);
// chunk_09: off the road (RumbleUpdate shakes the pad by the speed there)
int MotoOffRoad(CobjetMotoHumain *b);

// The rest of the bike file's functions (chunk_09), in their order
void MotoMatrixFromAngles(CobjetMotoHumain *b);
void MotoUpdateAngles(CobjetMotoHumain *b);
void MotoFrameStart(CobjetMotoHumain *b);
int MotoHitWall(CobjetMotoHumain *b, int front, int back, Vector3 n0, Vector3 n1, Vector3 p0,
                Vector3 p1, int k);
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
// Empty, a step of the frame's physics (after func_8002E7EC, RaceEntryStep)
void func_8002A260(CobjetMotoHumain *b);
void MotoTurnMove(CobjetMotoHumain *b, Vector3 *v);
// The steering (RaceEntryStep): the stick's or the buttons' (x, f), then the turn it makes
void MotoSteer(CobjetMotoHumain *b, int x, int f);
void MotoMove(CobjetMotoHumain *b);
void MotoAirPitch(CobjetMotoHumain *b, int steer, int f);
void MotoGroundForce(CobjetMotoHumain *b);
void MotoResetSuspension(CobjetMotoHumain *b);
void MotoSprings(CobjetMotoHumain *b);
void MotoSuspensionTravel(CobjetMotoHumain *b, int front);
int MotoGroundAt(CobjetMotoHumain *b, CollPos *g, Vector3 *p, Vector3 *n, int y, int f);
void MotoGroundContacts(CobjetMotoHumain *b, Vector3 *p0, Vector3 *n0, Vector3 *p1, Vector3 *n1);
int MotoFollowGround(CobjetMotoHumain *b, Vector3 *v, Vector3 n, int k, int f);
int MotoFollowGround1(CobjetMotoHumain *b, Vector3 *v, Vector3 n);
void func_8002D3C0(CobjetMotoHumain *b, int a, int c);
void MotoShowLandingSpeed(CobjetMotoHumain *b, int v);
void MotoLanding(CobjetMotoHumain *b, int a1, int a2);
void MotoUpdateSpeed(CobjetMotoHumain *b);
int MotoForwardSpeed(CobjetMotoHumain *b, MotoState *m);
void MotoSetForwardSpeed(CobjetMotoHumain *b, int v);
void func_8002E7EC(CobjetMotoHumain *b);
void MotoGroundAxes(CobjetMotoHumain *b, Vector3 *a, Vector3 *c);
void func_8002E984(CobjetMotoHumain *b, int *p, int k);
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
int MotoEngineSoundRange(CobjetMotoHumain *b);
void MotoTyreWear(CobjetMotoHumain *b);
void MotoPlaceAt(CobjetMotoHumain *b, Vector3 *p, SVECTOR *r);
int MotoShouldShiftUp(CobjetMotoHumain *b);
void MotoPlaceFrom(CobjetMotoHumain *b, CobjetMotoHumain *s);

// The bike file's vector helpers (chunk_09's head): a perpendicular in the
// ground's plane, turns to the side, a vector's length set, a plane's y
Vector3 *VecPerpY(Vector3 *out, Vector3 *in);
void VecTurnSide(Vector3 *v, int shift, int a, int b);
void VecTurnLimited(Vector3 *v, int shift, int a, int as, int b, int bs, int c, int cs);
int VecCrossYShift(Vector3 *a, Vector3 *b, int s);
void PlaneY(Vector3 *v, Vector3 n);
void PlaneY26(Vector3 *v, Vector3 n);
void VecScaleToLength(Vector3 *v, int len, int shift);
}

#endif
