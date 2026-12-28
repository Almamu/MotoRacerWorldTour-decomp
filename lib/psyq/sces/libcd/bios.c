/* libcd BIOS.OBJ (lib/psyq/src/libcd/bios.c), as the boot executable has
 * it: 4.4's without CD_initintr and CD_vol. */

#define VERSION 44
#define BIOS_NO_INITINTR
#define BIOS_NO_CDVOL

#include "../../src/libcd/bios.c"
