/* libcd's CD status (CdStatus), one of the small functions after CdInit that the
 * SDK objects have in several places (so make sdk can't place it). Its data
 * is the executable's: the module that includes this names it (CDSYS_STATUS_VAR).
 *
 * Adapted from psy-q-decomp's src/cd/sys.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the status is read as the byte it is. */

#include "psyq.h"

extern int CDSYS_STATUS_VAR;

u_char CDSYS_STATUS(void) {
    return CDSYS_STATUS_VAR;
}
