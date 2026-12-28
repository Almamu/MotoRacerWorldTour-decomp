/* libsnd VS_VAB.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/snd/vs_vab.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: 4.4's SsVabClose (VERSION
 * 44), written here from the boot executable's. */

#include "libsnd_i.h"

#if VERSION >= 44
/* 4.4's: a bank whose body is still being sent (2) is closed too, and the
 * transfer flag put back. */
void SsVabClose(s16 vabid) {
    if ((u16)vabid < 0x10) {
        switch (_svm_vab_used[vabid]) {
        case 1:
        case 2:
            SpuFree(_svm_vab_start[vabid]);
            _svm_vab_used[vabid] = 0;
            _svm_vab_count -= 1;
            if (_spu_getInTransfer() == 1) {
                _spu_setInTransfer(0);
            }
        }
    }
}
#else
void SsVabClose(s16 vabid) {
    if ((vabid >= 0 && vabid < 0x10) && (_svm_vab_used[vabid] == 1)) {
        SpuFree(_svm_vab_start[vabid]);
        _svm_vab_used[vabid] = 0;
        _svm_vab_count -= 1;
    }
}
#endif

#if VERSION <= 35
s16 SsVabOpen(u8 *addr, VabHdr *vab_header) {
    s16 vab_id;

    vab_id = SsVabOpenHead(addr, -1);
    if (vab_id != -1) {
        vab_id = SsVabTransBody(_svm_brr_start_addr[vab_id], vab_id);
    }
    return vab_id;
}
#endif
