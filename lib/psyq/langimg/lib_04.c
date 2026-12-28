#include "common.h"

#include "input/padana.c"

#include "input/padrel.c"

#include "input/padsel.c"

#include "input/padpoll.c"

#include "input/padtypes.c"

#include "input/padvib.c"

#include "input/padcom.c"

#include "libpad/padentry.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", _padSetVsyncParam);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800B0804);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800B086C);

#include "libpad/pdmaiini.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", _padInitSioMode);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", func_800B0E1C);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_04", _padSioRW);
