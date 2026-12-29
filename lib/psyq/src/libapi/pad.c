/* libapi PAD: the BIOS's pad functions (PAD_init, InitPAD, StartPAD,
 * StopPAD) with the patches they need, and ReadInitPadFlag. The game's build
 * has ReadInitPadFlag alone of its code (its data is all there), as here.
 *
 * Adapted from psy-q-decomp's src/api/pad.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: ReadInitPadFlag alone. */

#include "../types.h"

void EnterCriticalSection(void);
void ExitCriticalSection(void);
void ChangeClearPAD(long);
void _remove_ChgclrPAD(void);
void _patch_pad(void);
void _send_pad(void);
void PAD_init2(long, long *, long, long);
void InitPAD2(char *, long, char *, long);
void StartPAD2(void);
void StopPAD2(void);
void EnablePAD(void);
void DisablePAD(void);
void DesablePAD(void);
int SysDeqIntRP(int, void *);
int SysEnqIntRP(int, void *);

#if VERSION < 37
long PAD_init(long mode, long *tbl, long a2, long a3) {
    _patch_pad();
    ChangeClearPAD(0);
    PAD_init2(mode, tbl, a2, a3);
}

int InitPAD(char *bufA, long lenA, char *bufB, long lenB) {
    _patch_pad();
    ChangeClearPAD(0);
    InitPAD2(bufA, lenA, bufB, lenB);
}

int StartPAD(void) {
    StartPAD2();
    ChangeClearPAD(0);
}
#else
typedef struct {
    void *next;
    int (*func2)(void);
    int (*func1)(void);
    int dummy;
} INTRQ;

static int init_pad_flag = 0;

int ReadInitPadFlag(void) {
    return init_pad_flag;
}

static volatile u16 *sio __attribute__((unused)) = (u16 *)0x1F801040;
static volatile s32 *intc __attribute__((unused)) = (s32 *)0x1F801070;

static INTRQ patch0 __attribute__((unused));

#endif
