/* libcd BIOS.OBJ (lib/psyq/src/libcd/bios.c), as the game has it: 4.3's
 * without CD_initintr, its own version stamp. */

#define VERSION 43
#define BIOS_LIBINFO 0x50, 0x73, 0x04, 0x26, 0xF4, 0x2D, 0x43, 0x10
#define BIOS_NO_INITINTR
#define CheckCallback func_800AADD4 /* libetc INTR's (lib/psyq/langimg/libetc/intr.c) */

#include "../../src/libcd/bios.c"
