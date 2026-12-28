/* libpress LIBPRESS.OBJ: the MDEC (DecDCTReset, DecDCTin, DecDCTout, ...),
 * its quantization and IDCT tables and the DMA and MDEC registers. The
 * executables have the functions they use, in the release's order
 * (DecDCTBufSize, which 4.7 has in an object of its own, after
 * DecDCTReset), and the release's data whole. The module that includes this
 * names the functions as its executable does (DecDCTReset, MDEC_reset, ...).
 *
 * Adapted from psy-q-decomp's src/press/libpress.c (VERSION 43)
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: only the functions the
 * executables have (no DecDCTGetEnv, DecDCTPutEnv, DecDCTinSync,
 * DecDCTinCallback), the types written with psyq.h's. */

#include "psyq.h"
#include "sdkpad.h"

int DMACallback(int dma, void (*func)());

void MDEC_reset(int option);
void MDEC_in(u_long *adr, u_long size);
void MDEC_out(u_long *adr, u_long size);
int MDEC_in_sync(void);
int MDEC_out_sync(void);
u_long MDEC_status(void);
int timeout(const char *funcName);

static u_long mdec_iq[] = {0x40000001, 0x13101002, 0x16161310, 0x16161616, 0x1B1A181A, 0x1A1A1B1B,
                           0x1B1B1A1A, 0x1D1D1D1B, 0x1D222222, 0x1B1B1D1D, 0x20201D1D, 0x26252222,
                           0x22232325, 0x28262623, 0x30302828, 0x38382E2E, 0x5345453A, 0x13101002,
                           0x16161310, 0x16161616, 0x1B1A181A, 0x1A1A1B1B, 0x1B1B1A1A, 0x1D1D1D1B,
                           0x1D222222, 0x1B1B1D1D, 0x20201D1D, 0x26252222, 0x22232325, 0x28262623,
                           0x30302828, 0x38382E2E, 0x5345453A};

static u_long mdec_coef[] = {0x60000000, 0x5A825A82, 0x5A825A82, 0x5A825A82, 0x5A825A82, 0x6A6D7D8A,
                             0x18F8471C, 0xB8E3E707, 0x82759592, 0x30FB7641, 0x89BECF04, 0xCF0489BE,
                             0x764130FB, 0xE7076A6D, 0xB8E38275, 0x7D8A471C, 0x959218F8, 0xA57D5A82,
                             0x5A82A57D, 0xA57D5A82, 0x5A82A57D, 0x8275471C, 0x6A6D18F8, 0xE7079592,
                             0xB8E37D8A, 0x89BE30FB, 0xCF047641, 0x7641CF04, 0x30FB89BE, 0xB8E318F8,
                             0x82756A6D, 0x95927D8A, 0xE707471C};

/* The release's stamp ("Ps", the library, the version and a date). */
static u_long __ps_libinfo__[2] __attribute__((unused)) = {LIBPRESS_LIBINFO};

void DecDCTReset(int option) {
    if (option == 0) {
        ResetCallback();
    }

    MDEC_reset(option);
}

int DecDCTBufSize(u_long *bs) {
    return *(u_short *)bs;
}

void DecDCTin(u_long *buf, int mode) {
    int new_var2;
    int var_v0;
    int var_v0_2;

    if (mode & 1) {
        var_v0 = (*buf) & 0xF7FFFFFF;
    } else {
        new_var2 = 0x08000000;
        var_v0 = 0x08000000;
        var_v0 = (*buf) | var_v0;
    }

    *buf = var_v0;
    var_v0 = 0x02000000;
    if (mode & 2) {
        new_var2 = var_v0;
        var_v0_2 = (*buf) | new_var2;
    } else {
        var_v0_2 = (*buf) & 0xFDFFFFFF;
    }

    *buf = var_v0_2;
    MDEC_in(buf, *(u_short *)buf);
}

void DecDCTout(u_long *buf, int size) {
    MDEC_out(buf, size);
}

