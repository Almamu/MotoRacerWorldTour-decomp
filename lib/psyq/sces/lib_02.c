#include "common.h"

/* lib_01's StCdInterrupt's string (libcd), which splat puts with this chunk's .rodata. */
INCLUDE_RODATA("asm/sces/nonmatchings/lib_02", D_8014C8C0);

#include "libpress/libpress.c"

#include "libetc/vsync.c"

#include "libetc/intr.c"

#include "libetc/intr_vb.c"

#include "libetc/intr_dma.c"

#include "libetc/vmode.c"

/* libgpu's font table ("0123456789ABCDEF", read from its .data), which splat puts with INTR_DMA's strings. */
INCLUDE_RODATA("asm/sces/nonmatchings/lib_02", D_8014C9E0);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", FntPrint);

INCLUDE_RODATA("asm/sces/nonmatchings/lib_02", D_8014CA80);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", ResetGraph);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", SetGraphDebug);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", DrawSyncCallback);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", SetDispMask);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", DrawSync);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", func_8013C3CC);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", ClearImage);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", LoadImage);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", StoreImage);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", MoveImage);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", func_8013C6F0);

INCLUDE_ASM("asm/sces/nonmatchings/lib_02", PutDrawEnv);
