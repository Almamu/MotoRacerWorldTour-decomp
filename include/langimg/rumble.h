#ifndef LANGIMG_RUMBLE_H
#define LANGIMG_RUMBLE_H

// chunk_44's pad vibration: for each of the two pads that has it on
// (Rumble::s_enabled, the game's setting), a pattern of 8 steps
// (Rumble::s_patterns) and a strength, picked each frame from the player's bike
// (Rumble::Update) and sent to the pad's motors by a VSync callback
// (Rumble::OnVSync) while the race runs (Rumble::s_motorsOn). The race's module
// holds the counters (CModuleMr3's m_rumble, at its 0x9C in mr3.h). Rumble is
// a placeholder name.

#include "common.h"

struct RaceEntry;

#define RUMBLE_PADS 2            // the pads with motors (one for each player)
#define RUMBLE_STRENGTH_MAX 0xFF // a pad's strength (s_strength): 0 to this

// m_since's frames a jolt lasts, and its value with none
#define RUMBLE_NO_JOLT 75
#define RUMBLE_FADE_STEPS 5   // the steps of a landing's fading jolt
#define RUMBLE_PATTERN_NONE 0 // s_pattern: no pattern
// every step on (the patterns denser up to it)
#define RUMBLE_PATTERN_FULL 6
#define RUMBLE_PATTERN_STEPS 8 // a pattern's steps

// Two counters for each player
struct Rumble {
  // chunk_44b's .bss (s_strength to s_step, s_enabled and s_pattern on 8),
  // then its .data (s_patterns). GCC writes a class's uninitialized static
  // members in the reverse of the order the class declares them: here the
  // last first. The pads' arrays declared unsized, but s_enabled: its size
  // known (8 bytes, small data to cc1 at -G8), racebikes.cpp's
  // CModuleMr3::ApplyOptions stores [0] and [1] each as one unsplit access
  static int s_step; // the patterns' step, counting to RUMBLE_PATTERN_STEPS
  static int s_pattern[]; // each pad's pattern (2; 1 to RUMBLE_PATTERN_FULL by
                          // the speed)
  static int s_enabled[RUMBLE_PADS]; // each pad's vibration on
  static int s_motorsOn;             // the motors run (else they're stopped)
  static int s_strength[]; // each pad's strength, the motor's second byte (2)
  // The patterns' first motor's values by step
  static int s_patterns[][RUMBLE_PATTERN_STEPS];

  int m_since[RUMBLE_PADS]; // the frames since a jolt began, up to
                            // RUMBLE_NO_JOLT
  int m_fade[RUMBLE_PADS];  // the steps of a landing's fading jolt, up to
                            // RUMBLE_FADE_STEPS

  // Not a real constructor: CModuleMr3's constructor calls it after storing
  // its vtable field, which a member's constructor would precede
  Rumble();     // on for both pads, then Reset
  void Reset(); // no pattern, no jolt
  void Stop();  // off and disabled for both pads, their motors stopped
  // The player's pattern and strength from its bike: its speed, a jump, a
  // landing and a crash
  void Update(int player, RaceEntry *entry);
  // The VSync hook, each frame: the pads' motors set from their patterns
  static void OnVSync(void);
};

#endif
