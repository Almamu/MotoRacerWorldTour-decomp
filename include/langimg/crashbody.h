#ifndef LANGIMG_CRASHBODY_H
#define LANGIMG_CRASHBODY_H

// chunk_17b's crash body: when a racer falls, its rider flies off as a rigid
// body of a few points (RaceEntry's m_crash, chunk_38). CrashBodyStart places it
// at the bike's matrix, hooks its matrix to the rider's model's channel 2 and
// gives it a speed and a spin by the kind of fall (m_16C); each frame
// CrashBodyStep moves it (CrashBodyMove), pushes its points out of the ground
// (CrashBodyCollide), turns it about the points that touch (CrashBodyContact)
// and places the points again (CrashBodyPlace); CrashBodyEnd unhooks it and
// puts the bike back on the ground. Plain names: no class is known.

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"

#ifdef __cplusplus
extern "C" {
#endif

// What it points at, declared so race.h can embed it (race.h includes it)
struct RaceEntry;
struct CollFace;
struct CollPos;

// Where a point is on the ground: a CollPos's face and position (collision.h;
// CollPosMove keeps those), then the ground's normal under it
struct CrashGround {
    CollFace *m_face;
    int m_04;
    Vector3 m_pos;
    Vector3 m_normal; // 0x14: CollFaceHeight's
};

// A point of the body (0x54 bytes)
struct CrashPoint {
    int m_00;     // touches the ground
    Vector3 m_04; // in the body
    Vector3 m_10; // placed
    Vector3 m_1C;
    int m_28;
    u8 m_2C[4];
    int m_30;             // flags: 1 touches at the start
    CrashGround m_ground; // 0x34
};

// The body (0x174 bytes)
struct CrashBody {
    CrashPoint *m_00; // its points
    s8 m_04;          // how many
    u8 m_05;
    s8 m_06; // how many touched last frame
    u8 m_07;
    SVECTOR m_08; // its spin
    SVECTOR m_10;
    Vector3 m_18; // its centre in the body
    Vector3 m_24;
    SVECTOR m_30;
    Vector3 m_38; // last frame's position
    Vector3 m_44; // its centre placed
    Vector3 m_50; // its speed
    int m_5C;
    MATRIX m_60; // where it is
    MATRIX m_80;
    u8 m_A0[0x20];
    u8 m_C0;
    s8 m_C1; // its points touched at the start
    s8 m_C2; // touching
    s8 m_C3; // touching more points than last frame
    int m_C4;
    Vector3 m_C8;
    Vector3 m_D4; // its speed
    int m_E0;
    int m_E4;
    Vector3 m_E8;
    MATRIX m_F4; // the rider's model's channel 2's
    MATRIX m_114;
    CrashGround m_ground;   // 0x134
    RaceEntry *m_owner;     // 0x154: the racer
    CollPos *m_ownerGround; // 0x158: its bike's ground
    Vector3 m_15C;
    s8 *m_168;
    s8 m_16C; // the kind of fall
    s8 m_16D; // set on a hit (chunk_17b): chunk_38 moves to the next step
    u8 m_16E, m_16F;
    u8 m_170, m_171, m_172, m_173;
};

void CrashBodyStart(CrashBody *o, int unused, CollPos *ground, int touch, RaceEntry *owner,
                    SVECTOR *rot);
void CrashBodyStep(CrashBody *o, int a);
// Its matrix (the first 0x20 bytes) copied out, to the bike's model's
void CrashBodyMatrix(CrashBody *o, MATRIX *out);
// dt (the step's time) is passed on but not used
void CrashBodyCollide(CrashBody *o, int dt);
void CrashBodyContact(CrashBody *o);
void CrashBodyPlace(CrashBody *o);
void CrashBodyEnd(CrashBody *o);
void CrashBodyMove(CrashBody *o);

#ifdef __cplusplus
}
#endif

#endif
