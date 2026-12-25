#include "common.h"
#include "langimg/memcard.h"

/* chunk_72's CharToSjis, built with -fno-cse-follow-jumps
 * -fno-cse-skip-blocks (docs/matching/issue-73-langimg-chunk72.md). */

extern "C" {
int printf(const char *fmt, ...);
}

/* A character's glyph. */
int CharToSjis(int ch) {
    int range = 0;
    int punct = 0;
    int r;

    ch &= 0xFF;
    if ((u32)(ch - 0x20) < 16) {
        punct = 1;
    } else if ((u32)(ch - 0x30) < 10) {
        range = 0;
    } else if ((u32)(ch - 0x3A) < 7) {
        punct = 0xB;
    } else if ((u32)(ch - 0x41) < 26) {
        range = 1;
    } else if ((u32)(ch - 0x5B) < 6) {
        punct = 0x25;
    } else if ((u32)(ch - 0x61) < 26) {
        range = 2;
    } else if ((u32)(ch - 0x7B) < 4) {
        punct = 0x3F;
    } else {
        printf("bad ASCII code 0x%x\n", ch);
        return 0;
    }
    if (punct != 0) {
        // The cast keeps punct + 0x1F one add (without it, ch - 0x1F - punct).
        r = gSjisPunct[ch - (short)(punct + 0x1F)];
    } else {
        r = gSjisRanges[range].m_glyph + ch - gSjisRanges[range].m_char;
    }
    return r;
}
