#include "common.h"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", _padSioRW2);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", _padClrIntSio0);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", _padWaitRXready);

#include "libpad/padcmd.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B173C);

#include "libpad/padcmd_e.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B1CFC);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B1D44);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B1E1C);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B1EDC);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B1F68);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", PadInitDirect);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", _padInitDirSeq);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B2980);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B2A80);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", _dirFailAuto);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_05", func_800B2DAC);

#include "libpad/waitrc2.c"

#include "libspu/s_i.c"

#include "libspu/s_ini.c"
