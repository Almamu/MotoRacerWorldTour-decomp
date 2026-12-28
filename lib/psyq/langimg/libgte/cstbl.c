/* libgte CSTBL.OBJ (lib/psyq/src/libgte/cstbl.c), with the game's name for
 * the table. */

#define rcossin_tbl gSinCosTable

#include "../../src/libgte/cstbl.c"

/* The game's code reads the cosines by a label of their own (chunk_42). */
__asm__("\t.globl\tD_800BF3A2\n\tD_800BF3A2 = gSinCosTable + 2");
