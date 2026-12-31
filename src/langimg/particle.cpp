#include "langimg/particle.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/cobjet.h"
#include "langimg/frustum.h"
#include "langimg/loading.h"
#include "langimg/race.h"
#include "langimg/skidmark.h"
#include "langimg/timer.h"
#include "langimg/ui.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <libetc.h>
#include <libgpu.h>
#include <libgte.h>
#include <sys/types.h>

/* The particles' and skid marks' file (docs/source_files.md), GCC 2.91.66, -G8,
 * split addresses, -fmove-all-movables: from chunk_06's Particles::Reset to
 * SVector::FromVector (0x80021138), its deferred inline
 * (docs/matching/issue-7-langimg-chunk06.md, issue-8-langimg-chunk07.md). */

void Particles::Reset() {
  Particle *particle;
  int i;

  m_next = 0;
  m_live = 0;
  m_drawn = 0;
  m_streaks = 0;
  i = PARTICLES_ITEM_COUNT;
  particle = m_items;
  do {
    particle->m_life = 0;
    particle++;
  } while (--i);
  m_nlines = 0;
}

// The particles' kinds and the next random fraction: the particles' .data
// (0x800C4994). Tuning data, in the fields' units (particle.h); each colour
// with the sprite's GPU code above it
ParticleDef gParticleDefs[PARTICLES_KIND_COUNT] = {
    {0,
     38,
     1,
     0,
     1,
     METRES(0.1),
     FIXED(-0.15),
     ONE,
     METRES_PER_SECOND(0.1),
     FIXED(0.2),
     20,
     30,
     {FIXED(0.75), FIXED(1.6), FIXED(2)},
     {FIXED(0.75), FIXED(1.6), FIXED(2)},
     FIXED(0.5),
     {1600, 2400},
     0,
     METRES(0.1),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x30, 0x30, 0x30),
     RGB(0x0A, 0x0A, 0x0A),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     1,
     METRES(0.1),
     FIXED(-0.15),
     ONE,
     METRES_PER_SECOND(0.1),
     FIXED(0.2),
     20,
     30,
     {FIXED(0.75), FIXED(1.6), FIXED(2)},
     {FIXED(0.75), FIXED(1.6), FIXED(2)},
     FIXED(0.5),
     {1600, 2400},
     0,
     METRES(0.1),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x30, 0x30, 0x30),
     RGB(0x0A, 0x0A, 0x0A),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     1,
     METRES(0.2),
     FIXED(-0.02),
     ONE,
     METRES_PER_SECOND(0.7),
     0,
     20,
     25,
     {FIXED(0.3), FIXED(1.5), FIXED(1.8)},
     {FIXED(0.3), FIXED(1.5), FIXED(1.8)},
     FIXED(0.3),
     {2000, 2600},
     0,
     METRES(0.1),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x80, 0x78, 0x6E),
     RGB(0x80, 0x78, 0x6E),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     1,
     METRES(0.2),
     FIXED(-0.02),
     ONE,
     METRES_PER_SECOND(0.7),
     0,
     20,
     25,
     {FIXED(0.3), FIXED(1.5), FIXED(1.8)},
     {FIXED(0.3), FIXED(1.5), FIXED(1.8)},
     FIXED(0.3),
     {2000, 2600},
     0,
     METRES(0.1),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x80, 0x78, 0x6E),
     RGB(0x80, 0x78, 0x6E),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     40,
     0,
     0,
     1,
     METRES(0.2),
     FIXED(0.02),
     ONE,
     METRES_PER_SECOND(1.4),
     FIXED(0.4),
     15,
     20,
     {FIXED(0.6), FIXED(1.4), FIXED(3)},
     {FIXED(0.6), FIXED(1.4), FIXED(3)},
     0,
     {1000, 3800},
     0,
     METRES(0.15),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x5A, 0x46, 0x46),
     RGB(0x56, 0x41, 0x41),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     40,
     0,
     0,
     10,
     METRES(0.2),
     FIXED(0.02),
     ONE,
     METRES_PER_SECOND(1.4),
     FIXED(0.4),
     15,
     20,
     {FIXED(0.6), FIXED(1.4), FIXED(3)},
     {FIXED(0.6), FIXED(1.4), FIXED(3)},
     FIXED(0.3),
     {3500, 4000},
     0,
     METRES(0.15),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x5A, 0x46, 0x46),
     RGB(0x56, 0x41, 0x41),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     39,
     0,
     0,
     10,
     METRES(0.2),
     FIXED(0.02),
     ONE,
     METRES_PER_SECOND(1.4),
     FIXED(0.4),
     15,
     20,
     {FIXED(0.6), FIXED(1.4), FIXED(3)},
     {FIXED(0.6), FIXED(1.4), FIXED(3)},
     0,
     {1000, 3800},
     0,
     METRES(0.15),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x5A, 0x46, 0x46),
     RGB(0x56, 0x41, 0x41),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     41,
     0,
     0,
     1,
     METRES(0.2),
     FIXED(0.81),
     ONE,
     METRES_PER_SECOND(1),
     FIXED(0.1),
     6,
     6,
     {FIXED(0.2), ONE, 0},
     {FIXED(0.2), ONE, 0},
     FIXED(0.8),
     {1000, 1500},
     0,
     METRES(0.5),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x64, 0x64, 0x64),
     RGB(0x64, 0x64, 0x64),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     42,
     0,
     0,
     4,
     METRES(0.1),
     FIXED(0.81),
     ONE,
     METRES_PER_SECOND(1),
     FIXED(0.1),
     6,
     6,
     {FIXED(0.2), ONE, 0},
     {FIXED(0.2), ONE, 0},
     FIXED(0.8),
     {1000, 1500},
     0,
     METRES(0.5),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x64, 0x64, 0x64),
     RGB(0x64, 0x64, 0x64),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     43,
     0,
     0,
     1,
     METRES(0.2),
     FIXED(0.05),
     ONE,
     METRES_PER_SECOND(1),
     FIXED(0.1),
     15,
     25,
     {FIXED(0.6), ONE, FIXED(2)},
     {FIXED(0.6), ONE, 0},
     FIXED(0.8),
     {1000, 1500},
     0,
     METRES(0.2),
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x80, 0x80, 0x6E),
     RGB(0x80, 0x80, 0x6E),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     44,
     0,
     0,
     1,
     METRES(0.2),
     FIXED(0.1),
     ONE,
     METRES_PER_SECOND(0.55),
     0,
     18,
     22,
     {FIXED(0.5), ONE, FIXED(2)},
     {FIXED(0.5), ONE, 0},
     0,
     {1500, 2000},
     0,
     METRES(0.28),
     GPU_POLY_FT4 << GPU_CODE_SHIFT | RGB(0x50, 0x50, 0x50),
     RGB(0x3C, 0x3C, 0x3C),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     45,
     1,
     0,
     4,
     METRES(0.1),
     FIXED(9.81),
     ONE,
     METRES_PER_SECOND(1),
     0,
     2,
     2,
     {ONE, ONE, ONE},
     {ONE, ONE, ONE},
     0,
     {700, 700},
     0,
     METRES(0.1),
     GPU_POLY_FT4 << GPU_CODE_SHIFT | RGB(0x12, 0x0C, 0x09),
     RGB(0x12, 0x0C, 0x09),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     2,
     METRES(0.1),
     FIXED(-1.1),
     ONE,
     METRES_PER_SECOND(1),
     0,
     2,
     30,
     {ONE, ONE, ONE},
     {ONE, ONE, ONE},
     0,
     {1000, 1200},
     0,
     0,
     (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x1E, 0x1E, 0x3C),
     RGB(0x00, 0x00, 0x00),
     {0xFF, 0x7F, 0x0, 0x0}},
    {0,
     38,
     1,
     0,
     4,
     METRES(0.1),
     FIXED(9.81),
     ONE,
     METRES_PER_SECOND(1),
     0,
     2,
     2,
     {ONE, ONE, ONE},
     {ONE, ONE, ONE},
     0,
     {700, 700},
     0,
     METRES(0.1),
     GPU_POLY_FT4 << GPU_CODE_SHIFT | RGB(0x12, 0x0C, 0x09),
     RGB(0x12, 0x0C, 0x09),
     {0xFF, 0x7F, 0x0, 0x0}}};
