/* libcd CDREAD.OBJ: CdRead, CdReadSync, their callbacks and retry, and the
 * read's state. The executables' build of it is no release's (4.4's CdRead
 * and CdReadSync, 4.3's statics but for what follows).
 *
 * Adapted from psy-q-decomp's src/cd/cdread.c (VERSION 40)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: this build keeps the read
 * mode apart from ReadAttr and a busy flag in it, and while a read runs
 * its sync callback is cb_sync, which puts the caller's back and clears
 * the flag: CdRead waits for it first (2 seconds at most), and CdReadSync
 * counts a read that is still pausing as one to go. In cd_read_retry()
 * (cd_read_retry), the mode is read into an int as the earlier versions'
 * form has it, and a Setmode that fails returns the assignment. Built with
 * cygnus-2.7.2-pre970318's cc1 (Makefile). */

#include <libcd.h>
#include <libetc.h>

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
extern int CD_read_dma_mode; /* CdReadMode's */
extern CdlCB CD_cbread; /* CdReadCallback's */

int CdGetSector2(void *madr, int size);
void CdDataSync(int mode);
CdlCB CdSyncCallback(CdlCB func);
int puts(const char *s);
int CdStatus(void);
int CdMode(void);
CdlLOC *CdLastPos(void);
void CdFlush(void);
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

void cb_data(void);
int cd_read_retry(int mode);

void cb_sync(u_char intr, u_char *result) {
    CdSyncCallback(ReadAttr.sync_callback);
    ReadAttr.busy = 0;
}

void cb_read(u_char intr, u_char *result) {
    u_long buf[3];

    ReadAttr.result = result;
    if (intr == CdlDataReady) {
        if (ReadAttr.remaining > 0) {
            if (ReadAttr.size == 0x200) {
                if (CD_read_dma_mode & 1) {
                    CdDataCallback(NULL);
                    CdGetSector2(buf, 3);
                    CdDataSync(0);
                    CdDataCallback(cb_data);
                } else {
                    CdGetSector(buf, 3);
                }
                if (CdPosToInt((CdlLOC *)buf) != ReadAttr.pos) {
                    puts("CdRead: sector error\n");
                    ReadAttr.remaining = -1;
                }
            }
            if (CD_read_dma_mode & 1) {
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
        cd_read_retry(1);
    }
    if (VSync(-1) > ReadAttr.start_time + 1200) {
        ReadAttr.remaining = -1;
    }
    if (ReadAttr.remaining == 0 || VSync(-1) > ReadAttr.start_time + 1200) {
        CdReadyCallback((void (*)())ReadAttr.ready_callback);
        if (CD_read_dma_mode & 1) {
            CdDataCallback(ReadAttr.data_callback);
        }
        CdSyncCallback(cb_sync);
        CdControlF(CdlPause, NULL);
        ReadAttr.busy = 1;
        if (CD_cbread) {
            CD_cbread(ReadAttr.remaining == 0 ? CdlComplete : CdlDiskError, result);
        }
    }
}

void cb_data(void) {
    ReadAttr.cur_buf += ReadAttr.size;
    ReadAttr.remaining--;
    ReadAttr.pos++;
    if (ReadAttr.remaining == 0) {
        CdReadyCallback((void (*)())ReadAttr.ready_callback);
        if (CD_read_dma_mode & 1) {
            CdDataCallback(ReadAttr.data_callback);
        }
        CdSyncCallback(cb_sync);
        CdControlF(CdlPause, NULL);
        ReadAttr.busy = 1;
        if (CD_cbread != NULL) {
            CD_cbread(CdlComplete, (u_char *)ReadAttr.result);
        }
    }
}

int cd_read_retry(int mode) {
    u_char param;
    int m;

    CdSyncCallback(NULL);
    CdReadyCallback(NULL);
    if (CD_read_dma_mode & 1) {
        CdDataCallback(NULL);
    }
    if (CdStatus() & CdlStatShellOpen) {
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
        if (CdControl(CdlSetloc, (u_char *)CdLastPos(), NULL) == 0) {
            ReadAttr.remaining = -1;
            return ReadAttr.remaining;
        }
    }
    CdFlush();
    m = ReadAttr.mode;
    param = m;
    if ((u_char)m != CdMode() || mode) {
        if (CdControl(CdlSetmode, &param, NULL) == 0) {
            return ReadAttr.remaining = -1;
        }
    }
    ReadAttr.pos = CdPosToInt((CdlLOC *)CdLastPos());
    CdReadyCallback((void (*)())cb_read);
    if (CD_read_dma_mode & 1) {
        CdDataCallback(cb_data);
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
    if (CD_read_dma_mode & 1) {
        ReadAttr.data_callback = CdDataCallback(NULL);
    }
    ReadAttr.start_time = VSync(-1);
    if (CdStatus() & (CdlStatPlay | CdlStatSeek | CdlStatRead)) {
        CdControlB(CdlPause, NULL, NULL);
    }
    return cd_read_retry(0) > 0;
}

int CdReadSync(int mode, u_char *result) {
    int ret;

    for (;;) {
        if (VSync(-1) > ReadAttr.start_time + 1200) {
            ret = -1;
        } else if (ReadAttr.remaining < 0 || VSync(-1) > ReadAttr.start_time2 + 60) {
            cd_read_retry(1);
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
