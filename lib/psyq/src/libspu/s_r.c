/* libspu S_R.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_r.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: SpuRead calls
 * _spu_Fw, as both executables' copy does (their SPU module has no _spu_Fr,
 * the read 4.3's calls). */

#include "libspu_i.h"

#define _spu_read _spu_Fw

#if VERSION == 40
unsigned long SpuRead(unsigned char *addr, unsigned long size) {
    if (size > 0x7EFF0) {
        size = 0x7EFF0;
    }

    _spu_Fr(addr, size);

    if (_spu_transferCallback == NULL) {
        _spu_inTransfer = 0;
    }

    return size;
}

#else
#if VERSION >= 36
#define SPU_XFER_MAX 0x7EFF0
#else
#define SPU_XFER_MAX 0x7F000
#endif

unsigned long SpuRead(unsigned char *addr, unsigned long size) {
    if (size > SPU_XFER_MAX) {
        size = SPU_XFER_MAX;
    }
    _spu_read(addr, size);
#if VERSION == 26
    _spu_inTransfer = 0;
#else
    if (_spu_transferCallback == 0) {
        _spu_inTransfer = 0;
    }
#endif
    return size;
}
#endif
