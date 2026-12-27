#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", _patch_gte);

#include "input/padinfo.c"

#include "input/padmode.c"

#include "input/padinit.c"

#include "input/padstop.c"

#include "input/padport.c"

#include "input/paddig.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013ED84);

#include "input/padact.c"

#include "input/padana.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_8013F188);

#include "input/padquit.c"

#include "input/paddev.c"

#include "input/padrel.c"

#include "input/padaev.c"

#include "input/padarel.c"

#include "input/padmask.c"

#include "input/padsel.c"

#include "input/padpoll.c"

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
