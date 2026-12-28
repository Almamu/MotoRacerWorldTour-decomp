/* libspu S_M_UTIL.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_m_util.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: _SpuIsInAllocateArea
 * static with S_M_UTIL_SECOND_ONLY, as the executables' copy has it. */

#if VERSION == 36 || VERSION == 37
#include "libspu_40.h"
#else
#include "libspu_i.h"
#endif

#if VERSION >= 36
/* The executables' build of the module has only the second function, which
 * the first is inlined into: static there (S_M_UTIL_SECOND_ONLY). */
#ifdef S_M_UTIL_SECOND_ONLY
static
#endif
    s32 _SpuIsInAllocateArea(u32 arg0) {
    int i = 0;

    if (_spu_memList == NULL) {
        return 0;
    }

    for (i = 0; 1; i++) {
        if (BLK_IS_FREE(i))
            continue;

        if (BLK_IS_END(i))
            break;

        if (BLK_ADDR(i) >= arg0) {
            return 1;
        }

        if (BLK_ADDR_END(i) > arg0) {
            return 1;
        }
    }

    return 0;
}

#if VERSION == 36
s32 _SpuIsInAllocateArea_(u32 arg0) {
    int i = 0;

    arg0 <<= _spu_mem_mode_plus;
    if (_spu_memList == NULL) {
        return 0;
    }

    for (i = 0; 1; i++) {
        if (BLK_IS_FREE(i))
            continue;

        if (BLK_IS_END(i))
            break;

        if (BLK_ADDR(i) >= arg0) {
            return 1;
        }

        if (BLK_ADDR_END(i) > arg0) {
            return 1;
        }
    }

    return 0;
}
#else
s32 _SpuIsInAllocateArea_(s32 arg0) {
    return _SpuIsInAllocateArea(arg0 << _spu_mem_mode_plus);
}
#endif

#else

s32 _SpuIsInAllocateArea(u32 arg0) {
    SPU_MALLOC *var_a1;
    u32 temp_v1;
    u32 bits1;
    u32 bits2;
    u32 mask;

    bits1 = 0x80000000;
    bits2 = 0x40000000;
    mask = 0x0FFFFFFF;

    var_a1 = _spu_memList;
    while (true) {
        temp_v1 = var_a1->addr;
        if (temp_v1 & bits1) {
            var_a1 += 1;
            continue;
        }
        if (!(temp_v1 & bits2)) {
            if ((temp_v1 & mask) < arg0) {
                if (arg0 >= (u32)((temp_v1 & mask) + var_a1->size)) {
                    var_a1 += 1;
                    continue;
                }
                return 1;
            } else {
                return 1;
            }
        }
        break;
    }
    return 0;
}

s32 _SpuIsInAllocateArea_(u32 arg0) {
    SPU_MALLOC *var_a1;
    u32 temp_v1;
    u32 bits1;
    u32 bits2;
    u32 mask;

    bits1 = 0x80000000;
    bits2 = 0x40000000;
    mask = 0x0FFFFFFF;

    var_a1 = _spu_memList;
    arg0 <<= _spu_mem_mode_plus;
    while (true) {
        temp_v1 = var_a1->addr;
        if (temp_v1 & bits1) {
            var_a1 += 1;
            continue;
        }
        if (!(temp_v1 & bits2)) {
            if ((temp_v1 & mask) < arg0) {
                if (arg0 >= (u32)((temp_v1 & mask) + var_a1->size)) {
                    var_a1 += 1;
                    continue;
                }
                return 1;
            } else {
                return 1;
            }
        }
        break;
    }
    return 0;
}
#endif
