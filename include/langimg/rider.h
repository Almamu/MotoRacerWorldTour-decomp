#ifndef LANGIMG_RIDER_H
#define LANGIMG_RIDER_H

// chunk_08's rider: the pose a race entry's rider takes on the bike, from the
// bike's lean, speed and controls (riding, holding on, from the player's
// input), eased towards it. Its state is the entry's (race.h's RaceEntry from
// m_3EC), which chunk_38 passes. Plain names: no class is known.

#include "common.h"
#include "langimg/vector.h"
#include "langimg/ease.h"

#ifdef __cplusplus
extern "C" {
#endif

struct RaceEntry;
struct Pose;

// A rider's pose state (RaceEntry::m_3EC to 0x52F, as chunk_38 passes it)
struct RiderState {
    u8 m_00[0xC];
    int m_holding; // RiderAnimHold: holding the pose, until m_holdUntil
    int m_10;
    u32 m_holdUntil;
    Vector3 m_lastBikePos; // RiderAnimFromInput: the bike's position in the last frame
    Vector3 m_lastMove;    // and its move then, in the bike's axes
    int m_stillTime;       // ms the bike has stayed slow (the rider looks back after a while)
    Vector3 m_bounce;      // .vy: the rider's height, sprung after the bike's (RiderAnimRide)
    Vector3 m_bounceSpeed; // .vy: its speed (-0x1000 to 0)
    int m_4C;
    int m_crouch;    // -0x1000 to 0: the crouch, by the jumps and the landings
    int m_lastLean;  // the bike's lean in the last frame
    int m_lastSteer; // and its steering
    int m_twist;     // the joint's z turn from the steering (+-0x555)
    int m_60;
    int m_jumpState; // the crouch's state: 1 pushed by m_60, 2 eased back (m_crouchChan), 3 done
    Ease m_throttleChan; // RiderAnimFromInput: the throttle's blend, to the speed / 24
    Ease m_crouchChan;   // the crouch eased back after a landing
    Ease m_leanChan;     // follows the steering: blends the turning animations
    Ease m_BC, m_D8;
    int m_shake; // the road's shake: random, by the speed on the ground
    int m_F8, m_FC, m_100;
    int m_crouchWeight; // the crouch's blend (0 to 0x1000)
    int m_108;
    s8 m_10C, m_10D;
    short m_lookBlend; // 0x1000 looking ahead, down to 0 looking back
    int m_110;
    u8 m_114[4];
    u16 m_leanRange; // RiderAnimHold: the lean that blends a side's pose whole
    u8 m_11A[4];
    short m_11E, m_120, m_122, m_124;            // the lean's turns and shifts
    short m_jointMaxX, m_jointMaxY, m_jointMaxZ; // the joint's position's bounds
    short m_jointMinX, m_jointMinY, m_jointMinZ;
    u16 m_bounceScale; // the bounce's scale
    u8 m_134[8];
    u16 m_holdSpeed, m_13E; // the limits to hold at (the speed, the turn)
    u16 m_holdMs;           // how long
    s8 m_lookSide;          // the side the rider looks back to (-1, 1; 0 not chosen)
};

// The pose while riding (flag: chunk_38 passes a test of the game mode)
void RiderAnimRide(RiderState *p, struct RaceEntry *o, struct Pose *an, int flag);
// The pose from the player's input (chunk_38: in the game modes 5 and 6)
void RiderAnimFromInput(RiderState *p, struct RaceEntry *o, struct Pose *an);
// The pose holding on (chunk_38: in the game modes 5 and 6)
void RiderAnimHold(RiderState *p, struct RaceEntry *o, struct Pose *a);
// The state reset; 1
int RiderReset(RiderState *p);
// Empty (chunk_38 passes 0x320, -0x320 or 0)
void func_80022CCC(RiderState *p, int v);

#ifdef __cplusplus
}
#endif

#endif
