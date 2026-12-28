/* libsnd SSINIT_C.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/ssinit_c.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libsnd_i.h"

void SsInit(void) {
    ResetCallback();
    SpuInit();
#if VERSION >= 43
    SpuClearReverbWorkArea(7);
#endif
    _SsInit();
}
