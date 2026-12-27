#include "common.h"
#include "match.h"
#include "psyq.h"
#include "stdarg.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/keyseq.h"
#include "langimg/timer.h"
#include "langimg/archive.h"
#include "langimg/sdf.h"

// Divisions with HI and LO driven by hand: the divide in one asm statement,
// each result moved out in its own, so GCC schedules other work between them
// and loads a constant divisor into a register for each (TimeSplit,
// IntToStr). A C division by a variable compiles to one insn, its
// quotient and remainder moved out together; by a constant, to a multiply.
#define DIVU74(a, b) __asm__ volatile("divu\t$0,%0,%1" : : "r"(a), "r"(b))
#define DIV74(a, b) __asm__ volatile("div\t$0,%0,%1" : : "r"(a), "r"(b))
#define MFLO74(x) __asm__ volatile("mflo %0" : "=r"(x))
#define MFHI74(x) __asm__ volatile("mfhi %0" : "=r"(x))

/* The timer: the clock, gTimer and its frames' times, up to TimerAcquire, the file's static
 * initializer (docs/source_files.md). Built with -G0, as the original was (no $gp in its code).
 * (docs/matching/issue-75-langimg-chunk74.md) */

extern "C" {

void __builtin_delete(void *p);
int func_800A22D0(int a);
int func_800A22B0(int a);
int func_800151F0(void);
void func_80015200(int a);

// Read as an array, as chunk_52 does: its address's high half built apart (lui, lw)
extern Display *gDisplayArr[] asm("gDisplay");
extern int D_800D6148[];
// Read as an array: its address's high half built apart (lui, lw)
extern int gSpeedUnitsArr[] asm("gSpeedUnits");
void func_800A2290(int *p, int a, int b);

void func_800A54F0(void);
void func_800A6788(int a, int b);
void *memset(void *d, int c, int n);
void func_800156DC(void);
void SfxQuit(void);
void func_800AEC38(void);
void func_800AADA4(void);
void FlushCache(void);
void func_800AEBF0(int a, int b);
void func_80015684(int a);
void SfxInit(void);
int bcmp(const void *a, const void *b, int n);
void *func_800B5730(void *p, int size);
void func_800A63D4(void);
void func_800A63DC(void);
void func_800A67E8(int a);
int func_800A6818(void);
}

Timer *TimerInit(Timer *o) {
    o->m_last = 0;
    o->m_elapsed = 1;
    o->m_08 = 1;
    o->m_gameTime = 0;
    o->m_prevGameTime = 0;
    o->m_runTime = 0;
    o->m_0C = 0;
    o->m_frameMs = 0;
    o->m_rawMs = 0;
    o->m_frameRate = 0;
    o->m_fps = 0;
    o->m_avgFps = 0;
    o->m_nowWord &= 0xC0000000;
    o->m_histPos = 0;
    o->m_nowWord |= 0x40000000;
    memset(o->m_hist, 0, sizeof(o->m_hist));
    o->m_first = 1;
    o->m_restart = 1;
    o->m_pause = 0;
    o->m_paused = 0;
    o->m_frames = 0;
    return o;
}

void TimerDelete(void *p, int flags) {
    if (flags & 1) {
        __builtin_delete(p);
    }
}

int ClockUpdate(void) {
    int t = gDisplayArr[0]->m_frameLen;

    if (t) {
        gClockMs[0] += t * 64 / 1000;
    }
    return gClockMs[0];
}

void TimerReset(Timer *o) {
    int i;

    o->m_restart = 1;
    o->m_prevGameTime = 0;
    o->m_gameTime = 0;
    o->m_histPos = 0;
    o->m_08 = 1;
    o->m_0C = 0;
    for (i = 0; i < 4; i++) {
        o->m_hist[i] = 0x23;
    }
    o->m_frames = 0;
}

void TimerStart(Timer *o) {
    int e;
    int r;

    o->m_nowWord = (o->m_nowWord & 0xC0000000) | (ClockUpdate() & 0x3FFFFFFF);
    o->m_last = o->m_now.m_t - 0x23;
    e = o->m_now.m_t - o->m_last;
    if (e > 0) {
        r = e > 0x7FFFFFFF ? 0x7FFFFFFF : e;
    } else {
        r = 1;
    }
    o->m_elapsed = r;
    o->m_runTime = 0;
}