u16 RandomFractions::s_next = 0;

inline int RandomFractions::Next() { return m_values[(u8)s_next++]; }

inline void Vector3::SetRandomSpread(short range) {
  int x = (gRandomFractions.Next() * range >> 12) - range / 2;
  int y = (gRandomFractions.Next() * range >> 12) - range / 2;
  int z = (gRandomFractions.Next() * range >> 12) - range / 2;

  vx = x;
  vy = y;
  vz = z;
}

// this = first + second through a sum of its own (Particles::Emit's speed,
// group D50: through the inline the call builds &sum in a0; written in the
// loop's body, CSE gives it and the second sum's &sum one pseudo, which loop
// hoists into a saved register). VecAddTo called as void (Particles::Emit,
// group D102): its unused result no longer sets $v0, so frameTime's sign (sra
// 31), which dies in the call's delay slot, can take $v0 as the original's
// (local alloc stretches a life an insn past its end)
inline void Vector3::SetSumOf(Vector3 *first, Vector3 *second) {

  Vector3 sum = *first + *second;
  Set(sum);
}

// The copy's x pinned to $v1 (group D79): free, it took $v0 (local alloc's
// first pick, ahead of y); pinned, y takes $v0, z $a1 and &pos $v1 after x
// dies, as the original
inline void Vector3::CopyPinned(Vector3 *src) {
  register int x asm("$3") = src->vx;

  vx = x;
  vy = src->vy;
  vz = src->vz;
}

/* Particles of a kind along a segment: a step apart, as many a step as
 * the strength gives, spread around it and moving at a velocity. */
void Particles::Emit(int kind, Vector3 *to, Vector3 *from, Vector3 *vel,
                     int strength) {
  Vector3 pos, dir, velocity, velOffset, lastSpawn, posOffset;
  // The kind's entry first and step, length and perStep declared where they
  // are set (group D53): the kind's offset is then a pseudo before theirs, and
  // reload gives it the first spill slot (0x80), then step, length and
  // perStep, as the original
  ParticleDef *kindDef = &gParticleDefs[kind];
  u32 travelled;
  int absStrength;

  dir.SetDiffLoadsFirst(to, from);
  int step = kindDef->m_step;
  int length = dir.Length();
  if (length) {
    dir.Normalize();
  }
  dir.MulFix32(step);
  // one more reference for strength (no instruction): above kindDef in global
  // alloc, $s2
  KEEP_LIVE(strength);
  pos.CopyPinned(from);
  {
    // three pseudos set once: sched1 puts each just above its use, below the
    // copy
    int sign = strength >> 31;
    int flipped = strength ^ sign;

    absStrength = flipped - sign;
  }
  // the clamp into clamped (the original's $v1, absStrength in $v0): the copy
  // is the else arm's, which reorg takes into bnez's delay slot; OPAQUE keeps
  // jump.c from setting clamped = absStrength before the test
  int clamped;

  if (absStrength >= ONE) {
    clamped = ONE;
    OPAQUE(clamped);
  } else {
    clamped = absStrength;
  }
  int perStep = kindDef->m_rate * clamped >> 12;
  travelled = 0;
  do {
    int i;

    for (i = perStep; i; i--) {
      int frameTime;
      int slot;
      // The slot's address in two steps (groups D81, D102): slot *
      // sizeof(Particle) + this (an int sum, the index first), then 0x2584
      // (m_items' offset) added in place after the second sum, as the
      // original's. particle set twice: CSE can't fold the 0x2584 into the
      // stores' offsets, and the sum isn't a birth (a set-once value sched1
      // sinks to its use), so it stays above the timer's load and slot *
      // sizeof(Particle) in $v0 dies before the timer takes $v0
      Particle *particle;
      // The second sum's &pos through a pointer set first in the inner loop
      // (group D64): loop hoists it to the inner loop's entry, after its test,
      // and reload spills it there (0x90), as the original; set at the outer
      // loop's top, CSE shared it with the copy's &pos
      Vector3 *emitPos = &pos;
      ParticleDef *def = &gParticleDefs[kind];

      // frameTime first (its divisor's constant is hoisted before the
      // table's), then slot read before the spread (group D102): egcs's
      // anti_dependence lets a field load through a pointer pass a plain
      // global's store, so neither the load nor slot * sizeof(Particle) waits
      // for the spread's s_next stores (read after one,
      // true_dependence ties it to it). The frame's length in 4.12 seconds
      frameTime = (gTimer.m_frameMs << 12) / SECONDS(1);
      slot = m_next;
      velOffset.SetRandomSpread(def->m_spread);
      particle = (Particle *)(slot * (int)sizeof(Particle) + (int)this);
      velocity.SetSumOf(vel, &velOffset);
      velocity.MulShift(frameTime * def->m_speed, 24);
      posOffset.SetRandomSpread(def->m_posSpread);
      {

        Vector3 spawnPos = posOffset + *emitPos;
        // A workaround (group D94): spawnPos.vx and def->m_sprite read before
        // the stores, as the original's loads. particle's base is unknown to
        // alias analysis (the sum of the argument and slot * sizeof(Particle)
        // has none), so def's load can't pass the store to particle->m_def
        int spawnX = spawnPos.vx;
        u16 sprite = def->m_sprite;
        particle = (Particle *)((u8 *)particle + 0x2584);
        particle->m_def = def;
        particle->m_sprite = sprite;
        particle->m_pos.SetWithX(spawnX, &spawnPos);
        particle->m_vel.Copy(velocity);
        particle->m_life =
            def->m_life[0] +
            (gRandomFractions.Next() * (def->m_life[1] - def->m_life[0]) >> 12);
        lastSpawn.Set(spawnPos);
      }
      particle->m_scale =
          def->m_scaleMin +
          (gRandomFractions.Next() * (def->m_scaleMax - def->m_scaleMin) >> 12);
      particle->m_colour = def->m_colour;
      // the fade a time step such that m_life * m_fade >> 6 is ONE (Step's
      // alpha)
      particle->m_fade = (ONE << 6) / particle->m_life;
      {
        int partLength = def->m_mid ? def->m_mid : 1;
        // aDelta and bDelta: one ramp each, in $a0 and $a1 as the original
        // (aDelta pinned: free it takes $a1 with bDelta); each difference into
        // the variable, then the subtraction. The steps in 16.16 (m_shift)
        register int aDelta asm("$4");
        int bDelta;

        aDelta = def->m_a[1];
        aDelta -= def->m_a[0];
        particle->m_a.m_step[0] = aDelta;
        particle->m_a.m_shift[0] = 16;
        particle->m_a.m_step[0] = (aDelta << 16) / partLength;
        bDelta = def->m_b[1];
        bDelta -= def->m_b[0];
        particle->m_b.m_step[0] = bDelta;
        particle->m_b.m_shift[0] = 16;
        particle->m_b.m_step[0] = (bDelta << 16) / partLength;
        // in two statements: in one, fold makes it mid != ONE ? ONE - mid
        // : 0xFFF
        partLength = def->m_mid != ONE ? def->m_mid : 1;
        partLength = ONE - partLength;
        aDelta = def->m_a[2];
        aDelta -= def->m_a[1];
        particle->m_a.m_step[1] = aDelta;
        particle->m_a.m_shift[1] = 16;
        particle->m_a.m_step[1] = (aDelta << 16) / partLength;
        bDelta = def->m_b[2];
        bDelta -= def->m_b[1];
        particle->m_b.m_step[1] = bDelta;
        particle->m_b.m_shift[1] = 16;
        particle->m_b.m_step[1] = (bDelta << 16) / partLength;
      }
      if (++slot == PARTICLES_ITEM_COUNT) {
        slot = 0;
      }
      m_next = slot;
    }
    pos += dir;
    travelled += step;
  } while (travelled < (u32)length);
}

