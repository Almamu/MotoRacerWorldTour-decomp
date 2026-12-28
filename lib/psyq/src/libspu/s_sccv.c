/* libspu S_SCCV.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_sccv.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libspu_i.h"
int SpuCommonError;
void SpuSetCommonCDVolume(s16 cd_left, s16 cd_right) {
    _spu_RXX->rxx.cd_vol.left = cd_left;
    _spu_RXX->rxx.cd_vol.right = cd_right;
}
