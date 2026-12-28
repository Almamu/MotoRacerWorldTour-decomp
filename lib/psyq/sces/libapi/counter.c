/* libapi COUNTER.OBJ (lib/psyq/src/libapi/counter.c): of its code only
 * SetRCnt and ResetRCnt, all of its data. Padded as the release's object
 * (MODULE_PAD16): ResetRCnt ends it, and MODULE_PAD16_SKEW gives the bytes
 * of GetRCnt, StartRCnt and StopRCnt before it. */

#define COUNTER_LINKED_ONLY

#include "../../src/libapi/counter.c"
