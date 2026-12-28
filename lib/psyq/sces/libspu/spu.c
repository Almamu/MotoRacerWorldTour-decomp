/* libspu SPU.OBJ (lib/psyq/src/libspu/spu.c), as the boot executable has it, without
 * _spu_Fr_, _spu_Fr and _spu_FgetRXXa. */

#define VERSION 44

/* Only what something calls: the linker left the rest out. */
#define SPU_LINKED_ONLY

#include "../../src/libspu/spu.c"
