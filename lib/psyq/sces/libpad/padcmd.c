/* libpad PADCMD (lib/psyq/src/libpad/padcmd.c), 4.4's, without _padSetCmd,
 * with the release's padding and the boot executable's .bss word. */

#define VERSION 44
#define PADCMD_NO_SETCMD
#define PADCMD_PTR D_801CE7A0
#define PADCMD_TEXT_PAD 4

#include "../../src/libpad/padcmd.c"
