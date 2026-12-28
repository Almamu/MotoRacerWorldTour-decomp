#include "common.h"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CD_getsector);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CD_getsector2);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800A92D0);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800A92DC);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CdSearchFile);

#include "libcd/cdread.c"

/* CDREAD.OBJ's .rdata padding (the module's object hasn't it). */
INCLUDE_RODATA("asm/langimg/nonmatchings/lib_01", D_800B81C8);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CdRead);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CdReadSync);

#include "libpress/libpress.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", _card_info);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", _card_load);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", _card_read);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", _card_chan);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", _card_clear);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", _card_write);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", _new_card);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", VSync);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", ResetCallback);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", InterruptCallback);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", DMACallback);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", VSyncCallback);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800AADA4);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800AADD4);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", SetIntrMask);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800AADFC);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800AAED4);
