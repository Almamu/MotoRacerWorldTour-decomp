/* libsnd SSSATTR.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/sssattr.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libsnd_i.h"

void SsSetSerialAttr(char s_num, char attr, char mode) {
    SpuCommonAttr param;

    if (s_num == 0 && attr == 0) {
        param.mask = SPU_COMMON_CDMIX;
        param.cd.mix = mode;
    }
    if (s_num == 0 && attr == 1) {
        param.mask = SPU_COMMON_CDREV;
        param.cd.reverb = mode;
    }
    if (s_num == 1 && attr == 0) {
        param.mask = SPU_COMMON_EXTMIX;
        param.ext.mix = mode;
    }
    if (s_num == 1 && attr == 1) {
        param.mask = SPU_COMMON_EXTREV;
        param.ext.reverb = mode;
    }
    SpuSetCommonAttr(&param);
}
