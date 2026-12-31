#include "common.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/strutil.h"

/* Loading::SetStartPhase, a file of its own (-G8 between two -G0 files), and
 * MemFill (docs/source_files.md; docs/matching/issue-73-langimg-chunk72.md) */

void Loading::SetStartPhase(int phase) { s_startPhase = phase; }

/* count bytes at dst set to value, by words from 7 bytes on (up to 3 bytes
 * to reach a word boundary, then at least one word). */
void MemFill(void *dst, u32 value, int count) {
  u8 *dest = (u8 *)dst;
  int left;

  if (count >= 7) {
    value |= value << 8;
    value |= value << 16;
    left = sizeof(u32) - ((u32)dest & (sizeof(u32) - 1));
    count -= left;
    while (left) {
      *dest++ = value;
      left--;
    }
    left = count >> 2;
    count &= sizeof(u32) - 1;
    while (left) {
      *(u32 *)dest = value;
      dest += sizeof(u32);
      left--;
    }
  }
  while (count) {
    *dest++ = value;
    count--;
  }
}
