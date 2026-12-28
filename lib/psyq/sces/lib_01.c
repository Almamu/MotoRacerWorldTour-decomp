#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", func_80138A48);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", CdSearchFile);

#include "libcd/cdread.c"

/* CDREAD.OBJ's .rdata padding (the module's object hasn't it). */
INCLUDE_RODATA("asm/sces/nonmatchings/lib_01", D_8014C8B4);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", CdRead);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", CdReadSync);

#include "libcd/cdread2.c"

#include "libcd/c_002.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", data_ready_callback);

#include "libcd/c_005.c"

#include "libcd/c_007.c"

#include "libcd/c_008.c"

#include "libcd/c_009.c"

#include "libcd/c_010.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", StCdInterrupt);
