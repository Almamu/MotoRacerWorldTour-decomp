/* libspu S_SRMD.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_srmd.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libspu_i.h"
void SpuSetReverbModeDepth(s16 depth_left, s16 depth_right) {
    _spu_RXX->rxx.rev_vol.left = depth_left;
    _spu_RXX->rxx.rev_vol.right = depth_right;
    _spu_rev_attr.depth.left = depth_left;
    _spu_rev_attr.depth.right = depth_right;
}
