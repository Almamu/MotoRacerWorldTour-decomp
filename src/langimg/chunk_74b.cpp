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

/* Small helpers: strings, relocations, a global object (docs/matching/issue-75-langimg-chunk74.md) */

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

// The game's printf, empty: the libraries' messages and the game's own go nowhere
int printf(const char *fmt, ...) {
}

/* A time as "mm : ss : cc", leaving out the minutes (flag 4), the seconds
 * (flag 2) or the hundredths (flag 1) when they're 0. */
char *TimeToStr(char *d, u32 ms, int flags) {
    int m;
    int sec;
    int cs;

    if (!TimeSplit(ms, &m, &sec, &cs)) {
        return d;
    }
    if (m > 0 || !(flags & 4)) {
        d = IntToStrPad(d, m, 2, '0');
        *d++ = ' ';
        *d++ = ':';
        *d++ = ' ';
    }
    if (sec > 0 || !(flags & 2)) {
        d = IntToStrPad(d, sec, 2, '0');
        *d++ = ' ';
        *d++ = ':';
        *d++ = ' ';
    }
    if (cs > 0 || !(flags & 1)) {
        d = IntToStrPad(d, cs, 2, '0');
    }
    return d;
}

/* A time as "m : ss", leaving out the minutes (flag 2) or the seconds
 * (flag 1) when they're 0. */
char *TimeToStrMinSec(char *d, u32 ms, int flags) {
    int m;
    int sec;
    int cs;

    if (!TimeSplit(ms, &m, &sec, &cs)) {
        return d;
    }
    if (m > 0 || !(flags & 2)) {
        d = IntToStr(d, m);
        *d++ = ' ';
        *d++ = ':';
        *d++ = ' ';
    }
    if (sec > 0 || !(flags & 1)) {
        d = IntToStrPad(d, sec, 2, '0');
    }
    return d;
}

/* The number's digits, then a 0; returns the 0's address. */
char *IntToStr(char *d, int v) {
    char buf[16];
    int i = 15;
    char *p = &buf[15];
    int q;

    do {
        int r;

        DIV74(v, 10);
        MFLO74(q);
        v = q;
        MFHI74(r);
        *p-- = r + '0';
    } while (--i && q);
    i = 15 - i;
    do {
        *d++ = *++p;
    } while (--i);
    *d = 0;
    return d;
}

/* The number's digits, padded on the left to width with pad. */
char *IntToStrPad(char *d, int v, int width, int pad) {
    char buf[32];
    int i = 31;
    char *p = &buf[31];
    int q;

    if (width > i) {
        width = i;
    }
    do {
        int r;

        DIV74(v, 10);
        MFLO74(q);
        v = q;
        MFHI74(r);
        *p-- = r + '0';
        width--;
    } while (--i && q);
    if (width > 0) {
        do {
            *p-- = pad;
            if (!--i) {
                break;
            }
        } while (--width);
    }
    i = 31 - i;
    do {
        *d++ = *++p;
    } while (--i);
    *d = 0;
    return d;
}

/* stricmp */
/* stricmp */
int stricmp(const char *a, const char *b) {
    const u8 *p = (const u8 *)a;
    const u8 *x;
    const u8 *y;
    u32 c;

    do {
        c = *p++;
        x = &gCaseFold[c];
        y = &gCaseFold[*(const u8 *)b++];
        if (*x != *y) {
            return *x - *y;
        }
    } while (c);
    return 0;
}

/* strnicmp */
/* strnicmp */
/* strnicmp */
/* strnicmp */
/* strnicmp */
int strnicmp(const char *a, const char *b, int n) {
    const u8 *p = (const u8 *)a;
    const u8 *x;
    const u8 *y;
    short c;

    if (n)
        do {
            c = *p++;
            x = &gCaseFold[c];
            y = &gCaseFold[*(const u8 *)b++];
            if (*x != *y) {
                return *x - *y;
            }
            if (!c) {
                return 0;
            }
        } while (--n);
    return 0;
}

/* A small vsprintf: %d and %s, with a width (digits or *) and 0 to pad
 * with zeroes. Returns the length. The digits go through DIV74 (a constant
 * divisor, reloaded into $s0 each time). */
