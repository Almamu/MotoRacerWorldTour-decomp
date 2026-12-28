#include "common.h"
#include "cdaudio.h"
#include "sound.h"

extern "C" {
int CdShellOpen(void);             /* the game's (archive.h) */
int CD_sync(int mode, u8 *result); /* libcd's */
}

/* This file saw SndSetCdVolume (the CD volume) with short parameters, the
 * sound engine's with s8 ones: callers extend to 16 bits. */
#define SET_CD_VOLUME(v) ((void (*)(int, short, short))SndSetCdVolume)(0, v, v)

/* The player's state, this file's .data (0x800B8734): no $gp, so the small
 * globals are .data, in order; the words nobody reads keep placeholders
 * (the first four too: the start of .data, before gCdDaState). */
int D_800B8734 = 0;
int D_800B8738 = 0;
int D_800B873C = 0;
int D_800B8740 = 0;
volatile int gCdDaState = 0;
int D_800B8748 = 0;
int D_800B874C = 0;
int D_800B8750 = 0;
int gCdDaErrors = 0;
int gCdDaStatus = 0;
int D_800B875C = 0;
int D_800B8760 = 0;
int gCdDaShellOpen = 0;
int D_800B8768 = 0;
int D_800B876C = 0;
int D_800B8770 = 0;
int D_800B8774 = 0;
volatile int gCdDaEndedFlag = 0;
int gCdDaFadeSteps = 5; /* the fade's steps */
int gCdDaVolume = 0x80; /* the CD volume */
int gCdDaOn = 0;

/* And its .bss (0x800CC4C8-0x800CC698): a word nothing reads, a global
 * (g++ writes it in .data, maspsx_plus.py's --space-to-bss in .bss, before
 * the statics: psylink's .bss starts with it), then file statics, which GCC
 * writes as .lcomm, in .bss with -G0, in this order; the words nobody reads
 * keep placeholders. */
int D_800CC4C8;
static int gCdDaLoop; /* loop the tracks */
static int D_800CC4D0 UNUSED;
static int *gCdDaTracks;               /* the tracks to play, indices into gCdDaToc */
static int gCdDaFadeVolume;            /* the volume, << 16 */
static int gCdDaWaitArg;               /* the callback's argument */
static void (*gCdDaWaitCallback)(int); /* called while waiting (CdDaWait) */
static int D_800CC4E4 UNUSED;
static void (*gCdDaErrorCallback)(int); /* told of errors (8) */
static int gCdDaFadeStep;               /* the fade's step */
static int gCdDaTrackCount;             /* the number of tracks to play */
static int D_800CC4F4 UNUSED;
static CdlLOC gCdDaToc[101]; /* the tracks' positions */
static int gCdDaTrack;       /* the track playing, from the first */
static int gCdDaTocCount;    /* the number of tracks (CdGetToc) */
static int D_800CC694 UNUSED;

/* Once a frame: watches the drive and runs the player's states (9: start
 * a track, 10 and 13: fade, 7: fade out and stop, 12 and 15: go on).
 * Each fade's step is subtracted in one statement, before the count goes
 * up: through a variable, or counted first, the registers differ. */
