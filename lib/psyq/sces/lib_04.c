#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", _patch_gte);

#include "input/padinfo.c"

#include "input/padmode.c"

#include "input/padinit.c"

#include "input/padstop.c"

#include "input/padport.c"

#include "input/paddig.c"

#include "input/padact.c"

#include "input/padana.c"

#include "input/padquit.c"

#include "input/paddev.c"

#include "input/padrel.c"

#include "input/padaev.c"

#include "input/padarel.c"

#include "input/padmask.c"

#include "input/padsel.c"

#include "input/padpoll.c"

#include "input/padcom.c"

#include "libpad/pdent2.c"

#include "libpad/padentry.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", _padSetVsyncParam);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_80140110);

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", func_80140178);

#include "libpad/pdmaiini.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_04", _padInitSioMode);
