/* libcd's CdStatus, CdMode and CdLastPos (lib/psyq/src/libcd/), with this executable's data. */

#define CDSYS_STATUS func_80136E28
#define CDSYS_STATUS_VAR D_801BD95C
#define CDSYS_MODE func_80136E38
#define CDSYS_MODE_VAR D_801BD96C
#define CDSYS_LASTPOS func_80136E48
#define CDSYS_POS_VAR D_801BD968

#include "../../src/libcd/cdstatus.c"
#include "../../src/libcd/cdmode.c"
#include "../../src/libcd/cdlastpos.c"
