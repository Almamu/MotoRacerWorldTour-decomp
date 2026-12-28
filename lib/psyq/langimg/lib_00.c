#include "common.h"

#include "libsn/snmain.s"

#include "../src/libsn/op_dele.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", __builtin_new);

#include "../src/libsn/new_han.c"

#include "../src/libsn/op_vdel.c"

#include "../src/libsn/op_vnew.c"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdGetToc);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_00", CdGetToc2);

#include "libcd/event.c"

/* SYS's read-only data (CdComstr's "none", the function left out), then BIOS's
 * (the command names), which splat put with CdInit's. */
INCLUDE_RODATA("asm/langimg/nonmatchings/lib_00", D_800B7D24);

#include "libcd/sys.c"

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
