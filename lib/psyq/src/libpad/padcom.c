/* libpad PADENTRY's PadStartCom and PadStopCom: the calls into PADMAIN's
 * _padStartCom and _padStopCom, as 4.3's and 4.4's PADENTRY.OBJ have them
 * (after PadChkVsync, before PadChkMtap; the executables have neither). An
 * object of its own, after the pad layer: the game's PADENTRY follows it
 * from PadGetState on (padentry.c), the boot executable's 4.7 PDENT2 first
 * (pdent2.c). Sony's GNU toolchain, as the rest of libpad. */

#include <libpad.h>

void _padStartCom(void);
void _padStopCom(void);

void PadStartCom(void) { _padStartCom(); }

void PadStopCom(void) { _padStopCom(); }
