/* libpad PADCMD from _padSetAct to the blocks' send function (padcmd.h). */

#include "padcmd.h"
#define PADCMD_PARTS (PADCMD_A | PADCMD_B | PADCMD_C)

#include "../../src/libpad/padcmd.c"

/* The module's .bss word, which the function still in asm uses. */
__asm__(".globl D_800DE440\nD_800DE440 = padBlockPtr\n");
