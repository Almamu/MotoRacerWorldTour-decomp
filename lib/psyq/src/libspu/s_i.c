/* libspu S_I.OBJ: SpuInit.
 *
 * Adapted from psy-q-decomp's src/spu/s_i.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but the header. */

#include "libspu_i.h"

extern void _SpuInit(s32 mode);

void SpuInit(void) {
    _SpuInit(0);
}
