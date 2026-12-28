/* libspu S_M.OBJ (the allocator's state, data only). The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_m.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libspu_i.h"
s32 _spu_AllocBlockNum = 0;
s32 _spu_AllocLastNum = 0;
s8 *_spu_memList = NULL;
extern void _spu_gcSPU(void);
