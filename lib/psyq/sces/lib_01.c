#include "common.h"

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", func_80138A48);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", CdSearchFile);

#include "libcd/cdread.c"

/* CDREAD.OBJ's .rdata padding (the module's object hasn't it). */
INCLUDE_RODATA("asm/sces/nonmatchings/lib_01", D_8014C8B4);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", CdRead);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", CdReadSync);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", CdRead2);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", StClearRing);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", data_ready_callback);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", StSetStream);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", StFreeRing);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", init_ring_status);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", StGetNext);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", StSetMask);

INCLUDE_ASM("asm/sces/nonmatchings/lib_01", StCdInterrupt);
