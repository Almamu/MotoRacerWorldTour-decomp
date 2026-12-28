/* libsnd SSSTOP.OBJ (lib/psyq/src/libsnd/ssstop.c), as the boot executable has
 * it. */

#define VERSION 44

/* Without SsSeqStop and SsSepStop: nothing calls them. */
#define SSSTOP_LINKED_ONLY

#include "../../src/libsnd/ssstop.c"
