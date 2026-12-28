/* libcd CDREAD.OBJ: CdRead, CdReadSync, their callbacks and retry, and the
 * read's state. The executables' build of it is no release's (4.4's CdRead
 * and CdReadSync, 4.3's statics but for what follows). The module that
 * includes this names the functions (CDREAD_CB_SYNC, ...) and libcd's own it
 * calls (CDREAD_CDSTATUS, ...), which have no name in the executables, and
 * EVENT's data it uses (CDREAD_MODE, CDREAD_CB).
 *
 * Adapted from psy-q-decomp's src/cd/cdread.c (VERSION 40)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: this build keeps the read
 * mode apart from ReadAttr and a busy flag in it, and while a read runs
 * its sync callback is cb_sync, which puts the caller's back and clears
 * the flag: CdRead waits for it first (2 seconds at most), and CdReadSync
 * counts a read that is still pausing as one to go. In cd_read_retry()
 * (CDREAD_RETRY), the mode is read into an int as the earlier versions'
 * form has it, and a Setmode that fails returns the assignment. Built with
 * cygnus-2.7.2-pre970318's cc1 (Makefile). */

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

static volatile CD_READ_ATTR ReadAttr = {0};
extern int CDREAD_MODE; /* CdReadMode's */
extern CdlCB CDREAD_CB; /* CdReadCallback's */

int CdGetSector2(void *madr, int size);
void CdDataSync(int mode);
CdlCB CdSyncCallback(CdlCB func);
int puts(const char *s);
int CDREAD_CDSTATUS(void);
int CDREAD_CDMODE(void);
CdlLOC *CDREAD_CDLASTPOS(void);
void CDREAD_CDFLUSH(void);
int CdControlB(u_char com, u_char *param, u_char *result);
int CdReady(int mode, u_char *result);
int VSync(int mode);

#define CdlNop 0x01
#define CdlSetloc 0x02
#define CdlReadN 0x06
#define CdlSetmode 0x0E
#define CdlStatShellOpen 0x10
#define CdlPause 0x09
#define CdlModeSize0 0x10
#define CdlModeSize1 0x20
#define CdlStatPlay 0x80
#define CdlStatSeek 0x40
#define CdlStatRead 0x20
#define CdlDataReady 1
#define CdlComplete 2
#define CdlDiskError 5

void CDREAD_CB_DATA(void);
int CDREAD_RETRY(int mode);

void CDREAD_CB_SYNC(u_char intr, u_char *result) {
    CdSyncCallback(ReadAttr.sync_callback);
    ReadAttr.busy = 0;
}

void CDREAD_CB_READ(u_char intr, u_char *result) {
    u_long buf[3];

    ReadAttr.result = result;
    if (intr == CdlDataReady) {
        if (ReadAttr.remaining > 0) {
            if (ReadAttr.size == 0x200) {
                if (CDREAD_MODE & 1) {
                    CdDataCallback(NULL);
                    CdGetSector2(buf, 3);
                    CdDataSync(0);
                    CdDataCallback(CDREAD_CB_DATA);
                } else {
                    CdGetSector(buf, 3);
                }
                if (CdPosToInt((CdlLOC *)buf) != ReadAttr.pos) {
                    puts("CdRead: sector error\n");
                    ReadAttr.remaining = -1;
                }
            }
            if (CDREAD_MODE & 1) {
                CdGetSector2((void *)ReadAttr.cur_buf, ReadAttr.size);
            } else {
                CdGetSector((void *)ReadAttr.cur_buf, ReadAttr.size);
                ReadAttr.cur_buf += ReadAttr.size;
                ReadAttr.remaining--;
                ReadAttr.pos++;
            }
        }
    } else {
        ReadAttr.remaining = -1;
    }

    ReadAttr.start_time2 = VSync(-1);
    if (ReadAttr.remaining < 0) {
        CDREAD_RETRY(1);
    }
    if (VSync(-1) > ReadAttr.start_time + 1200) {
        ReadAttr.remaining = -1;
    }
    if (ReadAttr.remaining == 0 || VSync(-1) > ReadAttr.start_time + 1200) {
        CdReadyCallback((void (*)())ReadAttr.ready_callback);
        if (CDREAD_MODE & 1) {
            CdDataCallback(ReadAttr.data_callback);
        }
        CdSyncCallback(CDREAD_CB_SYNC);
        CdControlF(CdlPause, NULL);
        ReadAttr.busy = 1;
        if (CDREAD_CB) {
            CDREAD_CB(ReadAttr.remaining == 0 ? CdlComplete : CdlDiskError, result);
        }
    }
}

