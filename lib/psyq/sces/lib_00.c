#include "common.h"

#include "libsn/snmain.s"

#include "../src/libsn/op_dele.c"

#include "../src/libsn/new_han.c"

#include "libcd/cdrom.c"

#include "libcd/event.c"

/* SYS's read-only data (CdComstr's "none", the function left out), then BIOS's
 * (the command names), which splat put with CdInit's. */
INCLUDE_RODATA("asm/sces/nonmatchings/lib_00", D_8014C410);

#include "libcd/sys.c"

INCLUDE_RODATA("asm/sces/nonmatchings/lib_00", D_8014C55C);

INCLUDE_RODATA("asm/sces/nonmatchings/lib_00", D_8014C56C);

#include "libcd/getintr.c"

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_sync);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_ready);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_cw);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_flush);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_initvol);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_init);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_datasync);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_getsector);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", CD_getsector2);

INCLUDE_ASM("asm/sces/nonmatchings/lib_00", func_80138A3C);
