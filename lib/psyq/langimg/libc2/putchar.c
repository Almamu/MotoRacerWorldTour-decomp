/* libc2 PUTCHAR.OBJ (lib/psyq/src/libc2/putchar.c). Its .data (the column
 * and the count) is still in the data disassembly: it comes after libc2
 * SPRINTF's, which isn't C yet. */

#define PUTCHAR_EXTERN_DATA
#define column D_800C46E0
#define count D_800C46E4

#include "../../src/libc2/putchar.c"
