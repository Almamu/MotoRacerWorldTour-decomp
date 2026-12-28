/* libetc VMODE: SetVideoMode, GetVideoMode.
 *
 * Adapted from psy-q-decomp's src/etc/vmode.c
 * (https://github.com/sozud/psy-q-decomp), which is Copyright (c) 2024 the
 * psy-q-decomp contributors, MIT licence (lib/psyq/LICENSES/psy-q-decomp.txt).
 * Changes: the headers here. */

#include "types.h"

static long _etc_vmode = 0;

long SetVideoMode(long mode) {
    long prev;

    prev = _etc_vmode;
    _etc_vmode = mode;
    return prev;
}

long GetVideoMode(void) {
    return _etc_vmode;
}
