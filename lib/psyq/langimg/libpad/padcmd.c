/* libpad PADCMD (lib/psyq/src/libpad/padcmd.c) as the game has it: 4.3's,
 * without _padSetCmd, with the release's padding. */

#define VERSION 43
#define PADCMD_NO_SETCMD
#define PADCMD_TEXT_PAD 12

#include "../../src/libpad/padcmd.c"
