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

// Two counters for each player
struct Rumble {
  enum {
    NO_JOLT = 75,   // m_since's frames a jolt lasts, and its value with none
    FADE_STEPS = 5, // the steps of a landing's fading jolt
    PATTERN_NONE = 0,
    PATTERN_FULL = 6, // every step on (the patterns denser up to it)
    PATTERN_STEPS = 8 // a pattern's steps
  };

  // chunk_44b's .bss (s_strength to s_step, s_enabled and s_pattern on 8),
  // then its .data (s_patterns). GCC writes a class's uninitialized static
  // members in the reverse of the order the class declares them: here the
  // last first. The pads' arrays declared unsized, but s_enabled: its size
  // known (8 bytes, small data to cc1 at -G8), racebikes.cpp's
  // CModuleMr3::ApplyOptions stores [0] and [1] each as one unsplit access
  static int s_step;       // the patterns' step, counting to PATTERN_STEPS
  static int s_pattern[];  // each pad's pattern (2; 1 to PATTERN_FULL by the
                           // speed)
  static int s_enabled[2]; // each pad's vibration on (2)
  static int s_motorsOn;   // the motors run (else they're stopped)
  static int s_strength[]; // each pad's strength, the motor's second byte (2)
  // The patterns' first motor's values by step
  static int s_patterns[][PATTERN_STEPS];

  int m_since[2]; // the frames since a jolt began, up to NO_JOLT
  int m_fade[2];  // the steps of a landing's fading jolt, up to FADE_STEPS

  // Not a real constructor: CModuleMr3's constructor calls it after storing
  // its vtable field, which a member's constructor would precede
  Rumble();     // on for both pads, then Reset
  void Reset(); // no pattern, no jolt
  void Stop();  // off and disabled for both pads, their motors stopped
  // Player i's pattern and strength from its bike: its speed, a jump, a
  // landing and a crash
  void Update(int i, RaceEntry *e);
  // The VSync hook, each frame: the pads' motors set from their patterns
  static void OnVSync(void);
};

#endif
