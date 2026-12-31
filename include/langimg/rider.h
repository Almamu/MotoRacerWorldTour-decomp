#ifndef LANGIMG_RIDER_H
#define LANGIMG_RIDER_H

// chunk_08's rider: the pose a race entry's rider takes on the bike, from the
// bike's lean, speed and controls (riding, holding on, from the player's
// input), eased towards it. Its state is the entry's (race.h's RaceEntry from
// m_rider), which chunk_38 passes. RiderState is a placeholder name.

#include "common.h"
#include "langimg/ease.h"
#include "langimg/vector.h"

struct RaceEntry;
struct Pose;

// A rider's pose state (RaceEntry::m_rider, at the entry's 0x3EC; 0x144
// bytes)
struct RiderState {
  // m_jumpState: the rider's crouch at a landing
  enum {
    JUMP_NONE,   // none yet (cleared in the air)
    JUMP_PUSHED, // pushed down by m_crouchSpeed
    JUMP_EASING, // eased back (m_crouchChan)
    JUMP_DONE    // back up
  };

  u8 m_unused00[8]; // nothing reads or writes them
  // the entry's model set to a pose once, eased from then on
  // (RaceEntry::Animate; cleared at a crash and by RaceEntry::Restart)
  int m_poseSet;
  int m_holding;  // RiderState::AnimHold: holding the pose, until m_holdUntil
  int m_unused10; // only cleared (RiderState::Reset)
  u32 m_holdUntil;
  Vector3 m_lastBikePos; // RiderState::AnimFromInput: the bike's position in
                         // the last frame
  Vector3 m_lastMove;    // and its move then, in the bike's axes
  int m_stillTime;  // ms the bike has stayed slow (the rider looks back after a
                    // while)
  Vector3 m_bounce; // .vy: the rider's height, sprung after the bike's
                    // (RiderState::AnimRide)
  Vector3 m_bounceSpeed; // .vy: its speed (-0x1000 to 0)
  int m_leanWeight;  // RiderState::AnimRide: a pose blend by the lean on the
                     // ground (to 0 off it)
  int m_crouch;      // -0x1000 to 0: the crouch, by the jumps and the landings
  int m_lastLean;    // the bike's lean in the last frame
  int m_lastSteer;   // and its steering
  int m_twist;       // the joint's z turn from the steering (+-0x555)
  int m_crouchSpeed; // the crouch's speed: the bike's in y off the ground, then
                     // sprung
  int m_jumpState;   // the crouch's state (JUMP_*)
  Ease m_throttleChan; // RiderState::AnimFromInput: the throttle's blend, to
                       // the speed / 24
  Ease m_crouchChan;   // the crouch eased back after a landing
  Ease m_leanChan;     // follows the steering: blends the turning animations
  Ease m_unusedBC;     // only reset
  Ease m_movingChan;   // RiderState::AnimFromInput: pose 11's blend, to 0 when
                       // slow without the throttle
  int m_shake;         // the road's shake: random, by the speed on the ground
  int m_unusedF8, m_unusedFC, m_unused100; // only cleared
  int m_crouchWeight;                      // the crouch's blend (0 to 0x1000)
  int m_unused108;                         // only cleared
  // RiderState::AnimRide's gesture: on (m_gestureOn) while the entry's mode is
  // RaceEntry::MODE_NOT_STARTED, its player's index * 200 + 2600 ms into the
  // race, it blends poses 8 to 15 over a second (m_gestureMs), then holds pose
  // 15 (m_gestureHeld)
  s8 m_gestureHeld, m_gestureOn;
  short m_lookBlend; // 0x1000 looking ahead, down to 0 looking back
  int m_gestureMs;
  u8 m_unused114[4];
  u16 m_leanRange; // RiderState::AnimHold: the lean that blends a side's pose
                   // whole
  u8 m_unused11A[4];
  // the joint's turn by the lean, below 0 and above, and its shift in y and z
  // (below 0 only)
  short m_leanTurnNeg, m_leanTurnPos, m_leanShiftY, m_leanShiftZ;
  short m_jointMaxX, m_jointMaxY, m_jointMaxZ; // the joint's position's bounds
  short m_jointMinX, m_jointMinY, m_jointMinZ;
  u16 m_bounceScale; // the bounce's scale
  u8 m_unused134[8];
  u16 m_holdSpeed, m_holdTurn; // the limits to hold at (the speed, the turn)
  u16 m_holdMs;                // how long
  s8 m_lookSide; // the side the rider looks back to (-1, 1; 0 not chosen)

  // The pose while riding, from the rider's pose set (poses). jumpCrouch: the
  // rider crouches at the jumps and landings (m_jumpState), else bounces
  // (m_bounce); RaceEntry::Animate passes the race's category not 1 for a
  // player, 2 for the AI
  void AnimRide(struct RaceEntry *entry, struct Pose *poses, int jumpCrouch);
  // The pose from the player's input (RaceEntry::Animate: in the categories 5
  // and 6)
  void AnimFromInput(struct RaceEntry *entry, struct Pose *poses);
  // The pose holding on (RaceEntry::Animate: in the categories 5 and 6)
  void AnimHold(struct RaceEntry *entry, struct Pose *poses);
  // The state reset; 1
  int Reset();
  // Empty in the shipped game. chunk_38 passes a turn of 0x320 or -0x320 (by
  // RaceEntry::m_neighbourTurnPositive) for 250 ms after the racer's neighbour
  // changed, else 0: what it was for isn't known
  void SetNeighbourTurn(int turn);
};

#endif
