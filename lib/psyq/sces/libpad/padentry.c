/* libpad PADENTRY (lib/psyq/src/libpad/padentry.c), with the boot executable's
 * names: 4.3's, without PadGetState (4.7's PDENT2 before it, pdent2.c). */

#define PADENTRY_PORT D_801BFE70
#define PADENTRY_SETACT func_80140D88
#define PADENTRY_NO_GETSTATE
#define PADENTRY_TEXT_PAD 12

#include "../../src/libpad/padentry.c"
