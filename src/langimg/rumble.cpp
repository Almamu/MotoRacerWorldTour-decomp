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

  gRumbleStep = 0;
  for (i = 0; i < 2; i++) {
    gRumbleEnabled[i] = 1;
  }
  gRumbleOn = 0;
  Reset();
}

void Rumble::Reset() {
  int i;

  for (i = 0; i < 2; i++) {
    gRumblePattern[i] = PATTERN_NONE;
    m_since[i] = NO_JOLT;
    m_fade[i] = FADE_STEPS + 1;
  }
}

void Rumble::Stop() {
  int i;

  gRumbleOn = 0;
  for (i = 0; i < 2; i++) {
    gRumbleEnabled[i] = 0;
    InputRumble(i, 0);
  }
}

/* Each frame (a callback): each channel that's on gets its pattern's step from
 * gRumblePatterns, or 0 while they're off; the step counts to 8. */
void RumbleVSync(void) {
  int i;
  int on = gRumbleOn;

  for (i = 0; i < 2; i++) {
    if (on) {
      if (gRumbleEnabled[i]) {
        InputRumble(i, gRumblePatterns[gRumblePattern[i]][gRumbleStep] |
                           (gRumbleStrength[i] << 8));
      }
    } else if (gRumbleEnabled[i]) {
      InputRumble(i, 0);
    }
  }
  gRumbleStep = (gRumbleStep + 1) & (Rumble::PATTERN_STEPS - 1);
}

/* Player i's pad vibration picked each frame, while it's on: its pattern
 * (gRumblePattern) and strength (gRumbleStrength) from the bike's speed, a
 * jump, a landing and a crash; st holds two counters per player (st->m_since[i]
 * up to 75, st->m_fade[i]). */
void Rumble::Update(int i, RaceEntry *e) {
  int lvl = 0xFF;
  int any;
  CobjetMotoHumain *b;

  if (!gRumbleEnabled[i]) {
    return;
  }
  any = 0;
  if (!e->m_crashing) {
    m_since[i] = NO_JOLT;
    gRumblePattern[i] = PATTERN_NONE;
    gRumbleStrength[i] = 0;
  }
  if (e->m_crashing && m_since[i] == NO_JOLT) {
    any = 1;
    lvl = 0x6F;
    gRumblePattern[i] = 5;
    m_since[i] = 0;
  }
  b = (CobjetMotoHumain *)e->m_bike;
  if (b->OffRoad()) {
    if (b->m_moveSpeed > 0x5000) {
      gRumblePattern[i] = b->m_moveSpeed / 81920 + 1;
      gRumblePattern[i] = gRumblePattern[i] < PATTERN_NONE ? PATTERN_NONE
                          : gRumblePattern[i] > PATTERN_FULL
                              ? PATTERN_FULL
                              : gRumblePattern[i];
      any = 1;
    } else {
      gRumblePattern[i] = PATTERN_NONE;
      any = 0;
    }
  }
  if (b->m_landed && m_since[i] == NO_JOLT) {
    gRumblePattern[i] = 3;
    any = 1;
    m_fade[i] = 2;
    gRumbleStrength[i] = lvl;
  }
  if (m_fade[i] < FADE_STEPS && m_since[i] == NO_JOLT) {
    gRumblePattern[i] = 5;
    gRumbleStrength[i] = lvl - m_fade[i] * 2;
    m_fade[i]++;
    any = 1;
  }
  if (m_since[i] < NO_JOLT) {
    // Read through a pointer to the entry's crash, as the original does (read
    // from e, the loads take other registers)
    CrashBody *q = &e->m_crash;

    if (q->m_touchingMore) {
      gRumblePattern[i] = PATTERN_FULL;
      m_fade[i] = 3;
    } else if (m_fade[i] <= 0) {
      gRumblePattern[i] = PATTERN_NONE;
    }
    if (q->m_touching) {
      gRumbleStrength[i] = 0x40;
    } else {
      gRumbleStrength[i] = 0x10;
    }
    m_since[i]++;
    any = 1;
    if (--gRumblePattern[i] <= 0) {
      gRumblePattern[i] = PATTERN_NONE;
    }
    if (m_since[i] == NO_JOLT) {
      m_fade[i] = 0;
    }
  }
  if (!any) {
    gRumblePattern[i] = PATTERN_NONE;
  }
}

/* The rumble's file is built with -G0, as the original was: no $gp in its
 * code, its initialized data in .data before the libraries' (0x800B8788),
 * its uninitialized globals in .bss (0x800D11A8; docs/data_map.md, ".bss"). */
extern "C" {
int gRumblePatterns[Rumble::PATTERN_FULL + 1][Rumble::PATTERN_STEPS] = {
    {0, 0, 0, 0, 0, 0, 0, 0}, {0, 0, 0, 0, 0, 0, 1, 0},
    {0, 1, 1, 0, 0, 1, 0, 0}, {0, 1, 0, 0, 0, 1, 0, 1},
    {1, 1, 0, 1, 0, 1, 0, 1}, {0, 1, 1, 1, 0, 0, 0, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
};
int gRumbleStrength[2];
int gRumbleOn;
int gRumbleEnabled[2];
int gRumblePattern[2];
int gRumbleStep;
// Nothing reads it: it pads this file's .bss to 8, where chunk_46's gSndWorld
// starts (ASPSX aligned it; ld can't: docs/data_map.md, ".bss")
int D_800D11CC;
}