/* The particles' frame: moved, slowed, aged and faded; the live ones
 * counted. */
void Particles::Step() {
  int i = PARTICLES_ITEM_COUNT;
  Particle *particle = m_items;
  int frameTime = (gTimer.m_frameMs << 12) / SECONDS(1); // in 4.12 seconds
  int live = 0;

  do {
    int life = particle->m_life;

    if (life) {
      if (frameTime < life) {
        int x = particle->m_pos.vx;
        int y = particle->m_pos.vy;
        int z = particle->m_pos.vz;
        ParticleDef *def = particle->m_def;

        particle->m_prev.vx = x;
        particle->m_prev.vy = y;
        particle->m_prev.vz = z;
        {
          int fall = def->m_gravity * frameTime;
          int vx = particle->m_vel.vx;
          int vy = particle->m_vel.vy;
          int vz = particle->m_vel.vz;

          x += vx;
          y += vy;
          z += vz;
          particle->m_pos.vx = x;
          particle->m_pos.vy = y;
          particle->m_pos.vz = z;
          vy -= fall >> 12;
          particle->m_vel.vy = vy;
        }
        particle->m_vel.MulFix32(def->m_drag);
        live++;
        particle->m_alpha = ONE - ((life * particle->m_fade) >> 6);
        life -= frameTime;
      } else {
        life = 0;
      }
      particle->m_life = life;
    }
    particle++;
  } while (--i);
  m_live = live;
}

/* The old chunk_07 */

/* Matched in group D103 after many rounds of register work (groups 1p-1am,
 * D19-D98 in docs/matching/issue-8-langimg-chunk07.md): the pins, do-whiles and
 * reused variables below each give one of the original's registers or orders;
 * each comment names its group. The particles have the original's $fp, cz and
 * drawn are spilled and otLength and the OT have $t8/$t9 as there. */

/* The particles drawn as sprites (POLY_FT4, 9 words), through the camera:
 * the particle's sprite (Vrm::s_table, by m_sprite), sized by the depth cue
 * (m_scale, IR0 after rtps) and its two ramps, coloured by depth
 * cueing its colour towards its far colour by its age. Drawn twice for
 * the particles that ask for it, the second with the next blend mode.
 * Lines (Particles::DrawStreaks) if m_streaks is set; the count drawn in
 * m_drawn.
 */
static inline int ClampOtZ(int z, int limit, int otLength) {
  if (z >= limit) {
    z = otLength - 6;
  }
  return z;
}

