/* libspu S_GVEX.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_gvex.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libspu_i.h"
void SpuGetVoiceEnvelope(s32 vNum, s16 *envx) {
    *envx = _spu_RXX->raw[vNum * 8 + 6];
}
