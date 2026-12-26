/* libcd's debug level (CdSetDebug), one of the small functions after CdInit that the
 * SDK objects have in several places (so make sdk can't place it). Its data
 * is the executable's: the module that includes this names it (CDSYS_DEBUG_VAR).
 *
 * Adapted from psy-q-decomp's src/cd/sys.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the data's name. */

#include "psyq.h"

extern int CDSYS_DEBUG_VAR;

int CDSYS_SETDEBUG(int level) {
    int old = CDSYS_DEBUG_VAR;
    CDSYS_DEBUG_VAR = level;
    return old;
}
