/* libsnd SSSMV.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/sssmv.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libsnd_i.h"

void SsSetMVol(short voll, short volr) {
    SpuCommonAttr attr;

    attr.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
    attr.mvol.left = voll * 129;
    attr.mvol.right = volr * 129;
    SpuSetCommonAttr(&attr);
}