int StrFormatV(char *dst, const char *format, va_list ap) {
    s8 *d = (s8 *)dst;
    s8 *fmt = (s8 *)format;
    s8 *start = d;
    s8 buf[16];
    s8 *p;
    s8 *str;
    s8 c;
    int pad;
    int skip;
    int w;
    int n;
    int i;

    c = *fmt++;
    while (c) {
        pad = ' ';
        if (c == '%') {
            skip = 1;
            if (*fmt == '0') {
                pad = '0';
            } else {
                skip = 0;
            }
            fmt += skip;
            c = *fmt;
            w = 0;
            if (c == '*') {
                w = va_arg(ap, int);
                skip = 1;
            } else {
                while (c >= '0' && c <= '9') {
                    fmt++;
                    w = w * 10 + c - '0';
                    c = *fmt;
                }
                skip = 1;
            }
            switch (c) {
            case 'd':
                i = 0;
                n = va_arg(ap, int);
                if (n < 0) {
                    *d++ = '-';
                    n = -n;
                }
                buf[0] = 0;
                p = &buf[1];
                do {
                    int r;

                    DIV74(n, 10);
                    MFHI74(r);
                    *p++ = r + '0';
                    MFLO74(n);
                    i++;
                } while (n);
                for (n = w - i; n > 0; n--) {
                    *d++ = pad;
                }
                for (p--; *p; p--) {
                    *d++ = *p;
                }
                break;
            case 's':
                str = va_arg(ap, s8 *);
                while (*str) {
                    *d++ = *str++;
                }
                break;
            default:
                skip = 0;
                break;
            }
            fmt += skip;
        } else {
            *d++ = c;
        }
        c = *fmt++;
    }
    *d = 0;
    return d - start;
}

/* strupr */
char *strupr(char *s) {
    s8 *p;

    for (p = (s8 *)s; *p; p++) {
        u8 c = *p;

        if (c >= 'a' && c <= 'z') {
            *p = c - 0x20;
        }
    }
    return s;
}

/* strlwr */
char *strlwr(char *s) {
    s8 *p;

    for (p = (s8 *)s; *p; p++) {
        u8 c = *p;

        if (c >= 'A' && c <= 'Z') {
            *p = c + 0x20;
        }
    }
    return s;
}

void func_800A63D4(void) {
}

void func_800A63DC(void) {
}

u16 Swap16(u16 x) {
    return (x >> 8) | (x << 8);
}

/* The CRC table copied to the scratchpad (0x1F800000), which gCrcTable then
 * points at, unless the stack (a local's address) is at 0x1800xxxx. */
void CrcTableToScratchpad(void) {
    int here;

    if (((int)&here >> 16) != 0x1800) {
        u32 *s = (u32 *)gCrcTableData;
        u32 *d = (u32 *)0x1F800000;
        int i;

        gCrcTable[0] = d;
        for (i = 255; i != -1; i--) {
            *d++ = *s++;
        }
    }
}

void CrcTableReset(void) {
    gCrcTable[0] = (u32 *)gCrcTableData;
}

/* CRC-32 of n bytes, through the table gCrcTable points at. */
u32 Crc32(const void *src, int n, u32 crc) {
    u8 *p = (u8 *)src;
    u32 *t = gCrcTable[0];
    int r = (u32)p & 3;
    int k;
    int w;

    if (r) {
        k = 4 - r;
        while (n) {
            if (!k) {
                break;
            }
            k--;
            crc = t[(*p++ ^ crc) & 0xFF] ^ (crc >> 8);
            n--;
        }
    }
    k = n & 3;
    n >>= 2;
    while (n) {
        w = *(int *)p;
        p += 4;
        n--;
        crc = t[(crc ^ w) & 0xFF] ^ (crc >> 8);
        w >>= 8;
        crc = t[(crc ^ w) & 0xFF] ^ (crc >> 8);
        w >>= 8;
        crc = t[(crc ^ w) & 0xFF] ^ (crc >> 8);
        w >>= 8;
        crc = t[(crc ^ w) & 0xFF] ^ (crc >> 8);
    }
    if (k) {
        w = *(int *)p;
        do {
            crc = t[(crc ^ w) & 0xFF] ^ (crc >> 8);
            w >>= 8;
        } while (--k);
    }
    return crc;
}

/* Relocates code: each entry an offset and its type (a word, a hi16, a
 * lo16, a jump's target), -1 at the end. */
/* Relocates code: each entry an offset and its type (a word, a hi16, a
 * lo16, a jump's target), -1 at the end. */
/* Relocates code: each entry an offset and its type (a word, a hi16, a
 * lo16, a jump's target), -1 at the end. */