void Particles::Draw() {
  Camera *cam;
  // Pinned to the original's $v0, with the matrix address below (a workaround,
  // group D98: local alloc tries a range two slots wider first, over which the
  // matrix address still holds $v0, and lens took $a1)
  register CameraLens *lens asm("$2");
  int lensDepth;
  u_long *ot;
  u_long *packet;
  int otLength;
  int cx;
  int cy;
  int cz;
  int drawn;
  int lastSprite;
  Particle *particle;
  int i;
  int uv0, tpage, uv2, uv3;
  u8 **sprites;

  DrawLines();
  if (m_streaks) {
    DrawStreaks();
    return;
  }
  // After the if (group D103): i's life one insn shorter (179), so with drawn's
  // 154 it stays ahead of drawn in global alloc's order. reorg still moves it
  // into the branch's delay slot.
  i = PARTICLES_ITEM_COUNT;
  particle = m_items;
  cam = gCamera;
  // The matrix address pinned to $v0 as well (group D98; the do { } while (0)
  // group D73 had around the rotation is no longer needed)
  {
    register Matrix *mv asm("$2") = &cam->m_view;

    GTE_SET_ROT_VA(mv);
  }
  lens = cam->m_lens;
  lensDepth = lens->m_otLength << 16;
  {
    // The Z scale factors in Particles::DrawStreaks' shape (the `<< 11` first;
    // groups D19 and D81's pins on curFar and curFarHalf are no longer needed
    // since group D98)
    int curFar = lens->m_curFar;
    int curFarHalf = curFar << 11;

    GTE_SET_ZSF(lensDepth / ((curFar << 12) + curFarHalf),
                lensDepth / (curFar << 13));
  }
  otLength = gOtBuffer->m_len;
  cx = cam->m_pos.vx;
  ot = gOt;
  packet = (u_long *)gPacketNext;
  cy = cam->m_pos.vy;
  cz = cam->m_pos.vz;
  // the particles sorted 50 of the OT's slots nearer than their depth (a
  // bias; its reason isn't known)
  ot -= 50;
  GTE_CTC2(0, 5);
  GTE_CTC2(0, 6);
  GTE_CTC2(0, 7);
  GTE_CTC2(0, 28);
  // After the CTC2s, where the original stores the spilled drawn's 0. Its life
  // (154
  // insns with the barrier after the loop) keeps it after i in global alloc's
  // order, so i takes $s3 and the sprite's words $s5-$s7 as in the original
  // (groups D70, D98 and D103).
  drawn = 0;
  sprites = (u8 **)Vrm::s_table;
  lastSprite = 0;
  for (; i != 0; particle++, i--) {
    ParticleDef *def;
    int twice;
    u_long *second, *first, *secondCopy;
    int scale, flag, age, y, z, otLimit;
    // The height pinned to the original's $v1 (a workaround, group D98): with
    // $v1 taken over the second arm's MULSHIFT, its result and temporary take
    // the original's $a0/$a2, and particle (which the temporary's $a2
    // conflicts with) the original's $t0
    register int height asm("$3");
    // A workaround (group D79): the ramps' widthRamp pinned to the original's
    // $a3, so def takes the original's $a2. width was pinned too until group
    // D98: free again
    // (it is also the screen position, global), x's sign extension's temporary
    // no longer ties to it
    int width;
    register int widthRamp asm("$7");

    if (!particle->m_life) {
      continue;
    }
    first = packet;
    second = packet + 10; // after the first sprite: a POLY_FT4 is 10 words
    secondCopy = second;
    // A workaround: the original keeps the copy in a register of its own
    // ($t3, the second sprite's corners stored through it, second in $t4);
    // CSE would fold it back into second (98 to 89 aligned, group D70).
    OPAQUE(secondCopy);
    {
      // The position's three loads first (group D98): cx's reload then follows
      // them, as the original's
      int posX = particle->m_pos.vx;
      int posY = particle->m_pos.vy;
      int posZ = particle->m_pos.vz;

      posX -= cx;
      posY -= cy;
      posZ -= cz;

      posX >>= 5;
      posY >>= 5;
      posZ >>= 5;

      GTE_MTC2(XY(posX, posY), 0);
      GTE_MTC2(posZ, 1);
    }
    GTE_CTC2((u16)particle->m_scale, 27);
    gte_rtps();
    def = particle->m_def;
    twice = def->m_double;
    if (lastSprite != particle->m_sprite) {
      u8 *texture = sprites[particle->m_sprite];

      // A workaround (docs/decomp.md, "Loop-note workarounds"): lastSprite's
      // store in a do-while (0), 479 lines off without
      do {
        lastSprite = particle->m_sprite;
      } while (0);
      // blendBits pinned to the original's $v0 (a workaround, group D81: free
      // it takes $a0, lastSprite's register, after lastSprite's store)
      register int blendBits asm("$2") = def->m_blend
                                         << PARTICLE_DEF_BLEND_SHIFT;
      uv0 = ((int *)texture)[0];
      tpage = ((int *)texture)[1];
      uv2 = ((u16 *)texture)[4];
      uv3 = ((u16 *)texture)[5];
      tpage |= blendBits;
    }
    // The tag a variable of its own and the second sprite's nextBlend too
    // (group D81): the tag takes the original's $v0 and nextBlend $t7, and the
    // second sprite's tag is stored before the sum (free, the constant took $v0
    // and the tag $t7; 59 to 47 aligned)
    int tag = 9 << GPU_TAG_LEN_SHIFT; // a POLY_FT4's 9 words after the tag
    packet[0] = tag;
    packet[3] = uv0;
    packet[5] = tpage;
    packet[7] = uv2;
    packet[9] = uv3;
    if (twice) {
      int nextBlend = 1 << PARTICLE_DEF_BLEND_SHIFT;

      second[0] = tag;
      second[3] = uv0;
      second[5] = tpage + nextBlend;
      second[7] = uv2;
      second[9] = uv3;
    }
    GTE_CFC2(flag, 31);
    if (flag) {
      continue;
    }
    GTE_MFC2(scale, 8);
    // The colour a variable of its own, in the original's $v1 (a workaround,
    // group D79: pinned, 62 to 59 aligned with the shifts in this order; free
    // it takes $v0)
    register int farColour asm("$3") = def->m_farColour;
    GTE_LWC2(6, 0x34, def); // def->m_colour (its offset) into RGB
    {
      int farBlue = (farColour >> 12) & 0xFF0;
      int farGreen;
      int farRed;

      // A workaround (group D98): farGreen's shift and farRed in a
      // do { } while (0) and farGreen's mask after it, for the original's order
      // (sra, sll, and farRed's mask first)
      do {
        farGreen = farColour >> 4;
        farRed = farColour << 4 & 0xFF0;
      } while (0);
      farGreen &= 0xFF0;
      GTE_CTC2(farRed, 21);
      GTE_CTC2(farGreen, 22);
      GTE_CTC2(farBlue, 23);
    }
    GTE_MTC2((u16)particle->m_alpha, 8);
    gte_dpcs();
    GTE_SWC2(22, 4, first);
    otLimit = otLength - 5;
    if (twice) {
      GTE_SWC2(22, 4, secondCopy);
    }
    age = particle->m_alpha;
    if (age < def->m_mid) {
      widthRamp =
          MULSHIFT(particle->m_a.m_step[0], age, particle->m_a.m_shift[0]);
      width = scale * (def->m_a[0] + widthRamp) >> 15;
      // loaded into the pinned height, so the MULSHIFT's result takes $a0
      // (group D98)
      height = def->m_b[0];
      height +=
          MULSHIFT(particle->m_b.m_step[0], age, particle->m_b.m_shift[0]);
    } else {
      // The age past the middle a block-local (group D98): local alloc gives it
      // $a1, so the last MULSHIFT's temporary (an earlyclobber, a1 an input
      // dying there) skips $a1 for the original's $a2
      int pastMid = age - def->m_mid;

      widthRamp =
          MULSHIFT(particle->m_a.m_step[1], pastMid, particle->m_a.m_shift[1]);
      width = scale * (def->m_a[1] + widthRamp) >> 15;
      // the sum into the load's variable, and the scaled height into scale
      // (group D81): the step and shift take the original's $t7 and $s1, the
      // scaled value scale's $t2
      height = def->m_b[1];
      height +=
          MULSHIFT(particle->m_b.m_step[1], pastMid, particle->m_b.m_shift[1]);
    }
    // The variables reused (group D98), as the original's registers show: the
    // product and the half width in the pinned height ($v1), the screen
    // position and its x in width ($a3, global: x's temporary then takes $v0),
    // the depth in z ($a2, where the OT's z goes)
    height = scale * height;
    scale = height >> 15;
    height = width >> 1;
    GTE_MFC2(width, 14);
    GTE_MFC2(z, 19);
    y = width >> 16;
    GTE_MTC2(z, 17);
    GTE_MTC2(z, 18);
    width = (short)width;
    gte_avsz3_b();
    {
      int x0 = (width - height) & 0xFFFF;
      int y0 = (y - scale) << 16;
      int topLeft = x0 | y0;
      int x1 = (width + height) & 0xFFFF;
      int topRight = x1 | y0;
      int y1 = y << 16;
      int bottomRight = x1 | y1;
      int bottomLeft = x0 | y1;

      packet[2] = topLeft;
      packet[4] = topRight;
      packet[8] = bottomRight;
      packet[6] = bottomLeft;
      if (twice) {
        secondCopy[2] = topLeft;
        secondCopy[4] = topRight;
        secondCopy[8] = bottomRight;
        secondCopy[6] = bottomLeft;
      }
    }
    GTE_MFC2(z, 7);
    ADD_PRIM(ot + ClampOtZ(z, otLimit, otLength), packet);
    packet = secondCopy;
    if (twice) {
      ADD_PRIM(ot + ClampOtZ(z, otLimit, otLength), packet);
      packet = second + 10; // past the second POLY_FT4
    }
    drawn++;
  }
  // A workaround (group D103): an empty asm, which emits nothing, makes drawn's
  // life one insn longer (153 to 154), so its global-alloc priority (779) stays
  // below i's (782)
  DELAY_SLOT_BARRIER();
  gPacketNext = (u8 *)packet;
  m_drawn = drawn;
}

/* The particles drawn as lines (LINE_F2, white) from their position to
 * their last one, through the camera; the count drawn in m_drawn. Written
 * as its twin Particles::DrawLines (the same code where the two originals are
 * the same); the count's li goes up among the prologue's stores. */
