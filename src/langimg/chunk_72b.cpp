#include "common.h"

/* chunk_72's func_800A2380, built with -fno-cse-follow-jumps
 * -fno-cse-skip-blocks (docs/matching/issue-73-langimg-chunk72.md). */

extern "C" {
int func_800A5DA4(const char *fmt, ...);
// A range of characters with glyphs: its first glyph, its first character
struct Range72 {
    u16 m_glyph;
    u16 m_char;
};
extern Range72 D_800BC8BC[];
extern u16 D_800BC8C8[]; // the punctuation's glyphs
int func_800A2380(int ch);
}

/* A character's glyph. */
int func_800A2380(int ch) {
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
        func_800A5DA4("bad ASCII code 0x%x\n", ch);
        return 0;
    }
    if (punct != 0) {
        // The cast keeps punct + 0x1F one add (without it, ch - 0x1F - punct).
        r = D_800BC8C8[ch - (short)(punct + 0x1F)];
    } else {
        r = D_800BC8BC[range].m_glyph + ch - D_800BC8BC[range].m_char;
    }
    return r;
}
