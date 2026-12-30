#ifndef LANGIMG_RUMBLE_H
#define LANGIMG_RUMBLE_H

// chunk_44's pad vibration: for each of the two pads that has it on
// (gRumbleEnabled, the game's setting), a pattern of 8 steps (gRumblePatterns)
// and a strength, picked each frame from the player's bike (Rumble::Update) and
// sent to the pad's motors by a VSync callback (RumbleVSync) while the race
// runs (gRumbleOn). The race's module holds the counters (its 0x9C:
// CModuleMr3's m_9C to m_A8 in mr3.h). Rumble is a placeholder name.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

struct RaceEntry;

// Two counters for each player
struct Rumble {
  int m_since[2]; // the frames since a jolt began, up to 75 (75: none)
  int m_fade[2];  // the steps of a landing's fading jolt, up to 5

  // Not a real constructor: CModuleMr3's constructor calls it after storing
  // its vtable field, which a member's constructor would precede
  Rumble();     // on for both pads, then Reset
  void Reset(); // no pattern, no jolt
  void Stop();  // off and disabled for both pads, their motors stopped
  // Player i's pattern and strength from its bike: its speed, a jump, a
  // landing and a crash
  void Update(int i, RaceEntry *e);
};

// chunk_44b's .bss, in this order (gRumbleEnabled and gRumblePattern on 8),
// then its .data. The pads' arrays declared unsized, but gRumbleEnabled: its
// size known (8 bytes, small data to cc1 at -G8), racebikes.cpp's
// RaceApplyOptions stores [0] and [1] each as one unsplit access
extern int
    gRumbleStrength[]; // each pad's strength, the motor's second byte (2)
extern int gRumbleOn;  // the motors run (else they're stopped)
extern int gRumbleEnabled[2]; // each pad's vibration on (2)
extern int
    gRumblePattern[];   // each pad's pattern (2; 0: none, 1-6 by the speed)
extern int gRumbleStep; // the patterns' step, counting to 8
extern int gRumblePatterns[][8]; // the patterns' first motor's values by step

void RumbleVSync(void); // each frame: the pads' motors set from their patterns

#ifdef __cplusplus
}
#endif

#endif
