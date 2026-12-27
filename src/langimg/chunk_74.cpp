#include "common.h"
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

void func_800A54F0(void) {
}

/* Relocates: each offset's word gets the base added. */
int SdfRelocate(u8 *base, int *offs, int n) {
    int i;

    for (i = 0; i < n; i++) {
        *(int *)(base + *offs++) += (int)base;
    }
    return 1;
}

/* A module loaded and linked: its exports given out, its relocations done,
 * its imports looked up by name, and its entry points given out; 0 when any
 * of it fails. */
int SdfLoad(char *name, void **out, int n, SdfClass *syms, int nsyms, SdfExport *exps, int unused) {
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
    if (buf && !bcmp(buf, "SDF0", 4)) {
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
        SdfRelocate(base, rel, nrel);
        for (i = 0; i < nimp; i++) {
            int found = 0;
            int k = *(int *)(base + imp[i]);
            int j;

            for (j = 0; j < nsyms; j++) {
                if (!strcmp(strs + k * 32, syms[j].m_name)) {
                    found = 1;
                    *(int *)(base + imp[i]) = syms[j].m_vtable;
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
                    *(u8 **)out[i] = base + ents[i];
                } else {
                    *(u8 **)out[i] = 0;
                }
            }
            ok = (int)func_800B5730(buf, size + 8);
        }
    }
    return ok;
}
