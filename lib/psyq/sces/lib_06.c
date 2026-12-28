#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_8014263C);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_8014274C);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", _dirFailAuto);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80142A90);

#include "libpad/waitrc2.c"

#include "libspu/s_crwa.c"

#include "libspu/spu.c"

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

#include "libspu/s_sca.c"

#include "libsnd/sssmv.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80144020);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", SsStart);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", SsStart2);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_80144290);

INCLUDE_ASM("asm/sces/nonmatchings/lib_06", func_801442DC);

#include "libsnd/sscall.c"