void DxrRelocate(u8 *base, u32 *r) {
    u32 e = *r;
    u32 t;

    if (e == (u32)-1) {
        return;
    }
    do {
        u8 *p = base + (e & ~3);

        r++;
        switch (e & 3) {
        case 0:
            *(u32 *)p += (u32)base;
            break;
        case 1:
            *(u16 *)p = ((u32)base + *r++ + 0x8000) >> 16;
            break;
        case 2:
            *(u16 *)p += (u32)base;
            break;
        case 3:
            *(u32 *)p += ((u32)base << 4) >> 6;
            break;
        }
        t = *r;
        e = t;
    } while (t != (u32)-1);
}

/* Loads an overlay, relocates it and runs it, then resets the system. */
void DxrRun(char *name) {
    u32 *ov;
    u8 *code;
    Display *g;

    func_800A22B0(1);
    ov = (u32 *)LoadFile(name, 0, 0);
    code = (u8 *)(ov + 2);
    g = gDisplayArr[0];
    DxrRelocate(code, (u32 *)(code + (ov[0] >> 2 << 2)));
    func_800156DC();
    SfxQuit();
    func_800AEC38();
    DisplayClearCallbacks(g);
    func_800AADA4();
    FlushCache();
    ((void (*)(void))ov[2])();
    ResetCallback();
    ResetGraph(3);
    DisplaySetCallbacks(g);
    if (ov) {
        free(ov);
    }
    func_800AEBF0(0, 2);
    CdInit();
    func_80015684(0);
    SetDispMask(0);
    ((int (*)(void *))g->m_vt[8].m_func)((char *)g + g->m_vt[8].m_delta);
    ((int (*)(void *, int))g->m_vt[4].m_func)((char *)g + g->m_vt[4].m_delta, 0);
    SetDispMask(1);
    SfxInit();
}

void func_800A6788(int a, int b) {
    func_800A22D0(2);
    func_800A22B0(0);
    D_800D6148[0] = a + 1;
    func_800A2290(D_800D6148, 1, b ? 0x101 : 0);
}

void func_800A67E8(int a) {
    func_800A22D0(2);
    func_800A22B0(a);
}

int func_800A6818(void) {
    int r = func_800151F0();

    if (r) {
        func_80015200(0);
    }
    return r;
}

int SpeedInUnits(int x) {
    if (gSpeedUnitsArr[0]) {
        return x * 36 / 0xA000;
    }
    return x * 85 / 0x26000;
}

/* Feeds a key to n sequences; returns the longest one completed's value, or
 * -1. */
// (s[i] indexed: the loop pass keeps a pointer to each field, as the
// original; c reused for the advanced step)
int KeySeqFeed(int key, KeySeq *s, int n, int unused) {
    int r = -1;
    int best = 0;
    int i;
    int p;
    int c;

    if (!s) {
        return -1;
    }
    if (n <= 0) {
        return -1;
    }
    for (i = 0; i < n; i++) {
        p = s[i].m_pos;
        if (p > 8) {
            s[i].m_pos = 0;
            p = 0;
        }
        if (p < 0) {
            s[i].m_pos = 0;
            p = 0;
        }
        c = s[i].m_keys[p];
        if (!c) {
            continue;
        }
        if (p) {
            s[i].m_time++;
        }
        if (key) {
            if (c == key) {
                if (!s[i].m_held) {
                    c = s[i].m_pos + 1;
                    s[i].m_pos = c;
                    s[i].m_time = 0;
                    s[i].m_held = 1;
                    if (!s[i].m_keys[c]) {
                        if (best < c) {
                            r = s[i].m_value;
                            best = c;
                        }
                        s[i].m_pos = 0;
                    }
                }
            } else if (s[i].m_pos <= 0 || s[i].m_keys[s[i].m_pos - 1] != key) {
                s[i].m_pos = 0;
                s[i].m_held = 0;
                s[i].m_time = 0;
            }
        } else {
            s[i].m_held = 0;
        }
        if (s[i].m_pos && s[i].m_time > 60) {
            s[i].m_pos = 0;
            s[i].m_time = 0;
            s[i].m_held = 0;
        }
    }
    return r;
}

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74b", func_800A6A4C);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74b", func_800A6A98);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74b", func_800A6BD8);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74b", func_800A6D54);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74b", func_800A6FA0);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74b", func_800A7034);

/* The timer's file and the rest of this chunk, built with -G0 as the original
 * was (no $gp in their code): their initialized data .data before the
 * libraries' (0x800BC938), their uninitialized globals .bss (0x800D60E0), in
 * this order (docs/data_map.md, ".bss"). The names other chunks read gTimer's
 * fields by are second names. */
