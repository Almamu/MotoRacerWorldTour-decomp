#include "common.h"

INCLUDE_RODATA("asm/langimg/nonmatchings/lib_06", D_800B85B4);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_init);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", func_800B329C);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_FiDMA);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_t);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_Fw);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_FsetRXX);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_FsetRXXa);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_FsetPCR);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", func_800B395C);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", func_800B3984);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_Fw1ts);

#include "libspu/s_dcb.c"

#include "libspu/s_q.c"

#include "libspu/s_sr.c"

#include "libspu/s_m_util.c"

#include "libspu/s_srv.c"

#include "libspu/s_sav.c"

#include "libspu/s_crwa.c"

#include "libspu/s_sk.c"

#include "libspu/s_w.c"

#include "libspu/s_stsa.c"

#include "libspu/s_stm.c"

#include "libspu/s_itc.c"

#include "libspu/s_splv.c"

#include "libspu/sr_gaks.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", SpuNSetVoiceAttr);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", _spu_note2pitch);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", SpuSetCommonMasterVolume);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", SpuSetCommonCDVolume);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_06", SpuSetCommonCDMix);

#include "libspu/s_srmt.c"

#include "libspu/s_sra.c"
