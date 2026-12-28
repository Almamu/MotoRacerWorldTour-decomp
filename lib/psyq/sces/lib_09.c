#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", vmNoiseOn);

#include "libspu/s_snc.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", _SsVmKeyOffNow);

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", _SsVmKeyOnNow);

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", _SsVmSetSeqVol);

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", _SsVmGetSeqVol);

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", _SsVmSeqKeyOff);

#include "libsnd/vm_vsu.c"

#include "libsnd/vs_vab.c"

#include "libspu/s_m_f.c"

#include "libspu/s_m_int.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", SsVabOpenHead);

#include "libspu/s_m_m.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", _SsVabOpenHeadWithMode);

INCLUDE_ASM("asm/sces/nonmatchings/lib_09", SsVabTransBody);

#include "libspu/s_w.c"

#include "libspu/s_stsa.c"

#include "libspu/s_stm.c"