void CdDaUpdate(void) {
    u8 param[8];
    u8 result[8];
    int status;

    if (!gCdDaOn || gCdDaState == 11 || !gCdDaState) {
        return;
    }
    status = CD_sync(1, 0);
    if (status == 5) {
        gCdDaStatus = 8;
        if (CdShellOpen()) {
            gCdDaShellOpen = 1;
            if (gCdDaState == 11) {
                gCdDaState = 9;
            }
        } else {
            gCdDaShellOpen = 0;
        }
        return;
    }
    if (status != 2) {
        return;
    }
    if (gCdDaState == 9) {
        SET_CD_VOLUME(gCdDaVolume);
        param[0] = 3;
        CdControlB(0xE, param, result);
        CdControlF(3, (u8 *)&gCdDaToc[gCdDaTracks[gCdDaTrack]]);
        gCdDaState = 11;
    }
    if (gCdDaState == 10) {
        SET_CD_VOLUME(gCdDaFadeVolume >> 16);
        if (!(gCdDaFadeStep < gCdDaFadeSteps)) {
            CdControlF(9, 0);
            gCdDaState = 12;
        }
        gCdDaFadeVolume -= (gCdDaVolume << 16) / gCdDaFadeSteps;
        gCdDaFadeStep++;
    } else if (gCdDaState == 12) {
        SET_CD_VOLUME(gCdDaVolume);
        param[0] = 3;
        CdControlB(0xE, param, result);
        CdControlF(3, (u8 *)&gCdDaToc[gCdDaTracks[gCdDaTrack]]);
        gCdDaState = 11;
    }
    if (gCdDaState == 7) {
        if (gCdDaVolume) {
            SET_CD_VOLUME(gCdDaFadeVolume >> 16);
        }
        if (!(gCdDaFadeStep < gCdDaFadeSteps) || !gCdDaVolume) {
            param[0] = 0x80;
            CdControlB(0xE, param, result);
            CdControlF(9, 0);
            gCdDaState = 0;
        }
        gCdDaFadeVolume -= (gCdDaVolume << 16) / gCdDaFadeSteps;
        gCdDaFadeStep++;
    }
    if (gCdDaState == 13) {
        SET_CD_VOLUME(gCdDaFadeVolume >> 16);
        if (!(gCdDaFadeStep < gCdDaFadeSteps)) {
            CdControlF(9, 0);
            gCdDaState = 14;
        }
        gCdDaFadeVolume -= (gCdDaVolume << 16) / gCdDaFadeSteps;
        gCdDaFadeStep++;
    }
    if (gCdDaState == 15) {
        SET_CD_VOLUME(gCdDaVolume);
        CdControlF(3, 0);
        gCdDaState = 11;
    }
}

/* The drive's callback: notes errors and, at the end of a track, goes on
 * to the next one (or back to the first when looping). */
void CdDaReady(int status, u8 *result) {
    if (status == 5) {
        gCdDaStatus = 8;
        if (result[0] & 0x10) {
            gCdDaShellOpen = 1;
            if (gCdDaState == 11) {
                gCdDaState = 9;
            }
        } else {
            gCdDaShellOpen = 0;
        }
    }
    if (status == 4 && gCdDaState == 11) {
        gCdDaEndedFlag = 1;
        CdControlF(9, 0);
        if (gCdDaTrack < gCdDaTrackCount - 1) {
            gCdDaTrack++;
            gCdDaState = 9;
        } else {
            gCdDaTrack = 0;
            if (gCdDaLoop) {
                gCdDaState = 9;
            } else {
                gCdDaState = 0;
            }
        }
    }
}

int CdDaEnded(void) {
    return gCdDaEndedFlag;
}

/* The store stays out of the return's delay slot: the variable is
 * volatile. */
void CdDaSetEnded(int x) {
    gCdDaEndedFlag = x;
}

/* Plays count tracks of a list. */
int CdDaPlay(int *tracks, int count, int mode) {
    gCdDaTracks = tracks;
    gCdDaTrackCount = count;
    gCdDaTrack = 0;
    gCdDaLoop = mode & 0xFF;
    EnterCriticalSection();
    CdReadyCallback(CdDaReady);
    gCdDaFadeStep = 0;
    gCdDaFadeVolume = gCdDaVolume << 16;
    printf("Play DA\n");
    gCdDaEndedFlag = 0;
    if (mode & 0x100) {
        if (gCdDaState == 11) {
            gCdDaState = 10;
        } else {
            gCdDaState = 9;
        }
    } else {
        gCdDaState = 9;
    }
    ExitCriticalSection();
    return 1;
}

/* Stops playing, waiting for the drive if wait. */
int CdDaStop(int wait) {
    if (gCdDaState == 9 || gCdDaState == 10 || gCdDaState == 11 || gCdDaState == 12 ||
        gCdDaState == 14 || gCdDaState == 13 || gCdDaState == 15) {
        gCdDaFadeStep = 0;
        gCdDaState = 7;
        gCdDaFadeVolume = gCdDaVolume << 16;
        printf("Stop Play\n");
        if (wait) {
            printf("Stop Play W:%d\n", CdDaWait());
        }
        gCdDaEndedFlag = 1;
        EnterCriticalSection();
        CdReadyCallback(0);
        ExitCriticalSection();
        return 1;
    }
    printf("Stop Play E:\n");
    return 0;
}

