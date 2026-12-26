/* libcd BIOS.OBJ's getintr(): reads the CD-ROM's interrupt and its result
 * bytes, and sets the status (static in Sony's object). The executables'
 * BIOS.OBJ is no release's, and the SDK objects don't have this function
 * as it is. Its data is the executable's: the module that includes this
 * names it (CD_REG0..CD_REG3, CD_COM, ...).
 *
 * Adapted from psy-q-decomp's src/cd/bios.c (VERSION 43)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: the data's names and
 * types, and the inlined _memcpy() written out where it was used. */

#include "psyq.h"

#ifndef NULL
#define NULL 0
#endif

typedef u_char Result_t[8];

typedef struct {
    u_char sync;
    u_char ready;
    u_char c;
} CD_intr;

extern volatile u_char *CD_REG0;
extern volatile u_char *CD_REG1;
extern volatile u_char *CD_REG2;
extern volatile u_char *CD_REG3;
extern int CD_DEBUG;
extern int CD_STATUS;
extern int CD_STATUS1;
extern int CD_NOPEN;
extern u_char CD_COM;
extern char *CD_COMSTR[];
extern int CD_COMATTR[4][32];
extern volatile CD_intr CD_INTR;
extern Result_t CD_RESULT[3];

int printf(const char *fmt, ...);
int puts(const char *s);

#define CdlStatShellOpen 0x10
#define CdlStatError 0x01
#define CdlStatSeekError 0x04
#define CdlStatIdError 0x08
#define CdlDataReady 1
#define CdlComplete 2
#define CdlAcknowledge 3
#define CdlDataEnd 4
#define CdlDiskError 5

static inline void _memcpy(void *_dst, void *_src, size_t _size) {
    char *pDst = (char *)_dst;
    char *pSrc = (char *)_src;

    if (pDst == NULL) {
        return;
    }

    while (_size--) {
        *pDst++ = *pSrc++;
    }
}

int CD_GETINTR(void) {
    volatile u_char nReg;
    volatile Result_t buf;
    int i, j;
    int bHasError;

    *CD_REG0 = 1;

    nReg = *CD_REG3 & 0x7;

    if (nReg == 0) {
        return 0;
    }

    bHasError = 0;

    while (nReg != (*CD_REG3 & 7)) {
        nReg = *CD_REG3 & 0x7;
    }

    for (i = 0; i < 8; i++) {
        if ((*CD_REG0 & 0x20) == 0) {
            break;
        }
        buf[i] = *CD_REG1;
    }
    for (j = i; j < 8; j++) {
        buf[j] = 0;
    }

    *CD_REG0 = 1;
    *CD_REG3 = 7;
    *CD_REG2 = 7;
    if (nReg != 3 || CD_COMATTR[2][CD_COM]) {
        if (!(CD_STATUS & CdlStatShellOpen) && (buf[0] & CdlStatShellOpen)) {
            CD_NOPEN++;
        }
        CD_STATUS = buf[0];
        CD_STATUS1 = buf[1];
        bHasError = CD_STATUS;
        bHasError &= (CdlStatError | CdlStatSeekError | CdlStatIdError | CdlStatShellOpen);
    }
    if (nReg == 5) {
        if (CD_DEBUG > 0) {
            printf("DiskError: ");
        }
        if (CD_DEBUG > 0) {
            printf("com=%s,code=(%02x:%02x)\n", CD_COMSTR[CD_COM], CD_STATUS, CD_STATUS1);
        }
    }
    switch (nReg) {
    case 3:
        if (bHasError) {
            CD_INTR.sync = CdlDiskError;
            _memcpy(&CD_RESULT[0], &buf, sizeof(Result_t));
            return 2;
        }
        if (CD_COMATTR[0][CD_COM]) {
            CD_INTR.sync = CdlAcknowledge;
            _memcpy(&CD_RESULT[0], &buf, sizeof(Result_t));
            return 1;
        }
        CD_INTR.sync = CdlComplete;
        _memcpy(&CD_RESULT[0], &buf, sizeof(Result_t));
        return 2;
    case 2:
        CD_INTR.sync = bHasError ? CdlDiskError : CdlComplete;
        _memcpy(&CD_RESULT[0], &buf, sizeof(Result_t));
        return 2;
    case 1:
        if (bHasError && i == 1) {
            bHasError = 0;
        }
        CD_INTR.ready = bHasError ? CdlDiskError : CdlDataReady;
        _memcpy(&CD_RESULT[1], &buf, sizeof(Result_t));
        *CD_REG0 = 0;
        *CD_REG3 = 0;
        return 4;
    case 4:
        CD_INTR.ready = CD_INTR.c = CdlDataEnd;
        _memcpy(&CD_RESULT[2], &buf, sizeof(Result_t));
        _memcpy(&CD_RESULT[1], &buf, sizeof(Result_t));
        return 4;
    case 5:
        CD_INTR.sync = CD_INTR.ready = CdlDiskError;
        _memcpy(&CD_RESULT[0], &buf, sizeof(Result_t));
        _memcpy(&CD_RESULT[1], &buf, sizeof(Result_t));
        return 6;
    default:
        puts("CDROM: unknown intr");
        printf("(%d)\n", nReg);
        return 0;
    }
}
