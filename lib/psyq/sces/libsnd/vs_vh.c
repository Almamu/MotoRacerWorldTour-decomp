/* libsnd VS_VH.OBJ (lib/psyq/src/libsnd/vs_vh.c), as the boot executable has
 * it. */

#define VERSION 44

/* Without SsVabOpenHeadSticky, SsVabFakeHead and VsGetAddr: nothing calls them.
 */
#define VS_VH_LINKED_ONLY

#include "../../src/libsnd/vs_vh.c"
