#include "langimg/rumble.h"
#include "common.h"
#include "input.h"
#include "langimg/bike.h"
#include "langimg/race.h"
#include "match.h"

/* The game's code built with GCC 2.91.66, -G0: the pads' vibration (rumble.h).
 * One original file (docs/source_files.md).
 * (docs/matching/issue-45-langimg-chunk44.md) */

Rumble::Rumble() {
  int i;

  s_step = 0;
  for (i = 0; i < 2; i++) {
    s_enabled[i] = 1;
  }
  s_motorsOn = 0;
  Reset();
}

void Rumble::Reset() {
  int i;

  for (i = 0; i < 2; i++) {
    s_pattern[i] = PATTERN_NONE;
    m_since[i] = NO_JOLT;
    m_fade[i] = FADE_STEPS + 1;
  }
}

void Rumble::Stop() {
  int i;

  s_motorsOn = 0;
  for (i = 0; i < 2; i++) {
    s_enabled[i] = 0;
    InputRumble(i, 0);
  }
}

/* Each frame (a callback): each channel that's on gets its pattern's step from
 * s_patterns, or 0 while they're off; the step counts to 8. */
void Rumble::OnVSync(void) {
  int i;
  int on = Rumble::s_motorsOn;

  for (i = 0; i < 2; i++) {
    if (on) {
      if (Rumble::s_enabled[i]) {
        InputRumble(i,
                    Rumble::s_patterns[Rumble::s_pattern[i]][Rumble::s_step] |
                        (Rumble::s_strength[i] << 8));
      }
    } else if (Rumble::s_enabled[i]) {
      InputRumble(i, 0);
    }
  }
  Rumble::s_step = (Rumble::s_step + 1) & (Rumble::PATTERN_STEPS - 1);
}

/* Player i's pad vibration picked each frame, while it's on: its pattern
 * (s_pattern) and strength (s_strength) from the bike's speed, a
 * jump, a landing and a crash; st holds two counters per player (st->m_since[i]
 * up to 75, st->m_fade[i]). */
void Rumble::Update(int i, RaceEntry *e) {
  int lvl = 0xFF;
  int any;
  CobjetMotoHumain *b;

  if (!s_enabled[i]) {
    return;
  }
  any = 0;
  if (!e->m_crashing) {
    m_since[i] = NO_JOLT;
    s_pattern[i] = PATTERN_NONE;
    s_strength[i] = 0;
  }
  if (e->m_crashing && m_since[i] == NO_JOLT) {
    any = 1;
    lvl = 0x6F;
    s_pattern[i] = 5;
    m_since[i] = 0;
  }
  b = (CobjetMotoHumain *)e->m_bike;
  if (b->OffRoad()) {
    if (b->m_moveSpeed > 0x5000) {
      s_pattern[i] = b->m_moveSpeed / 81920 + 1;
      s_pattern[i] = s_pattern[i] < PATTERN_NONE   ? PATTERN_NONE
                     : s_pattern[i] > PATTERN_FULL ? PATTERN_FULL
                                                   : s_pattern[i];
      any = 1;
    } else {
      s_pattern[i] = PATTERN_NONE;
      any = 0;
    }
  }
  if (b->m_landed && m_since[i] == NO_JOLT) {
    s_pattern[i] = 3;
    any = 1;
    m_fade[i] = 2;
    s_strength[i] = lvl;
  }
  if (m_fade[i] < FADE_STEPS && m_since[i] == NO_JOLT) {
    s_pattern[i] = 5;
    s_strength[i] = lvl - m_fade[i] * 2;
    m_fade[i]++;
    any = 1;
  }
  if (m_since[i] < NO_JOLT) {
    // Read through a pointer to the entry's crash, as the original does (read
    // from e, the loads take other registers)
    CrashBody *q = &e->m_crash;

    if (q->m_touchingMore) {
      s_pattern[i] = PATTERN_FULL;
      m_fade[i] = 3;
    } else if (m_fade[i] <= 0) {
      s_pattern[i] = PATTERN_NONE;
    }
    if (q->m_touching) {
      s_strength[i] = 0x40;
    } else {
      s_strength[i] = 0x10;
    }
    m_since[i]++;
    any = 1;
    if (--s_pattern[i] <= 0) {
      s_pattern[i] = PATTERN_NONE;
    }
    if (m_since[i] == NO_JOLT) {
      m_fade[i] = 0;
    }
  }
  if (!any) {
    s_pattern[i] = PATTERN_NONE;
  }
}

/* The rumble's file is built with -G0, as the original was: no $gp in its
 * code, its initialized data in .data before the libraries' (0x800B8788),
 * its uninitialized globals in .bss (0x800D11A8; docs/data_map.md, ".bss"). */
int Rumble::s_patterns[PATTERN_FULL + 1][PATTERN_STEPS] = {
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
