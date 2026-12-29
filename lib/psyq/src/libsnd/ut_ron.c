/* libsnd UT_RON.OBJ. The build sets VERSION, the release (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/ut_ron.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libsnd_i.h"

void SsUtReverbOn(void) {
    SpuSetReverb(1);
}