void Particles::DrawStreaks() {
  Camera *cam = gCamera;
  CameraLens *lens;
  int lensDepth;
  int code;
  int tag;
  u_long *ot;
  u_long *packet;
  int otLength;
  int cx;
  int cy;
  int cz;
  int drawn;
  Particle *particle;
  int i;

  i = PARTICLES_ITEM_COUNT;
  GTE_SET_ROT_VA_SPLIT(&cam->m_view);
  // A workaround (docs/decomp.md, "Loop-note workarounds"): the lens's load in
  // a do-while (0), or it and lensDepth swap $v0 and $v1
  do {
    lens = cam->m_lens;
  } while (0);
  lensDepth = lens->m_otLength << 16;
  {
    int curFarHalf = lens->m_curFar << 11;
    GTE_SET_ZSF(lensDepth / ((lens->m_curFar << 12) + curFarHalf),
                lensDepth / (lens->m_curFar << 13));
  }
  code = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0xFF, 0xFF, 0xFF)); // white
  ot = gOt;
  packet = (u_long *)gPacketNext;
  otLength = gOtBuffer->m_len;
  cx = cam->m_pos.vx;
  cy = cam->m_pos.vy;
  cz = cam->m_pos.vz;
  ot -= 50; // the bias Particles::Draw's sprites have
  GTE_SET_TRANS_0_SPLIT();
  drawn = 0;
  tag = 3 << GPU_TAG_LEN_SHIFT; // a LINE_F2's 3 words after the tag
  particle = m_items;
  for (; i != 0; particle++, i--) {
    u_long *prim = packet;
    int z;

    if (!particle->m_life) {
      continue;
    }
    {
      int posX = particle->m_pos.vx - cx;
      int posY = particle->m_pos.vy - cy;
      int posZ = particle->m_pos.vz - cz;
      int prevX = particle->m_prev.vx - cx;
      int prevY = particle->m_prev.vy - cy;
      int prevZ = particle->m_prev.vz - cz;
      int prevXY;

      // A workaround (docs/decomp.md, "Loop-note workarounds"): the first
      // point's shifts in a do-while (0), for the original's order and
      // registers
      do {
        posX >>= 5;
        posY >>= 5;
        posZ >>= 5;
      } while (0);
      prevX >>= 5;
      prevY >>= 5;
      prevZ >>= 5;
      GTE_MTC2(XY(posX, posY), 0);
      GTE_MTC2(posZ, 1);
      prevXY = XY(prevX, prevY);
      GTE_MTC2(prevXY, 2);
      GTE_MTC2(prevZ, 3);
      GTE_MTC2(prevXY, 4);
      GTE_MTC2(prevZ, 5);
    }
    gte_rtpt();
    packet[0] = tag;
    packet[1] = code;
    {
      int flag;

      GTE_CFC2(flag, 31);
      if (flag) {
        continue;
      }
    }
    gte_avsz3_b();
    GTE_SWC2(12, 8, prim);
    GTE_SWC2(13, 12, prim);
    GTE_MFC2(z, 7);
    if (z >= otLength - 5) {
      z = otLength - 6;
    }
    {
      u_long *otEntry = ot + z;

      ADD_PRIM(otEntry, packet);
    }
    packet += 4;
    drawn++;
  }
  m_drawn = drawn;
  gPacketNext = (u8 *)packet;
}

/* The lines queued for the frame drawn (LINE_F2, white) as
 * Particles::DrawStreaks draws the particles, and the queue emptied. */
void Particles::DrawLines() {
  Camera *cam = gCamera;
  CameraLens *lens;
  int count = m_nlines;
  int lensDepth;
  int code;
  int tag;
  u_long *ot;
  u_long *packet;
  int otLength;
  int cx;
  int cy;
  int cz;
  Particle *line;

  GTE_SET_ROT_VA_SPLIT(&cam->m_view);
  // A workaround (docs/decomp.md, "Loop-note workarounds"): the lens's load in
  // a do-while (0), or it and lensDepth swap $v0 and $v1
  do {
    lens = cam->m_lens;
  } while (0);
  lensDepth = lens->m_otLength << 16;
  {
    int curFarHalf = lens->m_curFar << 11;
    GTE_SET_ZSF(lensDepth / ((lens->m_curFar << 12) + curFarHalf),
                lensDepth / (lens->m_curFar << 13));
  }
  code = (GPU_LINE_F2 << GPU_CODE_SHIFT | RGB(0xFF, 0xFF, 0xFF)); // white
  otLength = gOtBuffer->m_len;
  packet = (u_long *)gPacketNext;
  ot = gOt;
  cx = cam->m_pos.vx;
  cy = cam->m_pos.vy;
  cz = cam->m_pos.vz;
  GTE_SET_TRANS_0_SPLIT();
  tag = 3 << GPU_TAG_LEN_SHIFT; // a LINE_F2's 3 words after the tag
  for (line = m_lines; count != 0; line++, count--) {
    u_long *prim = packet;
    int z;

    {
      int posX = line->m_pos.vx - cx;
      int posY = line->m_pos.vy - cy;
      int posZ = line->m_pos.vz - cz;
      int prevX = line->m_prev.vx - cx;
      int prevY = line->m_prev.vy - cy;
      int prevZ = line->m_prev.vz - cz;
      int prevXY;

      // A workaround (docs/decomp.md, "Loop-note workarounds"): the first
      // point's shifts in a do-while (0), for the original's order and
      // registers
      do {
        posX >>= 5;
        posY >>= 5;
        posZ >>= 5;
      } while (0);
      prevX >>= 5;
      prevY >>= 5;
      prevZ >>= 5;
      GTE_MTC2(XY(posX, posY), 0);
      GTE_MTC2(posZ, 1);
      prevXY = XY(prevX, prevY);
      GTE_MTC2(prevXY, 2);
      GTE_MTC2(prevZ, 3);
      GTE_MTC2(prevXY, 4);
      GTE_MTC2(prevZ, 5);
    }
    gte_rtpt();
    packet[0] = tag;
    packet[1] = code;
    {
      int flag;

      GTE_CFC2(flag, 31);
      if (flag) {
        continue;
      }
    }
    gte_avsz3_b();
    GTE_SWC2(12, 8, prim);
    GTE_SWC2(13, 12, prim);
    GTE_MFC2(z, 7);
    if (z >= otLength - 5) {
      z = otLength - 6;
    }
    {
      u_long *otEntry = ot + z;

      ADD_PRIM(otEntry, packet);
    }
    packet += 4;
  }
  m_nlines = 0;
  gPacketNext = (u8 *)packet;
}

/* Empty in the shipped game: the level loader (chunk_29) calls it once, after
 * the textures and before the sounds. Between the particles' and the skid
 * marks' functions, it may be either's: what it was for isn't known, so it
 * is named by when it's called. */
void Particles::OnTexturesLoaded() {}

void SkidNode::Init() {
  m_next = SKID_NONE;
  m_prev = SKID_NONE;
  m_mark = SKID_NODE_NO_MARK;
}

/* The node's next, or 0. */
SkidNode *SkidNode::Next() {
  SkidNode *next = 0;

  if (m_next != SKID_NONE) {
    next = this + m_next;
  }
  return next;
}

/* Links the node offset away after this one. */
void SkidNode::Link(int offset) {
  m_prev = offset;
  this[(short)offset].m_next = -offset;
}

/* Unlinks a node from its previous; returns its slot if it was its slot's
 * first, SKID_NODE_NO_MARK otherwise. */
int SkidNode::UnlinkPrev() {
  int mark = SKID_NODE_NO_MARK;

  if (m_mark != SKID_NODE_NO_MARK) {
    if (m_prev != SKID_NONE) {
      this[m_prev].m_next = SKID_NONE;
      m_prev = SKID_NONE;
    } else {
      mark = m_mark;
    }
    m_mark = SKID_NODE_NO_MARK;
  }
  return mark;
}

/* Unlinks a node from its next; returns the next, or 0. */
SkidNode *SkidNode::UnlinkNext() {
  SkidNode *next = 0;

  if (m_mark != SKID_NODE_NO_MARK) {
    if (m_next != SKID_NONE) {
      next = this + m_next;
      next->m_prev = SKID_NONE;
      m_next = SKID_NONE;
    }
    m_mark = SKID_NODE_NO_MARK;
  }
  return next;
}

