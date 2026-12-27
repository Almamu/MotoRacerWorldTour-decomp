#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", _patch_gte);

#include "input/padinfo.c"

#include "input/padmode.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013E9A8);

#include "input/padstop.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013EB30);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013EBF4);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013EC5C);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013ECC8);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013ED84);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013EDE4);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013EE2C);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013EE74);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013EEBC);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013F188);

#include "input/padquit.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013F204);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013F3F0);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013F4E0);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013F7A0);

#include "input/padmask.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013F914);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013FA3C);

#include "input/padcom.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadGetState);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadInfoMode);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadInfoAct);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadSetActAlign);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadSetMainMode);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadSetAct);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", _padSetVsyncParam);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_80140110);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_80140178);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadStartCom);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", PadStopCom);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", _padInitSioMode);
