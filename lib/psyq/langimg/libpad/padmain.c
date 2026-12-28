/* libpad PADMAIN (lib/psyq/src/libpad/padmain.c) as the game has it: 4.3's,
 * without PadEnableCom and _padChkVsync, its _padStartCom and _padStopCom
 * under the names the developers' code calls them by. */

#define VERSION 43
#define PADMAIN_LINKED_ONLY
#define PADMAIN_START_COM PadStartCom
#define PADMAIN_STOP_COM PadStopCom

#include "../../src/libpad/padmain.c"
