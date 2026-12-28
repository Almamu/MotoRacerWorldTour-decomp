/* libetc INTR.OBJ (lib/psyq/src/libetc/intr.c), 4.4's, with the boot
 * executable's names. Its .text isn't padded (the release's object ends
 * with memclr's last word, and the executables lack three of its
 * functions); its .data and .rodata are, to 16 bytes. */

#define VERSION 44
#define StopCallback func_8013B35C
#define CheckCallback func_8013B38C
#define startIntr func_8013B3B4
#define trapIntr func_8013B48C
#define setIntr func_8013B65C
#define stopIntr func_8013B7A4
#define restartIntr func_8013B844
#define memclr func_8013B8BC

#include "../../src/libetc/intr.c"
#include "sdkpad.h"

SDK_PAD(".data", 12);
SDK_PAD(".rodata", 7);
