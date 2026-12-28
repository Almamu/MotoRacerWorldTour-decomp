/* libsnd UT_REV.OBJ (lib/psyq/src/libsnd/ut_rev.c), as the boot executable has
 * it, without SsUtGetReverbType. */

#define VERSION 44

/* Only SsUtSetReverbType (4.7's form, VERSION >= 41): the module after it
 * starts where it ends. */
#define UT_REV_FIRST_ONLY

#include "../../src/libsnd/ut_rev.c"
