/* libapi PAD.OBJ (lib/psyq/src/libapi/pad.c), 4.3's: of its code only
 * ReadInitPadFlag (libcard's InitCARD calls it), all of its data. Its
 * .data is padded to 16 bytes as in the release's object. */

#define VERSION 43
#define PAD_LINKED_ONLY

#include "../../src/libapi/pad.c"
#include "sdkpad.h"

SDK_PAD(".data", 4);
