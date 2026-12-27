#ifndef LANGIMG_RUMBLE_H
#define LANGIMG_RUMBLE_H

// chunk_44's pad vibration: for each of the two pads that has it on
// (gRumbleEnabled, the game's setting), a pattern of 8 steps (gRumblePatterns)
// and a strength, picked each frame from the player's bike (RumbleUpdate) and
// sent to the pad's motors by a VSync callback (RumbleVSync) while the race
// runs (gRumbleOn). The race's module holds the counters (its 0x9C: CModuleMr3's
// m_9C to m_A8 in mr3.h). Plain
// names: no class is known.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

struct RaceEntry;

// Two counters for each player
struct Rumble {
    int m_since[2]; // the frames since a jolt began, up to 75 (75: none)
    int m_fade[2];  // the steps of a landing's fading jolt, up to 5
};

// chunk_44b's .bss, in this order (gRumbleEnabled and gRumblePattern on 8),
// then its .data. The pads' arrays declared unsized
extern int gRumbleStrength[];    // each pad's strength, the motor's second byte (2)
extern int gRumbleOn;            // the motors run (else they're stopped)
extern int gRumbleEnabled[];     // each pad's vibration on (2)
extern int gRumblePattern[];     // each pad's pattern (2; 0: none, 1-6 by the speed)
extern int gRumbleStep;          // the patterns' step, counting to 8
extern int gRumblePatterns[][8]; // the patterns' first motor's values by step

Rumble *RumbleInit(Rumble *r); // the constructor: on for both pads, then RumbleReset
void RumbleReset(Rumble *r);   // no pattern, no jolt
void RumbleStop(Rumble *r);    // off and disabled for both pads, their motors stopped
void RumbleVSync(void);        // each frame: the pads' motors set from their patterns
// Player i's pattern and strength from its bike: its speed, a jump, a
// landing and a crash
void RumbleUpdate(Rumble *r, int i, RaceEntry *e);

#ifdef __cplusplus
}
#endif

#endif
