/* libpad PDMAIINI: PadStartCom and PadStopCom, the pads' interrupt handler
 * put in and taken out (4.7's object; the executables' .data of it is
 * another, so its data stays in the disassembly: the module that includes
 * this names what it uses, PDMAIINI_STARTED, ...).
 *
 * Adapted from dcb_decomp's src/main/psyq/libpad_pdmaiini.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is
 * Copyright (c) 2026 ReGame Labs, MIT licence
 * (lib/psyq/LICENSES/dcb_decomp.txt). Changes: the names of the BIOS calls
 * and of the data, written with psyq.h's types. */

#include "psyq.h"

int EnterCriticalSection(void);
void ExitCriticalSection(void);
long ChangeClearRCnt(long t, long m);
int SysEnqIntRP(int pri, void *rp);
int SysDeqIntRP(int pri, void *rp);

typedef struct {
    long unk0;
    long unk4;
} PadComState;

extern long PDMAIINI_STARTED;       /* the communication's on */
extern u_char PDMAIINI_INTR[];      /* the interrupt handler's entry */
extern volatile long *PDMAIINI_REG; /* the interrupt's registers */
extern void (*_padFuncClrInfo)(u_char *);
extern u_char *PDMAIINI_BUF; /* the ports' buffers */
extern PadComState PDMAIINI_STATE;

void PadStartCom(void) {
    volatile long *p;

    PDMAIINI_STARTED = 0;
    EnterCriticalSection();
    SysDeqIntRP(2, PDMAIINI_INTR);
    SysEnqIntRP(2, PDMAIINI_INTR);
    p = PDMAIINI_REG;
    p[0] = -2;
    p[1] |= 1;
    ChangeClearRCnt(3, 0);
    ExitCriticalSection();
    _padFuncClrInfo(PDMAIINI_BUF);
    _padFuncClrInfo(PDMAIINI_BUF + 0xF0);
    PDMAIINI_STATE.unk0 = PDMAIINI_STATE.unk4 = 0;
    PDMAIINI_STARTED = 1;
}

void PadStopCom(void) {
    EnterCriticalSection();
    ChangeClearRCnt(3, 1);
    SysDeqIntRP(2, PDMAIINI_INTR);
    ExitCriticalSection();
}
