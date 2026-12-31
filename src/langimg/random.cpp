#include "common.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"

/* The random numbers (Random): the slots' seeds and the next number of
 * each; GCC 2.91.66, -G1024, split addresses, -fmove-all-movables
 * -fwritable-strings, after the quaternions' file (quaternion.cpp); the seeds
 * themselves are vecmath.cpp's data (docs/source_files.md,
 * docs/matching/issue-68-langimg-chunk67.md). */

extern int gRandSeeds[]; // the random numbers' seeds, by slot

int Random::TimeSeed() { return gTimer.m_now.m_t + 0x12345678; }

// The slot's address in a variable, as Random::Next's: gRandSeeds[slot] = seed
// shifts after the address load
void Random::Seed(int slot, int seed) {
  int *slotSeed = &gRandSeeds[slot];
  *slotSeed = seed;
}

/* The slot's next random number (Park and Miller's, by Schrage's method), 0 to
 * RANDOM_NUMBER_MAX. The 0x7FFF and 15 split the high product at bit 31 (the
 * modulus is 2^31 - 1), and adding 0x80000001 takes the modulus off. */
int Random::Next(int slot) {
  int *slotSeed = &gRandSeeds[slot];
  int seed = *slotSeed;
  int highProduct;
  int lowProduct;
  int next;

  if (!seed) {
    seed = *slotSeed = (slot << 16) + slot;
  }
  highProduct = (seed >> 16) * RANDOM_MULTIPLIER;
  lowProduct = (seed & 0xFFFF) * RANDOM_MULTIPLIER;
  next = lowProduct + ((highProduct & 0x7FFF) << 16) + (highProduct >> 15);
  *slotSeed = next;
  if (next < 0) {
    next += 0x80000001;
  }
  *slotSeed = next;
  if (next > RANDOM_NUMBER_MAX) {
    next &= RANDOM_NUMBER_MAX;
  }
  return next;
}