void SkidMark::Init() { m_first = SKID_NONE; }

int SkidMark::TakeFirst() {
  int first = m_first;

  m_first = SKID_NONE;
  return first;
}

void SkidMarks::Reset() {
  int i;

  m_nextMark = 0;
  m_nextNode = 0;
  if (m_nodes) {
    for (i = 0; i < m_count; i++) {
      m_nodes[i].SkidNode::Init();
    }
  }
  for (i = 0; (u32)i < SKID_MARKS_MARK_COUNT; i++) {
    m_marks[i].SkidMark::Init();
  }
}

/* Gives the pool its memory: as many nodes as fit, SKID_MARKS_MAX_NODES at
 * most. Returns what's left. */
int SkidMarks::Alloc(SkidNode *mem, u32 size) {
  int count = size / sizeof(SkidNode);

  if (count > SKID_MARKS_MAX_NODES) {
    count = SKID_MARKS_MAX_NODES;
  }
  m_count = count;
  m_nodes = mem;
  return size - (short)count * sizeof(SkidNode);
}

/* Empties a slot. */
void SkidMarks::FreeMark(int slot) {
  int first = m_marks[slot].TakeFirst();

  if (first != SKID_NONE) {
    SkidNode *node = &m_nodes[first];

    while ((node = node->UnlinkNext())) {
    }
  }
}

/* Takes a node out; its slot emptied if it was the first. */
void SkidMarks::FreeNode(int node) {
  int slot = m_nodes[node].UnlinkPrev();

  if (slot != SKID_NODE_NO_MARK) {
    m_marks[slot].TakeFirst();
  }
}

inline void SkidBase::ToVector(Vector3 *out) {
  int x = this->x;
  int y = this->y;
  int z = this->z;

  out->vx = x;
  out->vy = y;
  out->vz = z;
}

/* A node's ends from a matrix and a width at a position; its slot's box
 * grown to them and its base. */
/* A node's two ends placed by the matrix, its slot's box grown to them, the
 * previous node turned towards it. The mark's base becomes the left end >> 12;
 * the node keeps the left end's rest (in 1/32), the previous node its offset
 * from this one's left end. boxMin is a scratch vector until the box. */
void SkidMarks::Place(Matrix *matrix, Vector3 *pos, int width, int slot) {
  Vector3 left, right, across, leftOffset, leftBase, leftBaseUnits, boxMin,
      boxMax, point, boxSum, prevEnd, shifted, base;
  SkidNode *prev;
  int sizeZ, sizeX, sizeY;

  left.Set(-width / 2, 0, 0);
  right.vx = width / 2;
  right.vy = 0;
  right.vz = 0;
  matrix->Rotate(&left, &left);
  right.RotateGteInPlace();
  left += *pos;
  right += *pos;
  boxMin.SetDiff(right, left);
  across.Set(boxMin);
  boxMin.SetShr(left, 12);
  leftBase.Set(boxMin);
  // Built in boxMin by a placement new of its own: &leftBase is then one
  // pseudo (spilled)
  // up to SVector::FromVector, as the original's (through SetShl's reference
  // it's rebuilt at each use)
  new (&boxMin) Vector3(leftBase << 12);
  leftBaseUnits.Set(boxMin);
  boxMin.SetDiff(left, leftBaseUnits);
  leftOffset.Set(boxMin);
  {
    int markSize = m_marks[slot].m_size;

    boxMin.Set(m_marks[slot].m_pos);
    boxMax.Set(m_marks[slot].m_pos);
    boxMin -= markSize;
    boxMax += markSize;
  }
  boxMin.Min(left);
  boxMax.Max(left);
  boxMin.Min(right);
  boxMax.Max(right);
  {
    Vector3 *pointPtr = &point;

    boxSum.SetSum(boxMin, boxMax);
    pointPtr->SetShr(boxSum, 1);
  }
  m_marks[slot].m_pos.Set(point);
  sizeY = boxMax.vy - boxMin.vy;
  sizeX = boxMax.vx - boxMin.vx;
  if (sizeY < sizeX) {
    sizeY = sizeX;
  }
  sizeZ = boxMax.vz - boxMin.vz;
  if (sizeZ < sizeY) {
    sizeZ = sizeY;
  }
  m_marks[slot].m_size = sizeZ >> 1;
  prev = m_nodes[m_nextNode].Next();
  if (prev) {
    int prevX = prev->m_x;
    int prevY = prev->m_y;
    int prevZ = prev->m_z;

    point.vx = prevX;
    point.vy = prevY;
    point.vz = prevZ;
    m_marks[slot].m_base.ToVector(&base);
    shifted.SetShl(base, 7);
    prevEnd.Set(shifted);
    prevEnd += point;
    Vector3 leftUnits = left >> 5;
    shifted.SetDiff(prevEnd, leftUnits);
    point.Set(shifted);
    prev->m_x = point.vx;
    prev->m_y = point.vy;
    prev->m_z = point.vz;
  }
  ((SVector *)&point)->FromVector(leftBase);
  m_marks[slot].m_base = *(SkidBase *)&point;
  left >>= 5;
  leftOffset >>= 5;
  across >>= 5;
  m_nodes[m_nextNode].m_x = leftOffset.vx;
  m_nodes[m_nextNode].m_y = leftOffset.vy;
  m_nodes[m_nextNode].m_z = leftOffset.vz;
  m_nodes[m_nextNode].m_dirX = across.vx;
  m_nodes[m_nextNode].m_dirZ = across.vz;
}

void SkidMarks::Advance() {
  if (++m_nextNode == m_count) {
    m_nextNode = 0;
  }
}

/* Copies a vector, read first (SkidMarks::Start needs it as an inline) */

/* Adds a position at the cursors: a node and a slot. Returns the handle,
 * the node's index and the slot's. */
int SkidMarks::Start(Matrix *matrix, Vector3 *pos, int width) {
  int handle;

  FreeNode(m_nextNode);
  FreeMark(m_nextMark);
  m_marks[m_nextMark].m_pos.Set(*pos);
  m_marks[m_nextMark].m_size = 0;
  Place(matrix, pos, width, m_nextMark);
  m_nodes[m_nextNode].m_mark = m_nextMark;
  m_marks[m_nextMark].m_first = m_nextNode;
  handle = (m_nextNode << SKID_MARKS_HANDLE_NODE_SHIFT) | m_nextMark;
  Advance();
  if ((u16)++m_nextMark == SKID_MARKS_MARK_COUNT) {
    m_nextMark = 0;
  }
  return handle;
}

/* Adds a node to a handle's slot, linked to the handle's node. Returns
 * the new handle, or SKID_MARKS_NO_HANDLE. */
int SkidMarks::Add(int handle, Matrix *matrix, Vector3 *pos, int width) {
  if (handle != SKID_MARKS_NO_HANDLE) {
    int node = handle >> SKID_MARKS_HANDLE_NODE_SHIFT;
    int slot = m_nodes[node].m_mark;

    if (slot != (handle & SKID_MARKS_HANDLE_MARK_MASK)) {
      handle = SKID_MARKS_NO_HANDLE;
    } else {
      FreeNode(m_nextNode);
      m_nodes[node].Link(m_nextNode - node);
      m_nodes[m_nextNode].m_mark = slot;
      Place(matrix, pos, width, slot);
      m_marks[slot].m_first = m_nextNode;
      handle = (m_nextNode << SKID_MARKS_HANDLE_NODE_SHIFT) | slot;
      Advance();
      return handle;
    }
  }
  return handle;
}

