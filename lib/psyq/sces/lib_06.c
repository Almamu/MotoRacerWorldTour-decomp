#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_8014263C);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_8014274C);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _dirFailAuto);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80142A90);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", setRC2wait);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", chkRC2wait);

#include "libspu/s_crwa.c"

INCLUDE_RODATA("asm/sces/nonmatchings/lib_06", D_8014CCC0);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_init);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80142FA8);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_FiDMA);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_t);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_Fw);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_FsetRXX);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_FsetRXXa);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_FsetPCR);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80143668);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80143690);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _spu_Fw1ts);

#include "libspu/s_ini.c"

#include "libspu/s_dcb.c"

#include "libspu/s_m_util.c"

#include "libsnd/ssend.c"

#include "libsnd/ssinit_c.c"

#include "libspu/s_i.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _SsInit);

#include "libsnd/ssquit.c"

#include "libspu/s_q.c"

#include "libsnd/sssattr.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", SpuSetCommonAttr);

#include "libsnd/sssmv.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80144020);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", SsStart);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", SsStart2);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80144290);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_801442DC);

#include "libsnd/sscall.c"
