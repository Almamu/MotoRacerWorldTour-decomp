/* libspu S_N2P.OBJ (lib/psyq/src/libspu/s_n2p.c), as the boot executable has
 * it, without _spu_pitch2note. */

#define VERSION 44

/* Only _spu_note2pitch: nothing calls _spu_pitch2note. */
#define S_N2P_FIRST_ONLY

#include "../../src/libspu/s_n2p.c"
