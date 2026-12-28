/* libspu ZEROBUF.OBJ (_spu_zerobuf, data only). The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/gnu/zerobuf.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: libspu_i.h by its path here. */

#include "libspu_i.h"

s8 _spu_zerobuf[1024] = {0};
