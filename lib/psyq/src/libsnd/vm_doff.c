/* libsnd VM_DOFF.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/vm_doff.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none but this comment. */

#if VERSION >= 36
#include "libsnd_i.h"

void _SsVmDamperOff(void) {
    _svm_damper = 0;
}
#else
#include "libsnd_i.h"

void SpuVmDamperOff(void) {
    _svm_damper = 0;
}
#endif
