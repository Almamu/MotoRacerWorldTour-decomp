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

// The slot's address in a variable, as Random::Next's: gRandSeeds[i] = v shifts
// after the address load
void Random::Seed(int i, int v) {
  int *p = &gRandSeeds[i];
  *p = v;
}

/* Slot i's next random number (Park and Miller's, by Schrage's method), 0 to
 * 0x7FFF. */
int Random::Next(int i) {
  int *p = &gRandSeeds[i];
  int s = *p;
  int hi;
  int lo;
  int r;

  if (!s) {
    s = *p = (i << 16) + i;
  }
  hi = (s >> 16) * 16807;
  lo = (s & 0xFFFF) * 16807;
  r = lo + ((hi & 0x7FFF) << 16) + (hi >> 15);
  *p = r;
  if (r < 0) {
    r += 0x80000001;
  }
  *p = r;
  if (r > 0x7FFF) {
    r &= 0x7FFF;
  }
  return r;
}
