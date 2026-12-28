#include "common.h"

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CD_getsector);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", CD_getsector2);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800A92D0);

INCLUDE_ASM("asm/langimg/nonmatchings/lib_01", func_800A92DC);

#include "libcd/iso9660.c"

#include "libcd/cdread.c"

#include "libpress/libpress.c"

#include "../src/libcard/c171.s"

#include "../src/libcard/c172.s"

#include "../src/libcard/a79.s"

#include "../src/libcard/a88.s"

#include "../src/libcard/card.c"

#include "../src/libcard/a78.s"

#include "../src/libcard/a80.s"
