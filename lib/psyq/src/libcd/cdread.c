/* libcd CDREAD.OBJ's static functions: CdRead's callbacks and its retry.
 * The executables' build of it is no release's (CdRead and CdReadSync,
 * which are, make sdk links). Its data is the executable's: the module
 * that includes this names it (CDREAD_ATTR, CDREAD_MODE, CDREAD_CB) and the
 * functions (CDREAD_CB_SYNC, ...).
 *
 * Adapted from psy-q-decomp's src/cd/cdread.c (VERSION 40)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: this build keeps the read
 * mode apart from ReadAttr and a busy flag in it, and while a read runs
 * its sync callback is cb_sync, which puts the caller's back and clears
 * the flag. cd_read_retry() (CDREAD_RETRY), which comes after these, is
 * still asm (docs/libraries.md). */

#include "psyq.h"

#ifndef NULL
#define NULL 0
#endif

typedef void (*CdlCB)(u_char, u_char *);

typedef struct {
    int num_sectors;
    u_long *buf;
    u_long *cur_buf;
    int mode;
    int size;
    int remaining;
    int start_time2;
    int start_time;
    int pos;
    int busy;
    CdlCB sync_callback;
    CdlCB ready_callback;
    void (*data_callback)();
    u_char *result;
} CD_READ_ATTR;

extern volatile CD_READ_ATTR CDREAD_ATTR;
extern int CDREAD_MODE; /* CdReadMode's */
extern CdlCB CDREAD_CB; /* CdReadCallback's */

int CdGetSector2(void *madr, int size);
void CdDataSync(int mode);
CdlCB CdSyncCallback(CdlCB func);
int puts(const char *s);

#define CdlPause 0x09
#define CdlDataReady 1
#define CdlComplete 2
#define CdlDiskError 5

void CDREAD_CB_DATA(void);
int CDREAD_RETRY(int mode);

void CDREAD_CB_SYNC(u_char intr, u_char *result) {
    CdSyncCallback(CDREAD_ATTR.sync_callback);
    CDREAD_ATTR.busy = 0;
}

void CDREAD_CB_READ(u_char intr, u_char *result) {
    u_long buf[3];

    CDREAD_ATTR.result = result;
    if (intr == CdlDataReady) {
        if (CDREAD_ATTR.remaining > 0) {
            if (CDREAD_ATTR.size == 0x200) {
                if (CDREAD_MODE & 1) {
                    CdDataCallback(NULL);
                    CdGetSector2(buf, 3);
                    CdDataSync(0);
                    CdDataCallback(CDREAD_CB_DATA);
                } else {
                    CdGetSector(buf, 3);
                }
                if (CdPosToInt((CdlLOC *)buf) != CDREAD_ATTR.pos) {
                    puts("CdRead: sector error\n");
                    CDREAD_ATTR.remaining = -1;
                }
            }
            if (CDREAD_MODE & 1) {
                CdGetSector2((void *)CDREAD_ATTR.cur_buf, CDREAD_ATTR.size);
            } else {
                CdGetSector((void *)CDREAD_ATTR.cur_buf, CDREAD_ATTR.size);
                CDREAD_ATTR.cur_buf += CDREAD_ATTR.size;
                CDREAD_ATTR.remaining--;
                CDREAD_ATTR.pos++;
            }
        }
    } else {
        CDREAD_ATTR.remaining = -1;
    }

    CDREAD_ATTR.start_time2 = VSync(-1);
    if (CDREAD_ATTR.remaining < 0) {
        CDREAD_RETRY(1);
    }
    if (VSync(-1) > CDREAD_ATTR.start_time + 1200) {
        CDREAD_ATTR.remaining = -1;
    }
    if (CDREAD_ATTR.remaining == 0 || VSync(-1) > CDREAD_ATTR.start_time + 1200) {
        CdReadyCallback((void (*)())CDREAD_ATTR.ready_callback);
        if (CDREAD_MODE & 1) {
            CdDataCallback(CDREAD_ATTR.data_callback);
        }
        CdSyncCallback(CDREAD_CB_SYNC);
        CdControlF(CdlPause, NULL);
        CDREAD_ATTR.busy = 1;
        if (CDREAD_CB) {
            CDREAD_CB(CDREAD_ATTR.remaining == 0 ? CdlComplete : CdlDiskError, result);
        }
    }
}

void CDREAD_CB_DATA(void) {
    CDREAD_ATTR.cur_buf += CDREAD_ATTR.size;
    CDREAD_ATTR.remaining--;
    CDREAD_ATTR.pos++;
    if (CDREAD_ATTR.remaining == 0) {
        CdReadyCallback((void (*)())CDREAD_ATTR.ready_callback);
        if (CDREAD_MODE & 1) {
            CdDataCallback(CDREAD_ATTR.data_callback);
        }
        CdSyncCallback(CDREAD_CB_SYNC);
        CdControlF(CdlPause, NULL);
        CDREAD_ATTR.busy = 1;
        if (CDREAD_CB != NULL) {
            CDREAD_CB(CdlComplete, (u_char *)CDREAD_ATTR.result);
        }
    }
}