/* Strings nothing in the executable uses (code compiled out, or in
 * another file): spelled out where they are. */
extern "C" const char gCdDaPausePlayMessage[] = "Pause Play\n";
extern "C" const char gCdDaUnpausePlayMessage[] = "UnPause Play\n";

/* Sets the CD volume. */
void CdDaSetVolume(int vol) {
    SET_CD_VOLUME(vol);
    gCdDaVolume = vol;
}

void CdDaSetFadeSteps(int n) {
    if (n > 0) {
        gCdDaFadeSteps = n;
    } else {
        gCdDaFadeSteps = 1;
    }
}

/* Polls the drive: restarts the track after an error, or once when it
 * reports it stopped. */
void CdDaPoll(void) {
    if (gCdDaStatus == 8) {
        CdDaRecover();
    } else if (CdShellOpen() && gCdDaShellOpen != 1) {
        CdDaRecover();
        gCdDaShellOpen = 1;
    } else {
        gCdDaShellOpen = 0;
    }
}

/* Waits, at most 600 frames, for the player to go idle; returns the
 * frames left, or -1 if a track changed meanwhile. */
int CdDaWait(void) {
    int a;
    int b;
    int n;

    EnterCriticalSection();
    a = gCdDaErrors;
    b = D_800B875C;
    ExitCriticalSection();
    n = 600;
    while (gCdDaState) {
        n--;
        CdDaPoll();
        if (gCdDaWaitCallback) {
            gCdDaWaitCallback(gCdDaWaitArg);
        }
        VSync(0);
        if (n <= 0) {
            break;
        }
    }
    if (a != gCdDaErrors || b != D_800B875C) {
        return -1;
    }
    return n;
}

/* Recovers from a drive error: resets it and restarts the track. */
void CdDaRecover(void) {
    printf("Error CD\n");
    CdInit();
    EnterCriticalSection();
    CdDaStart(gCdDaErrorCallback);
    ExitCriticalSection();
    CdDaReadToc();
    if (gCdDaErrorCallback) {
        gCdDaErrorCallback(8);
    }
    gCdDaStatus = 0;
    gCdDaErrors++;
}

/* Strings nothing in the executable uses (code compiled out, or in
 * another file): spelled out where they are. */
extern "C" const char gCdDaSetmodeErrorMessage[] = "CdlSetmode Error\n";
extern "C" const char gCdDaReadNErrorMessage[] = "CdlReadN Error\n";
extern "C" const char gCdDaReadyErrorMessage[] = "CdReady Error\n";
extern "C" const char gCdDaGetSectorErrorFormat[] = "CdGetSector Error %d/%d\n";
extern "C" const char gCdDaPauseErrorMessage[] = "CdlPause Error\n";

/* Reads the disc's table of contents. */
int CdDaReadToc(void) {
    return gCdDaTocCount = CdGetToc(gCdDaToc);
}

/* Sets the function called while waiting. */
void CdDaSetWaitCallback(void (*f)(int)) {
    gCdDaWaitCallback = f;
}

/* Starts playing, in stereo. */
void CdDaStart(void (*f)(int)) {
    CdlATV v;

    v.val0 = 0x80;
    v.val1 = 0;
    v.val2 = 0x80;
    v.val3 = 0;
    CdMix(&v);
    gCdDaErrorCallback = f;
    gCdDaOn = 1;
    gCdDaWaitCallback = 0;
}

/* Stops: pauses the drive and removes the CD interrupt's callback. */
void CdDaEnd(void) {
    gCdDaOn = 0;
    gCdDaErrorCallback = 0;
    CdControlB(9, 0, 0);
    EnterCriticalSection();
    InterruptCallback(2, 0);
    ExitCriticalSection();
}

/* CD audio in mono: each channel to both speakers. */
void CdDaMono(void) {
    CdlATV v;

    v.val0 = 0x80;
    v.val1 = 0x80;
    v.val2 = 0x80;
    v.val3 = 0x80;
    CdMix(&v);
}

/* CD audio in stereo: each channel to its own speaker. */
void CdDaStereo(void) {
    CdlATV v;

    v.val0 = 0x80;
    v.val1 = 0;
    v.val2 = 0x80;
    v.val3 = 0;
    CdMix(&v);
}
