#include "common.h"

#include "libspu/s_sra.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", SsUtSetReverbType);

#include "libspu/s_sr.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", SsUtReverbOff);

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", SsUtReverbOn);

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _SsVmAlloc);

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _SsVmDoAllocate);

INCLUDE_ASM("asm/sces/nonmatchings/lib_08", _SsVmDamperOff);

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
