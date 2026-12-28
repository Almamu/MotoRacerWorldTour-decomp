/* The 8 words at the start of the game's .text: chunk_52's exception
 * regions, the .gcc_except_table of DisplayInit (chunk_52 is built with
 * -fexceptions; docs/matching_techniques.md), which the build removes from
 * chunk_52's object (ld's own script would put it between .rodata and
 * .data). Each region: its start, its end and its handler, then -1, -1.
 * Written relative to DisplayInit, so they move with it (docs/decomp.md,
 * "Shifting"). */

.include "macro.inc"

.section .text, "ax"

dlabel __text_table
    .word DisplayInit + 0x14, DisplayInit + 0x28, DisplayInit + 0x38
    .word DisplayInit + 0x38, DisplayInit + 0x4C, DisplayInit + 0x4C
    .word -1, -1
enddlabel __text_table
