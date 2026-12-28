/* libcd C_008.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/cd/c_008.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: what -Wall asks for (casts, declarations). */

#include "../types.h"
#include "c_002.h"
#include "match.h"

static s32 HADR0 __attribute__((unused)) = 0x1F801800;
static s32 HADR1 __attribute__((unused)) = 0x1F801801;
static s32 HADR2 __attribute__((unused)) = 0x1F801802;
static s32 HADR3 __attribute__((unused)) = 0x1F801803;

int init_ring_status(s32 arg0, u32 arg1) {
    s32 i;

    for (i = 0; (u32)i < arg1; i++) {
#if VERSION >= 37
        *(s32 *)((u8 *)StRingAddr + ((i + arg0) << 5)) = 0;
#else
        *(s32 *)(StRingAddr + ((i + arg0) * 32)) = 0;
#endif
    }
    RETURN_V0(); /* the original sets no result */
}
