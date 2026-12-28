#include "common.h"

#include "libspu/s_sra.c"

#include "libsnd/ut_rev.c"

#include "libspu/s_sr.c"

#include "libsnd/ut_roff.c"

#include "libsnd/ut_ron.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _SsVmAlloc);

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _SsVmDoAllocate);

#include "libsnd/vm_doff.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _SsVmFlush);

#include "libspu/s_snv.c"

#include "libspu/s_sav.c"

#include "libspu/s_srv.c"

#include "libspu/s_sk.c"

#include "libspu/s_sva.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _spu_note2pitch);

#include "libspu/s_gvex.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _SsVmInit);

#include "libspu/s_m_init.c"

#include "libspu/s_it.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", note2pitch2);

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", SsPitchFromNote);
