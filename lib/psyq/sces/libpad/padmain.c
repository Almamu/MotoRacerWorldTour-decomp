/* libpad PADMAIN (lib/psyq/src/libpad/padmain.c) as the boot executable has
 * it: 4.4's, without PadEnableCom and _padChkVsync, its _padStartCom and
 * _padStopCom under the names the developers' code calls them by, with the
 * release's padding. */

#define VERSION 44
#define PADMAIN_LINKED_ONLY
#define PADMAIN_START_COM PadStartCom
#define PADMAIN_STOP_COM PadStopCom
#define PADMAIN_TEXT_PAD 12

#include "../../src/libpad/padmain.c"
