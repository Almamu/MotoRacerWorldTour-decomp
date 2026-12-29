/* libsnd VM_F.OBJ (lib/psyq/src/libsnd/vm_f.c), as the boot executable has it.
 */

#define VERSION 44

#include "../../src/libsnd/vm_f.c"

/* Commons nothing names: the boot executable has 4 bytes after VM_F's commons
 * (sdkpad.h). */
#include "sdkpad.h"
SDK_XBSS_GAP(4);