int DecDCToutSync(int mode) {
    int result;

    if (mode == 0) {
        result = MDEC_out_sync();
    } else {
        result = (MDEC_status() >> 24) & 1;
    }
    return result;
}

int DecDCToutCallback(void (*func)()) {
    return DMACallback(1, func);
}

static volatile u_long *d0_madr = (u_long *)0x1F801080;
static volatile u_long *d0_bcr = (u_long *)0x1F801084;
static volatile u_long *d0_chcr = (u_long *)0x1F801088;
static volatile u_long *d1_madr = (u_long *)0x1F801090;
static volatile u_long *d1_bcr = (u_long *)0x1F801094;
static volatile u_long *d1_chcr = (u_long *)0x1F801098;
static volatile u_long d2_madr __attribute__((unused)) = 0x1F8010A0;
static volatile u_long d2_bcr __attribute__((unused)) = 0x1F8010A4;
static volatile u_long d2_chcr __attribute__((unused)) = 0x1F8010A8;
static volatile u_long d3_madr __attribute__((unused)) = 0x1F8010B0;
static volatile u_long d3_bcr __attribute__((unused)) = 0x1F8010B4;
static volatile u_long d3_chcr __attribute__((unused)) = 0x1F8010B8;
static volatile u_long *mdec0 = (u_long *)0x1F801820;
static volatile u_long *mdec1 = (u_long *)0x1F801824;
static volatile u_long *d_pcr = (u_long *)0x1F8010F0;

void MDEC_reset(int option) {
    switch (option) {
    case 0:
        *mdec1 = 0x80000000;
        *d0_chcr = 0;
        *d1_chcr = 0;
        *mdec1 = 0x60000000;
        MDEC_in(mdec_iq, 0x20);
        MDEC_in(mdec_coef, 0x20);
        return;
    case 1:
        *mdec1 = 0x80000000;
        *d0_chcr = 0;
        *d1_chcr = 0;
        *d1_chcr;
        *mdec1 = 0x60000000;
        return;
    default:
        printf("MDEC_rest:bad option(%d)\n", option);
        return;
    }
}

void MDEC_in(u_long *adr, u_long size) {
    MDEC_in_sync();
    *d_pcr |= 0x88;
    *d0_madr = (u_long)(adr + 1);
    *d0_bcr = ((size >> 5) << 0x10) | 0x20;
    *mdec0 = *adr;
    *d0_chcr = 0x01000201;
}

void MDEC_out(u_long *adr, u_long size) {
    MDEC_out_sync();
    *d_pcr |= 0x88;
    *d1_chcr = 0;
    *d1_madr = (u_long)adr;
    *d1_bcr = ((size >> 5) << 0x10) | 0x20;
    *d1_chcr = 0x01000200;
}

int MDEC_in_sync(void) {
    volatile int retries = 0x100000;

    if (*mdec1 & 0x20000000) {
        while (1) {
            if (--retries == -1) {
                timeout("MDEC_in_sync");
                return -1;
            }
            if (!(*mdec1 & 0x20000000)) {
                break;
            }
        }
    }

    return 0;
}

int MDEC_out_sync(void) {
    volatile int retries = 0x100000;

    while (*d1_chcr & 0x01000000) {
        if (--retries == -1) {
            timeout("MDEC_out_sync");
            return -1;
        }
    }

    return 0;
}

u_long MDEC_status(void) {
    return *mdec1;
}

int timeout(const char *funcName) {
    printf("%s timeout:\n", funcName);
    *mdec1 = 0x80000000;
    *d0_chcr = 0;
    *d1_chcr = 0;
    *d1_chcr;
    *mdec1 = 0x60000000;

    return 0;
}

/* The release's padding: its .text to 0x690 (the executables lack 0x184 bytes
 * of its functions), its .rodata to 0x50, its .data to 0x150. */
SDK_PAD(".text", 8);
SDK_PAD(".rodata", 7);
SDK_PAD(".data", 4);
