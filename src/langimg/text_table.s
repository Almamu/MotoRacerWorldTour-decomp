/* The 8 words at the start of the game's .text: chunk_52's exception
 * regions, the .gcc_except_table of __7Display (chunk_52 is built with
 * -fexceptions; docs/matching_techniques.md), which the build removes from
 * chunk_52's object (ld's own script would put it between .rodata and
 * .data). Each region: its start, its end and its handler, then -1, -1.
 * Written relative to __7Display, so they move with it (docs/decomp.md,
 * "Shifting"). */

.include "macro.inc"

.section .text, "ax"

dlabel __text_table
    .word __7Display + 0x14, __7Display + 0x28, __7Display + 0x38
    .word __7Display + 0x38, __7Display + 0x4C, __7Display + 0x4C
    .word -1, -1
enddlabel __text_table

/* The program's code starts after them, for psylink, which had them apart:
 * libsn SNMAIN's table of the sections starts .text here (the Makefile's
 * PSYQ_LDSYMS). */
.globl __psyq_text_start
__psyq_text_start:
