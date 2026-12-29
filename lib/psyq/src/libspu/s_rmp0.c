/* libspu S_RMP0.OBJ: the reverb presets' start addresses (data only).
 *
 * Adapted from psy-q-decomp's src/spu/s_rmp.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: S_RMP0's and S_RMP2's data
 * in files of their own, as Sony's objects are (S_RMP1's is unused here). */

#include "libspu_i.h"

s32 _spu_rev_startaddr[0xA] = {
    0xFFFE, 0xFB28, 0xFC18, 0xF6F8, 0xF204, 0xEA44, 0xE128, 0xCFF8, 0xCFF8, 0xF880,
};
