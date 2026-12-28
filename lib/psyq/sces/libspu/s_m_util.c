/* libspu S_M_UTIL.OBJ (lib/psyq/src/libspu/s_m_util.c), as the boot executable
 * has it, without its first function. */

#define VERSION 44

/* Only _SpuIsInAllocateArea_, the other inlined into it: the module before
 * ends where it starts. */
#define S_M_UTIL_SECOND_ONLY

#include "../../src/libspu/s_m_util.c"
