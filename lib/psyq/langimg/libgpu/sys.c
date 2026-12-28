/* libgpu SYS (sys.h): ResetGraph to PutDispEnv's tables, and the labels
 * the disassembly of PutDispEnv reads them by. */

#include "sys.h"
#define SYS_PARTS SYS_A

/* The start of the part's strings, which part B's shared ones are labelled from. */
__asm__(".rdata\n$Lsys_rdata:\n\t.text");

#include "../../src/libgpu/sys.c"

__asm__("\t.globl D_800B84AC\n\tD_800B84AC = $Lsys_rdata+0x138\n"
        "\t.globl D_800B84B8\n\tD_800B84B8 = $Lsys_rdata+0x144\n"
        "\t.globl D_800B84F4\n\tD_800B84F4 = $Lsys_rdata+0x180\n"
        "\t.globl D_800BF23C\n\tD_800BF23C = GPU_printf\n"
        "\t.globl D_800BF242\n\tD_800BF242 = GEnv+2\n"
        "\t.globl D_800BF243\n\tD_800BF243 = GEnv+3\n"
        "\t.globl D_800BF2AC\n\tD_800BF2AC = GEnv+0x6C\n"
        "\t.globl D_800BF2B4\n\tD_800BF2B4 = GEnv+0x74\n"
        "\t.globl D_800BF314\n\tD_800BF314 = hrange\n"
        "\t.globl D_800BF316\n\tD_800BF316 = hrange+2\n"
        "\t.globl D_800BF33C\n\tD_800BF33C = hstep\n");
