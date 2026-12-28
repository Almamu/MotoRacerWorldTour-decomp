#include "common.h"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", __SN_ENTRY_POINT);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", __main);

#include "../src/libsn/op_dele.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", __builtin_new);

#include "../src/libsn/new_han.c"

#include "../src/libsn/op_vdel.c"

#include "../src/libsn/op_vnew.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdGetToc);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdGetToc2);

#include "libcd/event.c"

/* SYS's read-only data (its command names), which splat put with CdInit's. */
INCLUDE_RODATA("asm/langimg/nonmatchings/lib_00", D_800B7D24);

#include "libcd/sys_a.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", func_800A7634);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", func_800A7640);

#include "libcd/sys_b.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdReady);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdSyncCallback);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdReadyCallback);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdControl);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdControlF);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdControlB);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdMix);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdGetSector);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdGetSector2);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdDataCallback);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdDataSync);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdIntToPos);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdPosToInt);

INCLUDE_RODATA("asm/langimg/nonmatchings/lib_00", D_800B7E70);

INCLUDE_RODATA("asm/langimg/nonmatchings/lib_00", D_800B7E80);

#include "libcd/getintr.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_sync);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_ready);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_cw);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_vol);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_flush);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_initvol);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_init);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CD_datasync);
