#include "common.h"

#include "input/padana.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800AF3A8);

#include "input/padrel.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800AF700);

#include "input/padsel.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800AFD38);

#include "input/padtypes.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800B01A0);

#include "input/padvib.c"

#include "input/padcom.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadGetState);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadInfoMode);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadInfoAct);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadSetActAlign);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadSetMainMode);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadSetAct);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", _padSetVsyncParam);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800B0804);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800B086C);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadStartCom);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", PadStopCom);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", _padInitSioMode);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800B0E1C);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", _padSioRW);
