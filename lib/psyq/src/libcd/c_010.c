/* libcd C_010.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/cd/c_010.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: what -Wall asks for (casts, declarations). */

#include "../types.h"
#include "c_002.h"

static s32 HADR0 __attribute__((unused)) = 0x1F801800;
static s32 HADR1 __attribute__((unused)) = 0x1F801801;
static s32 HADR2 __attribute__((unused)) = 0x1F801802;
static s32 HADR3 __attribute__((unused)) = 0x1F801803;

void StSetMask(unsigned long mask, unsigned long start, unsigned long end) {
    StSTART_FLAG = mask;
    StStartFrame = start;
    StEndFrame = end;
}
