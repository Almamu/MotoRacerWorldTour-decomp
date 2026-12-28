/* libpad WAITRC2: a wait timed with root counter 2 (setRC2wait starts it,
 * chkRC2wait says whether it's over). Its two words are PsyQ's commons
 * (_waitTime, _startTime: PADMAIN uses them too), which psylink allocated
 * apart from the object: the executables have them right after libpad's
 * .bss, the first of the libraries' commons (SDK_XBSS), _startTime first.
 *
 * psy-q-decomp has no libpad: written here from 4.3's WAITRC2.OBJ (4.4's is the
 * same), in its style. */

#include "psyq.h"
#include "sdkpad.h"

#define RC2_COUNT ((volatile u_short *)0x1F801120)
#define RC2_MODE ((volatile u_short *)0x1F801124)
#define RC2_TARGET ((volatile u_short *)0x1F801128)

extern u_long _waitTime;
extern u_long _startTime;
SDK_XBSS(_startTime, 4);
SDK_XBSS(_waitTime, 4);

void setRC2wait(u_long n) {
    u_long now = *RC2_COUNT;

    _waitTime = n;
    _startTime = now;
}

int chkRC2wait(void) {
    u_long now = *RC2_COUNT;

    if (now < _startTime) {
        if (*RC2_TARGET != 0) {
            now += *RC2_TARGET;
        } else {
            now += 0x10000;
        }
    }
    if (*RC2_MODE & 0x200) {
        return (now - _startTime) >= _waitTime;
    }
    return ((now - _startTime) >> 3) >= _waitTime;
}