/* The slots seen, in the scratchpad, then drawn. */
void SkidMarks::Draw() {
  Cull((u8 *)getScratchAddr(0));
  DrawSeen((u8 *)getScratchAddr(0));
}

/* Which slots the camera sees: a sphere 1.5 times the slot's size, in
 * front of the camera and within the frustum's distance. */
void SkidMarks::Cull(u8 *seen) {
  Frustum *frustum = &gFrustum; // small: its address one la into $s4
  SkidMark *mark = m_marks;
  int i = SKID_MARKS_MARK_COUNT;
  int far = frustum->m_far >> 8;
  int cx = gCamera->m_pos.vx;
  int cy = gCamera->m_pos.vy;
  int cz = gCamera->m_pos.vz;

  frustum->CullBegin(0);
  do {
    int visible = 0;

    if (mark->m_first != SKID_NONE) {
      int radius = mark->m_size;
      int x = mark->m_pos.vx;
      int y = mark->m_pos.vy;
      int z = mark->m_pos.vz;
      int viewX;
      int viewY;
      int inFront;

      x -= cx;
      y -= cy;
      z -= cz;
      radius += radius >> 1;
      radius >>= 8;
      viewX = x >> 8;
      viewY = y >> 8;
      z >>= 8;
      GTE_SET_IR(viewX, viewY, z);
      GTE_MVMVA_LIR();
      GTE_GET_MAC(viewX, viewY, z);
      inFront = 0;
      if (viewX < radius && viewY < radius && z < radius) {
        int depth = -viewY;

        inFront = depth < far + radius;
      }
      visible = inFront;
    }
    *seen = visible;
    mark++;
    seen++;
  } while (--i);
  frustum->CullEnd();
}

/* The old chunk_07b: SkidMarks::DrawSeen */

/* Compiled, not hand-written (group D22): this draft gives the original's
 * frame, its eleven spill slots in the same places (0 to 0x28: the camera's
 * position, len, the OT, the sprite's three words, the two restart pointers,
 * the z field's pointer) and its first 95 instructions exactly, the $s6 spill
 * register included, once built with split addresses: the original splits
 * Vrm::s_table[46]'s %hi and %lo into two registers, while SkidMarks::Cull
 * before it needs chunk_07's unsplit addresses, hence this chunk of its own
 * (group D22b). 190 aligned as D22 left it; next read before its test (next's
 * own register, $t2, as the original) 187; a greedy sweep's do { } while (0)s,
 * a split and swaps 110 (they move loop weights, not the original's shape).
 * Group D50: the mark's coordinates shifted in place, the node's address after
 * them, its m_16 read into z1, and pins for the packet ($a2), z1 and the two
 * corners: 62 aligned (tpage now in $fp and the z field's pointer spilled, as
 * the original). 281 instructions to 282. Group D53: the packet advanced before
 * the count's test (the original's add is in its delay slot; the test's local
 * then leaves $a3 to the node's pointer, and the packet takes $a2 unpinned),
 * drawn's test in a do { } while (0), the constants in variables (pinned or
 * left without a register, see below) and size and xy0 pinned: 32 aligned, 282
 * instructions. Group D57: the two constants' sets unraised (OPAQUE), size = 1
 * before the moves, and the stores' and node sums' order from a search: 24
 * aligned. Group D62: each arm's stores in the original's order (the gouraud
 * arm's two colours, its two codes, then the tag and the sprite's words; the
 * flat arm's in packet order): 18 aligned. Group D64: the node steps in
 * variables set twice (the loads in the original's order), x's low half and x1
 * kept live past their ors, and rtpt with one nop before it: 4 aligned. Group
 * D69 (matched): x's low half one global pseudo for both nodes, and dy kept
 * live past its andi (once at the first node, twice in the loop), so dy
 * outranks it in global alloc, takes $v0, and the low half takes $v1, as the
 * original. With the file's -fmove-all-movables: the restart a loop made of a
 * goto, not for (;;) with continue, so loop.c doesn't hoist the restart test's
 * &p->m_marks out of it into a spill slot (the original builds it at the test);
 * drawn's test then needs no do { } while (0) to take $s0. */
// The skid marks' sprite, vrm.h's VrmTexture read as words (as the original
// loads it): uv0 and clut, uv1 and tpage, uv2, uv3
struct SkidSprite {
  u32 m_uv0;
  u32 m_tpage;
  u16 m_uv2;
  u16 m_uv3;
};
// The pool and the count of quads SkidMarks::DrawSeen leaves after it
struct SkidMarksDrawn {
  SkidMarks m;
  int m_drawn; // 0x12CC
};

/* The marks seen drawn, newest first, each node a quad from the previous
 * node's two ends to its own (a gouraud one fading to black for the last),
 * 200 quads at most. */