extern "C" {
/* timer.h: the clock (chunk_74) */
int gClockMs_def[1] asm("gClockMs") = {0};

/* strutil.h (chunk_74): each character's folded case */
unsigned char gCaseFold_def[256] asm("gCaseFold") = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
    0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x9B, 0x9C, 0x9D, 0x9E, 0x9F,
    0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF,
    0xB0, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
    0xC0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF,
    0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF,
};
/* The CRC-32 table */
unsigned int gCrcTableData_def[256] asm("gCrcTableData") = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988, 0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172, 0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924, 0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E, 0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0, 0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A, 0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC, 0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252, 0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60, 0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236, 0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04, 0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A, 0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38, 0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E, 0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C, 0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2, 0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0, 0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6, 0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94, 0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};
/* The table in use: gCrcTableData, or its copy in the scratchpad */
unsigned int *gCrcTable_def[1] asm("gCrcTable") = {gCrcTableData_def};
unsigned int D_800BCE40_def asm("D_800BCE40") = 0xEF5E4084;

/* chunk_74 */
unsigned char D_800BCE44_def[0xD8] asm("D_800BCE44") = {
    0x07, 0x01, 0x06, 0x01, 0x01, 0x02, 0x05, 0x01, 0x02, 0x02, 0x09, 0x01, 0x00, 0x04, 0x08, 0x01,
    0x10, 0x01, 0x05, 0x02, 0x00, 0x07, 0x02, 0x03, 0x01, 0x04, 0x0F, 0x01, 0x0E, 0x01, 0x04, 0x02,
    0x00, 0x0B, 0x08, 0x02, 0x04, 0x03, 0x00, 0x0A, 0x02, 0x04, 0x07, 0x02, 0x15, 0x01, 0x14, 0x01,
    0x00, 0x09, 0x13, 0x01, 0x12, 0x01, 0x01, 0x05, 0x03, 0x03, 0x00, 0x08, 0x06, 0x02, 0x11, 0x01,
    0x0A, 0x02, 0x09, 0x02, 0x05, 0x03, 0x03, 0x04, 0x02, 0x05, 0x01, 0x07, 0x01, 0x06, 0x00, 0x0F,
    0x00, 0x0E, 0x00, 0x0D, 0x00, 0x0C, 0x1A, 0x01, 0x19, 0x01, 0x18, 0x01, 0x17, 0x01, 0x16, 0x01,
    0x00, 0x1F, 0x00, 0x1E, 0x00, 0x1D, 0x00, 0x1C, 0x00, 0x1B, 0x00, 0x1A, 0x00, 0x19, 0x00, 0x18,
    0x00, 0x17, 0x00, 0x16, 0x00, 0x15, 0x00, 0x14, 0x00, 0x13, 0x00, 0x12, 0x00, 0x11, 0x00, 0x10,
    0x00, 0x28, 0x00, 0x27, 0x00, 0x26, 0x00, 0x25, 0x00, 0x24, 0x00, 0x23, 0x00, 0x22, 0x00, 0x21,
    0x00, 0x20, 0x01, 0x0E, 0x01, 0x0D, 0x01, 0x0C, 0x01, 0x0B, 0x01, 0x0A, 0x01, 0x09, 0x01, 0x08,
    0x01, 0x12, 0x01, 0x11, 0x01, 0x10, 0x01, 0x0F, 0x06, 0x03, 0x10, 0x02, 0x0F, 0x02, 0x0E, 0x02,
    0x0D, 0x02, 0x0C, 0x02, 0x0B, 0x02, 0x1F, 0x01, 0x1E, 0x01, 0x1D, 0x01, 0x1C, 0x01, 0x1B, 0x01,
    0x0D, 0x01, 0x00, 0x06, 0x0C, 0x01, 0x0B, 0x01, 0x03, 0x02, 0x01, 0x03, 0x00, 0x05, 0x0A, 0x01,
    0x00, 0x03, 0x04, 0x01, 0x03, 0x01, 0x00, 0x00,
};
int D_800BCF1C_def asm("D_800BCF1C") = 0x00FFFFFF;
int D_800BCF20_def[13] asm("D_800BCF20") = {0};

/* spadstack.h: $sp while on the scratchpad's stack; the second word, an
 * address inside func_800A6FA0, isn't read */
int D_800BCF54_def[2] asm("D_800BCF54") = {2, 0x800A6FD4};

int gTimerRefs_def asm("gTimerRefs"); // gTimer's users (TimerAcquire)
Timer gTimer_def asm("gTimer");
int D_800D6148_def[2] asm("D_800D6148");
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
