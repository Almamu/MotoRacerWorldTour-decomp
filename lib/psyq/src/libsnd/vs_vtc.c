/* libsnd VS_VTC.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/vs_vtc.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libsnd_i.h"

s16 SsVabTransCompleted(s16 immediateFlag) {
    return SpuIsTransferCompleted(immediateFlag);
}
