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

#include "../src/libcard/c171.s"

#include "../src/libcard/c172.s"

#include "../src/libcard/a79.s"

#include "../src/libcard/a88.s"

#include "../src/libcard/card.c"

#include "../src/libcard/a78.s"

#include "../src/libcard/a80.s"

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
