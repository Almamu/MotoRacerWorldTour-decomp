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
    int m_0C; // 0x0C: holding
    int m_10;
    u32 m_14; // 0x14: until
    Vector3 m_18;
    Vector3 m_24;
    int m_30;
    Vector3 m_34;
    Vector3 m_40;
    int m_4C, m_50, m_54, m_58, m_5C, m_60;
    int m_64;
    Ease m_68, m_84, m_A0, m_BC, m_D8;
    int m_F4, m_F8, m_FC, m_100, m_104, m_108;
    s8 m_10C, m_10D;
    short m_10E;
    int m_110;
    u8 m_114[4];
    u16 m_118;
    u8 m_11A[4];
    short m_11E, m_120, m_122, m_124; // 0x11E: the lean's turns and shifts
    short m_126, m_128, m_12A;        // 0x126: the joint's position's bounds
    short m_12C, m_12E, m_130;
    u16 m_132; // 0x132: the bounce's scale
    u8 m_134[8];
    u16 m_13C, m_13E; // 0x13C: the limits to hold at
    u16 m_140;        // 0x140: how long
    s8 m_142;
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
