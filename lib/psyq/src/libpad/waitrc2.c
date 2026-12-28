/* libpad WAITRC2: a wait timed with root counter 2 (setRC2wait starts it,
 * chkRC2wait says whether it's over). Its two words are commons of libpad's
 * (_waitTime, _startTime) the executable allocates elsewhere: the module that
 * includes this names them (WAITRC2_WAIT, WAITRC2_START).
 *
 * psy-q-decomp has no libpad: written here from 4.3's WAITRC2.OBJ (4.4's is the
 * same), in its style. */

#include "psyq.h"

#define RC2_COUNT ((volatile u_short *)0x1F801120)
#define RC2_MODE ((volatile u_short *)0x1F801124)
#define RC2_TARGET ((volatile u_short *)0x1F801128)

extern u_long WAITRC2_WAIT;
extern u_long WAITRC2_START;

void setRC2wait(u_long n) {
    u_long now = *RC2_COUNT;

    WAITRC2_WAIT = n;
    WAITRC2_START = now;
}

int chkRC2wait(void) {
    u_long now = *RC2_COUNT;

    if (now < WAITRC2_START) {
        if (*RC2_TARGET != 0) {
            now += *RC2_TARGET;
        } else {
            now += 0x10000;
        }
    }
    if (*RC2_MODE & 0x200) {
        return (now - WAITRC2_START) >= WAITRC2_WAIT;
    }
    return ((now - WAITRC2_START) >> 3) >= WAITRC2_WAIT;
}
