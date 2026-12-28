/* libspu S_IT.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_it.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#include "libspu_i.h"

#if VERSION >= 36
void _spu_setInTransfer(s32 arg0) {
    if (arg0 == 1) {
        _spu_inTransfer = 0;
    } else {
        _spu_inTransfer = 1;
    }
}

s32 _spu_getInTransfer(void) {
    if (_spu_inTransfer == 1) {
        return 0;
    } else {
        return 1;
    }
}

#else

void _spu_setInTransfer(s32 arg0) {
    if (arg0 == 1) {
        _spu_inTransfer = 0;
        return;
    }
    _spu_inTransfer = 1;
}

s32 _spu_getInTransfer(void) {
    return _spu_inTransfer == 0;
}
#endif
