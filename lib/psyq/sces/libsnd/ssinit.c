/* libsnd SSINIT.OBJ (lib/psyq/src/libsnd/ssinit.c), as the boot executable has
 * it. */

#define VERSION 44

#include "../../src/libsnd/ssinit.c"

/* Commons nothing names: the boot executable has 12 bytes after SSINIT's
 * commons (sdkpad.h). */
#include "sdkpad.h"
SDK_XBSS_GAP(12);
