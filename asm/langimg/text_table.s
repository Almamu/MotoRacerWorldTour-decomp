/* The 8 words at the start of the game's .text (hand-written, splat's hasm:
 * it doesn't overwrite this file). They're chunk_51's exception regions, the
 * .gcc_except_table of DisplayInit (chunk_51 is built with -fexceptions; docs/matching_techniques.md):
 * a region's start, end and handler, then -1, -1. Written relative to
 * DisplayInit so they move with it (docs/decomp.md, "Shifting"). */

.include "macro.inc"

.section .text, "ax"

dlabel __text_table
    .word DisplayInit + 0x14, DisplayInit + 0x28, DisplayInit + 0x38
    .word DisplayInit + 0x38, DisplayInit + 0x4C, DisplayInit + 0x4C
    .word -1, -1
enddlabel __text_table
