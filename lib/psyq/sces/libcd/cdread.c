/* libcd CDREAD.OBJ (lib/psyq/src/libcd/cdread.c), with the boot executable's
 * names. */

#define CDREAD_CB_SYNC func_80139490
#define CDREAD_CB_READ func_801394C4
#define CDREAD_CB_DATA func_80139738
#define CDREAD_RETRY func_80139808
#define CDREAD_MODE CD_read_dma_mode
#define CDREAD_CB CD_cbread
#define CDREAD_CDSTATUS CdStatus
#define CDREAD_CDMODE CdMode
#define CDREAD_CDLASTPOS CdLastPos
#define CDREAD_CDFLUSH CdFlush

#include "../../src/libcd/cdread.c"
