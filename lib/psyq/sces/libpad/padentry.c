/* libpad PADENTRY (lib/psyq/src/libpad/padentry.c), with the boot executable's
 * names: 4.3's, without PadGetState (4.7's PDENT2 before it, pdent2.c). */

#define PADENTRY_PORT _padFuncPort2Info
#define PADENTRY_SETACT _padSetAct
#define PADENTRY_NO_GETSTATE

#include "../../src/libpad/padentry.c"
