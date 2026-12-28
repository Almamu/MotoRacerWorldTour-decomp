/* libspu S_INI.OBJ (lib/psyq/src/libspu/s_ini.c), 4.4's, with the names the
 * boot executable's other libspu code still in asm gives fields of its data. */

#define VERSION 44

#include "../../src/libspu/s_ini.c"

__asm__(".globl D_801BFF98\nD_801BFF98 = _spu_rev_attr + 0x4\n"  /* mode */
        ".globl D_801BFF9C\nD_801BFF9C = _spu_rev_attr + 0x8\n"  /* depth.left */
        ".globl D_801BFF9E\nD_801BFF9E = _spu_rev_attr + 0xA\n"  /* depth.right */
        ".globl D_801BFFA0\nD_801BFFA0 = _spu_rev_attr + 0xC\n"  /* delay */
        ".globl D_801BFFA4\nD_801BFFA4 = _spu_rev_attr + 0x10\n" /* feedback */
        ".globl D_801BFFB0\nD_801BFFB0 = _spu_voice_centerNote\n"
        ".globl D_801BFFDE\nD_801BFFDE = _spu_voice_centerNote + 0x2E\n");
