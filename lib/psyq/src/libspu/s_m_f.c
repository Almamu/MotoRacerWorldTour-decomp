/* libspu S_M_F.OBJ. The module that includes this sets VERSION (43, 44).
 *
 * Adapted from psy-q-decomp's src/spu/s_m_f.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: what -Wall asks for (casts, declarations). */

#include "libspu_i.h"

void SpuFree(unsigned long arg0) {
    s32 temp_v1;
    s32 cur_block_num;
    SPU_MALLOC *cur_mem;
    s32 temp;
    s32 mask4;
    s32 block_num;
#if VERSION < 41
    u8 pad[2];
#endif
    cur_block_num = 0;
    if ((temp_v1 = _spu_AllocBlockNum > 0)) {
        mask4 = 0x40000000;
        temp = arg0 | 0x80000000;
        block_num = _spu_AllocBlockNum;
        cur_mem = (SPU_MALLOC *)_spu_memList;
        while (true) {
            temp_v1 = cur_mem->addr;
            if (temp_v1 & mask4) {
                break;
            }
            if ((unsigned long)temp_v1 == arg0) {
                cur_mem->addr = temp;
                break;
            }
            cur_mem++;
            cur_block_num++;
            if (cur_block_num >= block_num) {
                break;
            }
        }
    }
    _spu_gcSPU();
}