void SkidMarks::DrawSeen(u8 *marksSeen) {
  register u8 *seen asm("$5") =
      marksSeen; // pinned: kept in $a1, as the original
  Camera *cam = gCamera;
  CameraLens *lens;
  int lensDepth;
  int cx;
  int cy;
  int cz;
  int otLength;
  u_long *ot;
  u32 uv0;
  u32 uv2;
  u32 uv3;
  SkidMark *marksEnd;
  u8 *seenEnd;
  SkidMark *mark;
  u32 tpage;
  u32 colour;
  u_long *packet; // $a2, as the original, once advanced before the count's test
                  // (D53)
  int drawn;
  int i;
  SkidSprite *sprite;
  // A workaround (D53): the first test's -32000 in a variable that gets no
  // register, so reload loads it into the spill register $s6 at the test, as
  // the original (likely a constant there that loop.c hoisted and global alloc
  // left without a register)
  int firstNone = SKID_NONE;

  cx = cam->m_pos.vx;
  cy = cam->m_pos.vy;
  cz = cam->m_pos.vz;
  cx >>= 5;
  cy >>= 5;
  cz >>= 5;
  GTE_SET_ROT_VA_SPLIT(&cam->m_view);
  GTE_SET_TRANS_0_SPLIT();
  // A workaround (docs/decomp.md, "Loop-note workarounds"): the lens's load in
  // a do-while (0), as Particles::DrawStreaks'
  do {
    lens = cam->m_lens;
  } while (0);
  lensDepth = lens->m_otLength << 16;
  {
    int curFarHalf = lens->m_curFar << 11;
    GTE_SET_ZSF(lensDepth / ((lens->m_curFar << 12) + curFarHalf),
                lensDepth / (lens->m_curFar << 13));
  }
  // the marks' grey, as the flat quad's code and colour and the gouraud one's
  // far end
  colour =
      (GPU_POLY_FT4 | GPU_SEMI_TRANS) << GPU_CODE_SHIFT | RGB(0x20, 0x20, 0x20);
  sprite = (SkidSprite *)Vrm::s_table[46];
  mark = &m_marks[SKID_MARKS_MARK_COUNT];
  ot = gOt;
  seen += SKID_MARKS_MARK_COUNT;
  seenEnd = seen;
  marksEnd = mark;
  ot -= 50;
  otLength = gOtBuffer->m_len;
  uv0 = sprite->m_uv0;
  drawn = 0;
  uv2 = sprite->m_uv2;
  i = SKID_MARKS_MARK_COUNT;
  uv3 = sprite->m_uv3;
  packet = (u_long *)gPacketNext;
  tpage = sprite->m_tpage | SKID_MARKS_SUBTRACT;
again:
  for (; i != 0; i--) {
    seen--;
    mark--;
    int next;

    if (*(s8 *)seen != 0 && (next = mark->m_first) != firstNone) {
      // pinned (D53): size, the node loop's -32000 and the gouraud quad's
      // colour in the original's $t0, $s5 and $s7 (free, size takes $t5 after
      // next, x, y and z, and the two constants rank below the z field's
      // pointer, which then keeps $s5 where the original's is spilled from $s6)
      register int size asm("$8") = 0;
      register int none asm("$21") = SKID_NONE;
      // the last quad's code and its near end's colour: black
      register u32 fadeCode asm("$23") = (GPU_POLY_GT4 | GPU_SEMI_TRANS)
                                         << GPU_CODE_SHIFT;
      // A workaround (D53): the two codes in variables that get no register, so
      // they are loaded into the spill register $s6 at their stores, as the
      // original
      u32 gouraudTag = 12 << GPU_TAG_LEN_SHIFT; // a POLY_GT4's 12 words
      u32 flatTag = 9 << GPU_TAG_LEN_SHIFT;     // a POLY_FT4's 9
      int x = mark->m_base.x;
      int y = mark->m_base.y;
      int z = mark->m_base.z;
      SkidNode *node;
      register u32 xy0 asm(
          "$15"); // pinned (D53): the original's $t7 (free, $t8)
      u32 xy1;
      // The node's x and y steps, set at the first node and in the loop (D64):
      // set twice, sched1 doesn't raise their loads, so the three loads keep
      // the source's order (m_06, the pinned z1's m_16, m_0E), as the original
      int dx;
      int dy;
      // x's low half, set at the first node and in the loop (D69): one global
      // pseudo, which global alloc puts in $v1 once dy (kept live past it
      // below) has taken $v0
      u32 xLow;
      // pinned (D50): the original's $t1 (z1, also the m_16 loads' register)
      register int z1 asm("$9");
      u32 screen0;
      u32 screen1;

      // Shifted in place, then the node's address (D50: the original's order)
      x <<= 7;
      x -= cx;
      y <<= 7;
      y -= cy;
      z <<= 7;
      z -= cz;
      node = &m_nodes[next];
      dx = node->m_x;
      x += dx;
      z1 = node->m_z; // loaded into z1, as the original's $t1
      dy = node->m_y;
      y += dy;
      z += z1;
      {
        // A workaround (D64): x's low half kept live past the or (an empty asm,
        // no code), so it doesn't take the pinned xy0's $t7 (dying in the or
        // that sets it); the same for x1 and its andi. And (D69, the loop) dy
        // kept live past the andi, so the two conflict and xLow takes $v1 while
        // dy keeps $v0, as the original (its add comes after the andi there);
        // the two reads in the loop also weigh dy above xLow in global alloc
        xLow = x & 0xFFFF;
        xy0 = xLow | (y << 16);
        KEEP_LIVE(xLow);
      }
      {
        int x1 = (s8)node->m_dirX;
        x1 += x;
        z1 = (s8)node->m_dirZ + z;
        xy1 = (x1 & 0xFFFF) | (y << 16);
        KEEP_LIVE(x1);
      }
      // A workaround (D57): each constant's register set a second time (an
      // empty asm), so sched1 doesn't raise its set (a hard register set once
      // in the function is a birth) to the end of the block; unraised, the two
      // sets go first after size = 0, as the original
      OPAQUE(none);
      OPAQUE(fadeCode);
      do {
        GTE_MTC2(xy0, 0);
        GTE_MTC2(z, 1);
        GTE_MTC2(xy1, 2);
        GTE_MTC2(z1, 3);
        GTE_MTC2(xy1, 4);
        GTE_MTC2(z1, 5);
        next = node->m_next;
        GTE_RTPT_1();
        node += next;
        if (next != none) {
          // The first node's sums again (D64)
          dx = node->m_x;
          x += dx;
          z1 = node->m_z;
          dy = node->m_y;
          y += dy;
          z += z1;
          {
            xLow = x & 0xFFFF;
            KEEP_LIVE(dy);
            xy0 = xLow | (y << 16);
          }
          {
            int x1 = (s8)node->m_dirX;
            x1 += x;
            z1 = (s8)node->m_dirZ + z;
            xy1 = (x1 & 0xFFFF) | (y << 16);
            KEEP_LIVE(x1);
          }
        }
        {
          int flag;

          GTE_CFC2(flag, 31);
          if (flag) {
            size = 0;
            continue;
          }
        }
        if (size) {
          int otLimit;
          int otZ;

          gte_avsz3_b();
          otLimit = otLength - 5;
          // Each arm's stores in the original's order (D62; D57's search had
          // found the node sums' order above): the spill register's reloads
          // follow it
          if (next == none) {
            packet[1] = fadeCode;
            packet[4] = fadeCode;
            packet[7] = colour;
            packet[10] = colour;
            packet[0] = gouraudTag;
            packet[3] = uv0;
            packet[6] = tpage;
            packet[9] = uv2;
            packet[12] = uv3;
            GTE_SWC2(12, 8, packet);
            GTE_SWC2(13, 20, packet);
            size = 0x34; // a POLY_GT4's bytes
            packet[8] = screen0;
            packet[11] = screen1;
          } else {
            packet[0] = flatTag;
            packet[1] = colour;
            packet[3] = uv0;
            packet[5] = tpage;
            packet[7] = uv2;
            packet[9] = uv3;
            GTE_SWC2(12, 8, packet);
            GTE_SWC2(13, 16, packet);
            size = 0x28; // a POLY_FT4's
            packet[6] = screen0;
            packet[8] = screen1;
          }
          GTE_MFC2(otZ, 7);
          if (otZ >= otLimit) {
            otZ = otLength - 6;
          }
          ADD_PRIM(ot + otZ, packet);
          // Advanced before the test (D53): the original's add is in the test's
          // delay slot, so gPacketNext is past the last quad
          packet = (u_long *)((u8 *)packet + size);
          if (++drawn > SKID_MARKS_MAX_QUADS) {
            goto done;
          }
        }
        // Before the moves (D57): reorg then takes it into the size test's
        // delay slot
        size = 1;
        GTE_MFC2(screen0, 12);
        GTE_MFC2(screen1, 13);
      } while (next != none);
    }
  }
  if (mark == m_marks && m_nextMark != 0) {
    i = SKID_MARKS_MARK_COUNT - m_nextMark;
    mark = marksEnd;
    seen = seenEnd;
    goto again;
  }
done:
  ((SkidMarksDrawn *)this)->m_drawn = drawn;
  gPacketNext = (u8 *)packet;
}

/* The old chunk_07c */

/* particle.h's: the end of the particles' and skid marks' file (from chunk_06's
 * Particles::Reset), its uninitialized globals (docs/data_map.md, ".bss"). The
 * file is built with -fconserve-space (the Makefile), so each is a common
 * symbol, the random table built by GCC's static initializer under its sentry
 * (__sngRandomFractions): in .sbss the sentry and the table (on 8). gParticles
 * is the race places' (raceplaces.cpp): this file's static initializer builds
 * no particles. */
RandomFractions gRandomFractions;

// The bodies of the inlines called above: their copies end the file
#include "langimg/vecmath_late.h"
