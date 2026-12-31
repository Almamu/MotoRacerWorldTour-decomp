#include "common.h"
#include "langimg/memcard.h"
#include <stdio.h>

/* chunk_72's Card::CharToSjis, built with -fno-cse-follow-jumps
 * -fno-cse-skip-blocks (docs/matching/issue-73-langimg-chunk72.md). */

/* A character's glyph. */
int Card::CharToSjis(int character) {
  int range = SJIS_DIGITS;
  // the character's index in s_sjisPunct is character - (punct + 0x1F): each
  // run's first character, less 0x1F and the punctuation before it
  int punct = 0;
  int glyph;

  character &= 0xFF;
  if ((u32)(character - ' ') < '/' - ' ' + 1) {
    punct = 1;
  } else if ((u32)(character - '0') < 10) {
    range = SJIS_DIGITS;
  } else if ((u32)(character - ':') < '@' - ':' + 1) {
    punct = 0xB;
  } else if ((u32)(character - 'A') < 26) {
    range = SJIS_UPPER;
  } else if ((u32)(character - '[') < '`' - '[' + 1) {
    punct = 0x25;
  } else if ((u32)(character - 'a') < 26) {
    range = SJIS_LOWER;
  } else if ((u32)(character - '{') < '~' - '{' + 1) {
    punct = 0x3F;
  } else {
    printf("bad ASCII code 0x%x\n", character);
    return 0;
  }
  if (punct != 0) {
    // The cast keeps punct + 0x1F one add (without it, character - 0x1F -
    // punct).
    glyph = s_sjisPunct[character - (short)(punct + 0x1F)];
  } else {
    glyph =
        s_sjisRanges[range].m_glyph + character - s_sjisRanges[range].m_char;
  }
  return glyph;
}
