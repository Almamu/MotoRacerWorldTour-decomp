/* libpad PDENT2: PadGetState, a port's state (4.7's object, in the boot
 * executable). The port's record comes from libpad's lookup through a
 * pointer of its data, which the module that includes this names
 * (PDENT2_PORT).
 *
 * Adapted from dcb_decomp's src/main/psyq/libpad_pdent2.c
 * (https://github.com/ReGame-Labs/dcb_decomp), which is
 * Copyright (c) 2026 ReGame Labs, MIT licence
 * (lib/psyq/LICENSES/dcb_decomp.txt). Changes: only the fields of its PadPort
 * this reads, the lookup's name. */

#include "psyq.h"

typedef struct PadPort {
    u_char unk0[0x10];
    struct PadPort *unk10;
    u_char unk14[0x1C];
    u_char *unk30;
    u_char unk34[3];
    u_char cmd;     /* 0x37 */
    u_char prevCmd; /* 0x38 */
    u_char unk39;
    u_char unk3A[0xF];
    u_char unk49; /* the state */
} PadPort;

extern PadPort *(*PDENT2_PORT)(int);

int PadGetState(int port) {
    PadPort *p = PDENT2_PORT(port);

    if (p->cmd == 0 && p->prevCmd == 0 && (p == p->unk10 || p->unk39 == 0) && *p->unk30 == 0) {
        return p->unk49;
    }
    switch (p->unk49) {
    case 2:
        return 1;
    case 3:
        return 1;
    case 6:
        return 4;
    }
    return p->unk49;
}