void CDREAD_CB_DATA(void) {
    ReadAttr.cur_buf += ReadAttr.size;
    ReadAttr.remaining--;
    ReadAttr.pos++;
    if (ReadAttr.remaining == 0) {
        CdReadyCallback((void (*)())ReadAttr.ready_callback);
        if (CDREAD_MODE & 1) {
            CdDataCallback(ReadAttr.data_callback);
        }
        CdSyncCallback(CDREAD_CB_SYNC);
        CdControlF(CdlPause, NULL);
        ReadAttr.busy = 1;
        if (CDREAD_CB != NULL) {
            CDREAD_CB(CdlComplete, (u_char *)ReadAttr.result);
        }
    }
}

int CDREAD_RETRY(int mode) {
    u_char param;
    int m;

    CdSyncCallback(NULL);
    CdReadyCallback(NULL);
    if (CDREAD_MODE & 1) {
        CdDataCallback(NULL);
    }
    if (CDREAD_CDSTATUS() & CdlStatShellOpen) {
        if ((VSync(-1) & 0x3F) == 0) {
            puts("CdRead: Shell open...\n");
        }
        CdControlF(CdlNop, NULL);
        ReadAttr.start_time = VSync(-1);
        ReadAttr.remaining = -1;
        return ReadAttr.remaining;
    }
    if (mode) {
        puts("CdRead: retry...\n");
        CdControl(CdlPause, NULL, NULL);
        if (CdControl(CdlSetloc, (u_char *)CDREAD_CDLASTPOS(), NULL) == 0) {
            ReadAttr.remaining = -1;
            return ReadAttr.remaining;
        }
    }
    CDREAD_CDFLUSH();
    m = ReadAttr.mode;
    param = m;
    if ((u_char)m != CDREAD_CDMODE() || mode) {
        if (CdControl(CdlSetmode, &param, NULL) == 0) {
            return ReadAttr.remaining = -1;
        }
    }
    ReadAttr.pos = CdPosToInt((CdlLOC *)CDREAD_CDLASTPOS());
    CdReadyCallback((void (*)())CDREAD_CB_READ);
    if (CDREAD_MODE & 1) {
        CdDataCallback(CDREAD_CB_DATA);
    }
    ReadAttr.cur_buf = ReadAttr.buf;
    CdControlF(CdlReadN, NULL);
    ReadAttr.remaining = ReadAttr.num_sectors;
    ReadAttr.start_time2 = VSync(-1);
    return ReadAttr.remaining;
}

int CdRead(int sectors, u_long *buf, int mode) {
    int start;

    if (ReadAttr.busy) {
        start = VSync(-1);
        while (ReadAttr.busy) {
            if ((u_int)(VSync(-1) - start) > 120) {
                CdSyncCallback(ReadAttr.sync_callback);
                ReadAttr.busy = 0;
                break;
            }
        }
    }
    ReadAttr.mode = mode;
    switch (ReadAttr.mode & (CdlModeSize0 | CdlModeSize1)) {
    case 0:
        ReadAttr.size = 0x200;
        break;
    case CdlModeSize1:
        ReadAttr.size = 0x249;
        break;
    default:
        ReadAttr.size = 0x246;
        break;
    }
    ReadAttr.mode |= CdlModeSize1;
    ReadAttr.buf = buf;
    ReadAttr.num_sectors = sectors;
    ReadAttr.sync_callback = CdSyncCallback(NULL);
    ReadAttr.ready_callback = (CdlCB)CdReadyCallback(NULL);
    if (CDREAD_MODE & 1) {
        ReadAttr.data_callback = CdDataCallback(NULL);
    }
    ReadAttr.start_time = VSync(-1);
    if (CDREAD_CDSTATUS() & (CdlStatPlay | CdlStatSeek | CdlStatRead)) {
        CdControlB(CdlPause, NULL, NULL);
    }
    return CDREAD_RETRY(0) > 0;
}

int CdReadSync(int mode, u_char *result) {
    int ret;

    for (;;) {
        if (VSync(-1) > ReadAttr.start_time + 1200) {
            ret = -1;
        } else if (ReadAttr.remaining < 0 || VSync(-1) > ReadAttr.start_time2 + 60) {
            CDREAD_RETRY(1);
            ret = ReadAttr.num_sectors;
        } else {
            ret = ReadAttr.remaining;
        }
        if (mode == 0 && ((ReadAttr.busy && ret == 0) || ret > 0)) {
            continue;
        }
        CdReady(1, result);
        if (ReadAttr.busy && ret == 0) {
            ret = 1;
        }
        return ret;
    }
}
