/* libcard INIT: InitCARD, StartCARD and StopCARD, and the release's stamp
 * (its .data). The game's is 4.3's.
 *
 * Adapted from psy-q-decomp's src/card/init.c (VERSION 43)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: only 4.3's code. */

#include "match.h"

void ChangeClearPAD(long);
int EnterCriticalSection(void);
void ExitCriticalSection(void);
int ReadInitPadFlag(void);
void InitCARD2(long val);
void StartCARD2(void);
void StopCARD2(void);
void _ExitCard(void);
void _patch_card(void);
void _patch_card2(void);
void _copy_memcard_patch(void);

static unsigned char __ps_libinfo__[8] __attribute__((unused)) = {0x50, 0x73, 0x03, 0x25, 0x9B, 0x52, 0x43, 0x00};

void InitCARD(long val) {
    ChangeClearPAD(0);
    EnterCriticalSection();
    if (!ReadInitPadFlag()) {
        val = 0;
    }
    InitCARD2(val);
    _copy_memcard_patch();
    _patch_card();
    _patch_card2();
    ExitCriticalSection();
}

long StartCARD(void) {
    EnterCriticalSection();
    StartCARD2();
    ChangeClearPAD(0);
    ExitCriticalSection();
    RETURN_V0(); /* the original sets no result */
}

long StopCARD(void) {
    StopCARD2();
    _ExitCard();
    RETURN_V0(); /* the original sets no result */
}
