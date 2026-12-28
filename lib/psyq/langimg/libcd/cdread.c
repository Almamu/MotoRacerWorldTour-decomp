/* libcd CDREAD.OBJ (lib/psyq/src/libcd/cdread.c), with the game's names. */

#define CDREAD_CB_SYNC func_800A9D24
#define CDREAD_CB_READ func_800A9D58
#define CDREAD_CB_DATA func_800A9FCC
#define CDREAD_RETRY func_800AA09C
#define CDREAD_MODE CD_read_dma_mode
#define CDREAD_CB CD_cbread
#define CDREAD_CDSTATUS CdStatus
#define CDREAD_CDMODE CdMode
#define CDREAD_CDLASTPOS CdLastPos
#define CDREAD_CDFLUSH CdFlush

#include "../../src/libcd/cdread.c"
