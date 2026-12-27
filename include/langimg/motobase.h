#ifndef LANGIMG_MOTOBASE_H
#define LANGIMG_MOTOBASE_H

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"
#include "langimg/race.h"
#include "langimg/collision.h"

/* A bike's base class (chunk_41, from its constructor func_80062E40 to MatRotationSV_41;
 * docs/source_files.md), MotoBase being a placeholder name: the game's class table names only
 * CobjetMotoHumain (bike.h), one of the two classes on it. The other is the AI's bike
 * (chunk_42's class, kind 2 in chunk_31's func_800508B4, 0x49C bytes). The object starts as a
 * Cobjet (0x50 bytes, its vtable at 0x50), written here as its bytes, as bike.h always has; the
 * fields are those both classes share (0x54-0x234), generated from what the code reads, so the
 * padding has no meaning. Positions are in 1/32 units, speeds m/s in 4.12. */

extern "C" {
struct MotoBase {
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
    Vector3 m_84;
    u8 m_pad90[0xC];
    Vector3 m_9C;
    Vector3 m_A8;
    Vector3 m_B4;
    Vector3 m_C0;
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
    int m_114;
    int m_topSpeed; // the top speed (the motor's, higher in a mode)
    Vector3 m_11C;  // its velocity
    int m_128;
    s8 m_12C; // its gear, as the dashboard shows it (chunk_57)
    u8 m_12D;
    short m_12E;
    short m_130;
    short m_132;
    int m_134;
    Vector3 m_138;
    int m_144;
    u8 m_148;
    s8 m_throttleHeld; // the throttle held, without the brake (chunk_11)
    s8 m_braking;
    u8 m_14B;
    s8 m_14C;
    s8 m_14D; // set: the AI's lean pass skips it (chunk_42)
    u8 m_14E;
    s8 m_offRoad; // the ground under it by its grip (MotoSurfaceGrip): 0 the road, 1-3 off it
    u8 m_150;
    u8 m_pad151[0x3];
    int m_154;
    s8 m_158; // on the ground (chunk_42)
    u8 m_159;
    short m_cockpitPitch; // the cockpit view's pitch, smoothed (cockpit.h's CockpitAngles)
    u32 m_15C;            // up to 16 (chunk_41's func_800642D0)
    int m_160;            // two bits shifted in each time
    Vector3 m_164;
    int m_170;
    Vector3 m_174;
    Vector3 m_180;
    Vector3 m_18C;
    int m_198;
    Vector3 m_19C;
    Vector3 m_1A8;
    RacePos m_1B4;       // its place on the track
    CollPos *m_bodyColl; // where its body is on the collision surface (chunk_38)
    CollPos *m_224;
    CollPos *m_228;
    CollPos *m_frontColl; // where its wheels are
    CollPos *m_rearColl;
};
}

#endif
