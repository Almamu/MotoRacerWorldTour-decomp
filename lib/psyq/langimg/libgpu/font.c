/* libgpu FONT.OBJ (4.3; lib/psyq/src/libgpu/font.c), with the game's names. */

#define FONT_STREAMS D_800BE660
#define FONT_COUNT D_800BE7E0
#define FONT_DUMP_ID D_800BE7E4
#define FONT_TEXT D_800D8588

#include "../../src/libgpu/font.c"

/* libcd ISO9660's CdSearchFile, asm still, compares with the end of its
 * module's buffer, which is where this module's .bss starts (FONT_TEXT). */
__asm__(".globl D_800D8588");
