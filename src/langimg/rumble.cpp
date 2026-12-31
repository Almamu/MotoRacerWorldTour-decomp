#include "langimg/rumble.h"
#include "common.h"
#include "input.h"
#include "langimg/bike.h"
#include "langimg/race.h"
#include "langimg/units.h"

/* The game's code built with GCC 2.91.66, -G0: the pads' vibration (rumble.h).
 * One original file (docs/source_files.md).
 * (docs/matching/issue-45-langimg-chunk44.md) */

Rumble::Rumble() {
  int i;

  s_step = 0;
  for (i = 0; i < RUMBLE_PADS; i++) {
    s_enabled[i] = 1;
  }
  s_motorsOn = 0;
  Reset();
}

void Rumble::Reset() {
  int i;

  for (i = 0; i < RUMBLE_PADS; i++) {
    s_pattern[i] = RUMBLE_PATTERN_NONE;
    m_since[i] = RUMBLE_NO_JOLT;
    m_fade[i] = RUMBLE_FADE_STEPS + 1;
  }
}

void Rumble::Stop() {
  int i;

  s_motorsOn = 0;
  for (i = 0; i < RUMBLE_PADS; i++) {
    s_enabled[i] = 0;
    InputRumble::Set(i, 0);
  }
}

/* Each frame (a callback): each channel that's on gets its pattern's step from
 * s_patterns, or 0 while they're off; the step counts to 8. */
void Rumble::OnVSync(void) {
  int i;
  int on = Rumble::s_motorsOn;

  for (i = 0; i < RUMBLE_PADS; i++) {
    if (on) {
      if (Rumble::s_enabled[i]) {
        InputRumble::Set(
            i, Rumble::s_patterns[Rumble::s_pattern[i]][Rumble::s_step] |
                   (Rumble::s_strength[i] << 8));
      }
    } else if (Rumble::s_enabled[i]) {
      InputRumble::Set(i, 0);
    }
  }
  Rumble::s_step = (Rumble::s_step + 1) & (RUMBLE_PATTERN_STEPS - 1);
}

/* The player's pad vibration picked each frame, while it's on: its pattern
 * (s_pattern) and strength (s_strength) from the bike's speed, a jump, a
 * landing and a crash, with the player's two counters (m_since up to
 * RUMBLE_NO_JOLT, m_fade). The patterns 3 and 5 (a landing's and a crash's) and
 * the strengths below RUMBLE_STRENGTH_MAX are tuning. */
void Rumble::Update(int player, RaceEntry *entry) {
  int strength = RUMBLE_STRENGTH_MAX;
  int active;
  CobjetMotoHumain *bike;

  if (!s_enabled[player]) {
    return;
  }
  active = 0;
  if (!entry->m_crashing) {
    m_since[player] = RUMBLE_NO_JOLT;
    s_pattern[player] = RUMBLE_PATTERN_NONE;
    s_strength[player] = 0;
  }
  if (entry->m_crashing && m_since[player] == RUMBLE_NO_JOLT) {
    active = 1;
    strength = 0x6F;
    s_pattern[player] = 5;
    m_since[player] = 0;
  }
  bike = (CobjetMotoHumain *)entry->m_bike;
  if (bike->OffRoad()) { // denser with the speed: one more each 72 km/h
    if (bike->m_moveSpeed > KMH(18)) {
      s_pattern[player] = bike->m_moveSpeed / KMH(72) + 1;
      s_pattern[player] =
          s_pattern[player] < RUMBLE_PATTERN_NONE   ? RUMBLE_PATTERN_NONE
          : s_pattern[player] > RUMBLE_PATTERN_FULL ? RUMBLE_PATTERN_FULL
                                                    : s_pattern[player];
      active = 1;
    } else {
      s_pattern[player] = RUMBLE_PATTERN_NONE;
      active = 0;
    }
  }
  if (bike->m_landed && m_since[player] == RUMBLE_NO_JOLT) {
    s_pattern[player] = 3;
    active = 1;
    m_fade[player] = 2;
    s_strength[player] = strength;
  }
  if (m_fade[player] < RUMBLE_FADE_STEPS && m_since[player] == RUMBLE_NO_JOLT) {
    s_pattern[player] = 5;
    s_strength[player] = strength - m_fade[player] * 2;
    m_fade[player]++;
    active = 1;
  }
  if (m_since[player] < RUMBLE_NO_JOLT) {
    // Read through a pointer to the entry's crash, as the original does (read
    // from entry, the loads take other registers)
    CrashBody *crash = &entry->m_crash;

    if (crash->m_touchingMore) {
      s_pattern[player] = RUMBLE_PATTERN_FULL;
      m_fade[player] = 3;
    } else if (m_fade[player] <= 0) {
      s_pattern[player] = RUMBLE_PATTERN_NONE;
    }
    if (crash->m_touching) {
      s_strength[player] = 0x40;
    } else {
      s_strength[player] = 0x10;
    }
    m_since[player]++;
    active = 1;
    if (--s_pattern[player] <= 0) {
      s_pattern[player] = RUMBLE_PATTERN_NONE;
    }
    if (m_since[player] == RUMBLE_NO_JOLT) {
      m_fade[player] = 0;
    }
  }
  if (!active) {
    s_pattern[player] = RUMBLE_PATTERN_NONE;
  }
}

/* The rumble's file is built with -G0, as the original was: no $gp in its
 * code, its initialized data in .data before the libraries' (0x800B8788),
 * its uninitialized globals in .bss (0x800D11A8; docs/data_map.md, ".bss"). */
int Rumble::s_patterns[RUMBLE_PATTERN_FULL + 1][RUMBLE_PATTERN_STEPS] = {
    {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 1, 0},
    {0, 1, 1, 0, 0, 1, 0, 0}, {0, 1, 0, 0, 0, 1, 0, 1},
    {1, 1, 0, 1, 0, 1, 0, 1}, {0, 1, 1, 1, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};
int Rumble::s_strength[2];
int Rumble::s_motorsOn;
int Rumble::s_enabled[2];
int Rumble::s_pattern[2];
int Rumble::s_step;
// Nothing reads it: it pads this file's .bss to 8, where chunk_46's gSndWorld
// starts (ASPSX aligned it; ld can't: docs/data_map.md, ".bss")
int gRumbleBssPad;
