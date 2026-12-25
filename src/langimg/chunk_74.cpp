#include "common.h"
#include "psyq.h"
#include "stdarg.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/keyseq.h"
#include "langimg/timer.h"
#include "langimg/archive.h"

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
void func_800A658C(u8 *base, u32 *r);
void func_800A6650(char *name);
void func_800156DC(void);
void func_8006C77C(void);
void func_800AEC38(void);
void func_800AADA4(void);
void FlushCache(void);
void func_800AEBF0(int a, int b);
void func_80015684(int a);
void func_8006C750(void);
int func_800A54F8(u8 *base, int *offs, int n);
// A name the module's imports are looked up by, and its value
struct Sym74 {
    char m_name[0x20];
    int m_20;
};
// Where a module's export goes: its address and its size
struct Exp74 {
    u8 **m_ptr;
    int *m_size;
};
extern char D_800C9F38[]; // the modules' magic
int bcmp(const void *a, const void *b, int n);
void *func_800B5730(void *p, int size);
int func_800A5530(char *name, u8 ***out, int n, Sym74 *syms, int nsyms, Exp74 *exps);
void func_800A63D4(void);
void func_800A63DC(void);
void func_800A67E8(int a);
int func_800A6818(void);
}

void func_800A54F0(void) {
}

/* Relocates: each offset's word gets the base added. */
int func_800A54F8(u8 *base, int *offs, int n) {
    int i;

    for (i = 0; i < n; i++) {
        *(int *)(base + *offs++) += (int)base;
    }
    return 1;
}

/* A module loaded and linked: its exports given out, its relocations done,
 * its imports looked up by name, and its entry points given out; 0 when any
 * of it fails. */
int func_800A5530(char *name, u8 ***out, int n, Sym74 *syms, int nsyms, Exp74 *exps) {
    int ok = 0;
    u8 *base = 0;
    int *p;
    int cnt, i;
    int nrel, nimp, nstr;
    int size;
    int *buf;
    int *rel, *imp;
    char *strs;
    int *ents;

    buf = (int *)LoadFile(name, 0, 0);
    if (buf && !bcmp(buf, D_800C9F38, 4)) {
        int e;

        base = (u8 *)(buf + 2);
        size = buf[1];
        p = (int *)(base + size);
        cnt = *p++;
        for (e = 0; e < cnt; e++) {
            *exps[e].m_ptr = base + *p++;
        }
        for (e = 0; e < cnt; e++) {
            *exps[e].m_size = *p++;
        }
        nrel = *p++;
        nimp = *p++;
        nstr = *p++;
        if (*p++ == n) {
            rel = p;
            imp = rel + nrel;
            strs = (char *)(imp + nimp);
            ents = (int *)(strs + nstr * 32);
            ok = (int)buf;
        }
    }
    if (ok) {
        func_800A54F8(base, rel, nrel);
        for (i = 0; i < nimp; i++) {
            int found = 0;
            int k = *(int *)(base + imp[i]);
            int j;

            for (j = 0; j < nsyms; j++) {
                if (!strcmp(strs + k * 32, syms[j].m_name)) {
                    found = 1;
                    *(int *)(base + imp[i]) = syms[j].m_20;
                    break;
                }
            }
            if (!found) {
                ok = 0;
                break;
            }
        }
        if (ok) {
            for (i = 0; i < n; i++) {
                if (ents[i] != -1) {
                    *out[i] = base + ents[i];
                } else {
                    *out[i] = 0;
                }
            }
            ok = (int)func_800B5730(buf, size + 8);
        }
    }
    return ok;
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
void func_800A658C(u8 *base, u32 *r) {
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
void func_800A6650(char *name) {
    u32 *ov;
    u8 *code;
    Display *g;

    func_800A22B0(1);
    ov = (u32 *)LoadFile(name, 0, 0);
    code = (u8 *)(ov + 2);
    g = gDisplayArr[0];
    func_800A658C(code, (u32 *)(code + (ov[0] >> 2 << 2)));
    func_800156DC();
    func_8006C77C();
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
    func_8006C750();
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

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74", func_800A6A4C);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74", func_800A6A98);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74", func_800A6BD8);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74", func_800A6D54);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74", func_800A6FA0);

INCLUDE_ASM("asm/langimg/nonmatchings/chunk_74", func_800A7034);
