/* libspu S_INI.OBJ (lib/psyq/src/libspu/s_ini.c), 4.3's, with the names the
 * game's other libspu code still in asm gives fields of its data. */

#define VERSION 43

#include "../../src/libspu/s_ini.c"

__asm__(".globl D_800C3D54\nD_800C3D54 = _spu_rev_attr + 0x4\n"  /* mode */
        ".globl D_800C3D58\nD_800C3D58 = _spu_rev_attr + 0x8\n"  /* depth */
        ".globl D_800C3D60\nD_800C3D60 = _spu_rev_attr + 0x10\n" /* feedback */
        ".globl D_800C3D6C\nD_800C3D6C = _spu_voice_centerNote\n"
        ".globl D_800C3D9A\nD_800C3D9A = _spu_voice_centerNote + 0x2E\n");
