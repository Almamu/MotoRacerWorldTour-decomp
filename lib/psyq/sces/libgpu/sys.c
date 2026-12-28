/* libgpu SYS (sys.h): ResetGraph to PutDispEnv's tables, and the labels
 * the disassembly of PutDispEnv reads them by. */

#include "sys.h"
#define SYS_PARTS SYS_A

/* The start of the part's strings, which part B's shared ones are labelled from. */
__asm__(".rdata\n$Lsys_rdata:\n\t.text");

#include "../../src/libgpu/sys.c"

__asm__("\t.globl D_8014CBB8\n\tD_8014CBB8 = $Lsys_rdata+0x138\n"
        "\t.globl D_8014CBC4\n\tD_8014CBC4 = $Lsys_rdata+0x144\n"
        "\t.globl D_8014CC00\n\tD_8014CC00 = $Lsys_rdata+0x180\n"
        "\t.globl D_801BFC34\n\tD_801BFC34 = GPU_printf\n"
        "\t.globl D_801BFC3A\n\tD_801BFC3A = GEnv+2\n"
        "\t.globl D_801BFC3B\n\tD_801BFC3B = GEnv+3\n"
        "\t.globl D_801BFCA4\n\tD_801BFCA4 = GEnv+0x6C\n"
        "\t.globl D_801BFCAC\n\tD_801BFCAC = GEnv+0x74\n"
        "\t.globl D_801BFD0C\n\tD_801BFD0C = hrange\n"
        "\t.globl D_801BFD0E\n\tD_801BFD0E = hrange+2\n"
        "\t.globl D_801BFD34\n\tD_801BFD34 = hstep\n");
