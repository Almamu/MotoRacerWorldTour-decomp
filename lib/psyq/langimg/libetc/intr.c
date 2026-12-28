/* libetc INTR.OBJ (lib/psyq/src/libetc/intr.c), 4.3's, with the game's
 * names. Its .text isn't padded (the release's object ends with memclr's
 * last word, and the executables lack three of its functions); its .data
 * and .rodata are, to 16 bytes. */

#define VERSION 43
#define StopCallback func_800AADA4
#define CheckCallback func_800AADD4
#define startIntr func_800AADFC
#define trapIntr func_800AAED4
#define setIntr func_800AB0A4
#define stopIntr func_800AB1EC
#define restartIntr func_800AB28C
#define memclr func_800AB304

#include "../../src/libetc/intr.c"
#include "sdkpad.h"

SDK_PAD(".data", 12);
SDK_PAD(".rodata", 7);