void TimerUpdate(Timer *o) {
    int e;
    int r;
    int i;
    int *q;

    o->m_paused = o->m_pause;
    if (o->m_togglePause) {
        TimerTogglePause(o);
        o->m_togglePause = 0;
    }
    if (o->m_first) {
        o->m_nowWord = (o->m_nowWord & 0xC0000000) | (ClockUpdate() & 0x3FFFFFFF);
        o->m_last = o->m_now.m_t - 0x23;
    } else {
        o->m_last = o->m_now.m_t;
        o->m_nowWord = (o->m_nowWord & 0xC0000000) | (ClockUpdate() & 0x3FFFFFFF);
    }
    e = o->m_now.m_t - o->m_last;
    if (e > 0) {
        r = e > 0x7FFFFFFF ? 0x7FFFFFFF : e;
    } else {
        r = 1;
    }
    o->m_elapsed = r;
    if (!o->m_paused) {
        o->m_runTime += r;
    }
    o->m_frameMs = o->m_elapsed;
    if (o->m_gameTime && !o->m_first) {
        o->m_08 = 0;
        o->m_0C = 0;
    }
    q = o->m_hist;
    *(int *)((u8 *)q + (o->m_histPos << 2)) = o->m_elapsed;
    if (++o->m_histPos >= 4) {
        o->m_histPos = 0;
    }
    o->m_avgFps = 0;
    for (i = 0; i < 4; i++) {
        o->m_avgFps += q[i];
    }
    if (o->m_avgFps) {
        o->m_avgFps = 0xFA00000 / o->m_avgFps;
    } else {
        o->m_avgFps = 999;
    }
    o->m_first = 0;
    o->m_fps = 0x3E80000 / o->m_elapsed;
}

/* The frame's time: its length (20 to 66, or n), and the running total. */
void TimerEndFrame(Timer *o, int n) {
    if (!o->m_paused) {
        o->m_frames++;
        if (o->m_restart) {
            o->m_frameMs = 0x23;
            o->m_rawMs = 0x23;
        } else {
            o->m_frameMs = o->m_elapsed;
            o->m_rawMs = o->m_now.m_t - o->m_last;
        }
        if (n >= 0) {
            o->m_frameMs = n;
            o->m_rawMs = n;
        }
        if (o->m_frameMs > 0x42) {
            o->m_frameMs = 0x42;
        }
        if (o->m_frameMs < 0x14) {
            o->m_frameMs = 0x14;
        }
        o->m_frameRate = 0x3E8000 / o->m_frameMs;
    } else {
        o->m_frameMs = 0;
        o->m_rawMs = 0;
        o->m_frameRate = 0;
    }
    if (o->m_restart) {
        o->m_prevGameTime = 0;
        o->m_gameTime = 0;
        o->m_restart = 0;
    } else {
        o->m_prevGameTime = o->m_gameTime;
        o->m_gameTime += o->m_frameMs;
    }
    o->m_08 = 1;
    o->m_0C = 1;
}

void TimerTogglePause(Timer *o) {
    o->m_pause = !o->m_paused;
}

/* Milliseconds as minutes, seconds and hundredths; 0 for -1. */
int TimeSplit(u32 ms, int *m, int *sec, int *cs) {
    u32 k;

    if (ms != (u32)-1) {
        u32 r;

        DIVU74(ms, 60000);
        MFLO74(k);
        *m = k;
        MFHI74(ms);
        DIVU74(ms, 1000);
        MFLO74(k);
        *sec = k;
        MFHI74(r);
        *cs = r / 10;
        return 1;
    }
    return 0;
}

void TimerRelease(void) {
    if (--gTimerRefs[0] == 0) {
        TimerDelete(&gTimer, 2);
    }
}

void TimerAcquire(void) {
    if (++gTimerRefs[0] == 1) {
        TimerInit(&gTimer);
    }
}

/* The file's data, .data before the libraries' (0x800BC938), and its uninitialized globals, .bss
 * (0x800D60E0), in this order (docs/data_map.md, ".bss"). The names other chunks read gTimer's
 * fields by are second names. */
extern "C" {
/* timer.h: the clock (chunk_74) */
int gClockMs_def[1] asm("gClockMs") = {0};

int gTimerRefs_def asm("gTimerRefs"); // gTimer's users (TimerAcquire)
Timer gTimer_def asm("gTimer");
}
__asm__(".globl gTimerRunTime, gTimerGameTime, gTimerFrameMs, gTimerFrames, gTimerFps, gTimerNow, "
        "gTimerElapsed, gTimerRawMs, gTimerFrameRate, gTimerPaused");
SECOND_NAME("gTimerRunTime", "gTimer + 0x4");
SECOND_NAME("gTimerGameTime", "gTimer + 0x14");
SECOND_NAME("gTimerFrameMs", "gTimer + 0x18");
SECOND_NAME("gTimerFrames", "gTimer + 0x1C");
SECOND_NAME("gTimerFps", "gTimer + 0x20");
SECOND_NAME("gTimerNow", "gTimer + 0x3C");
SECOND_NAME("gTimerElapsed", "gTimer + 0x40");
SECOND_NAME("gTimerRawMs", "gTimer + 0x44");
SECOND_NAME("gTimerFrameRate", "gTimer + 0x48");
SECOND_NAME("gTimerPaused", "gTimer + 0x54");
