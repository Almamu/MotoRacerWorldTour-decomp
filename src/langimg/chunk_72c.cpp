#include "common.h"
#include "psyq.h"
#include "langimg/display.h"
#include "langimg/strutil.h"
#include "langimg/archive.h"
#include "langimg/memcard.h"

/* The memory cards, from CardSwOnIoe on: chunk_72 is cut on both sides of
 * CharToSjis (chunk_72b, docs/matching/issue-73-langimg-chunk72.md). */

extern "C" {

// A file's entry (24 bytes)
struct File72 {
    u8 m_00[0x10];
    int m_10;
    u8 m_14[4];
};

// A directory: its files
struct Dir72 {
    File72 *m_files;
};

// A position in a directory (20 bytes)
struct Pos72 {
    int m_file;
    int m_04;
    u8 m_08[0xC];
};

// An object of 0x4C bytes the cards set up
struct Obj4C {
    u8 m_00[0x4C];
};

// Two of them
struct Pair98 {
    Obj4C m_a, m_b;
};

// A card slot (8 bytes)
struct Slot72 {
    u8 m_00[2];
    s8 m_02; // a card in it
    u8 m_03[5];
};

// The cards' state (D_800D4898)
struct Card72 {
    u8 m_00[4];
    u8 m_04[0x3C];
    Pos72 m_pos[3]; // 0x40
    int m_cur;      // 0x7C
    u8 m_80[4];
    int m_84[11]; // flags
    u8 m_B0[0xA4C];
    Pair98 m_AFC[18];
    u8 m_15AC[4];
    Slot72 m_15B0[5];
    Obj4C m_15D8;
    u8 m_1624[4];
    int m_1628; // flags
    int m_162C;
    void *m_1630[11];
    u8 m_165C[0x38];
    int m_1694; // the file to start at
    u8 m_1698[0x10];
    int m_16A8; // the state
    u8 m_16AC[0x1C];
    int m_16C8;
    u8 m_16CC[0x20];
    int m_16EC;
    u8 m_16F0[0x10];
    int m_1700[5];
    int m_1714[5];
    int m_1728[2];
};

extern int D_800C9F34;
extern Dir72 *D_800C9EE8[]; // not one of the small globals
extern int D_800D4914[];    // not one of the small globals
extern Pos72 D_800D48D8[];
extern Card72 D_800D4898;
extern int D_800D4898_s asm("D_800D4898"); // the same, declared small (one `la` at its use)
void func_80015210(void);
void func_800152E4(void);
void func_80014CB8(void);
int _card_chan(void);
extern int D_800C9D60[];
extern int *D_800C9EEC[]; // an array: its address is taken apart (lui, then lw %lo)
extern char D_800BC88C[];
extern char D_800D4958[];

int TestEvent(int ev);
int CdInit(void);
void func_800A7660(int a);
void func_80015684(int a);
int func_800963E8(void);
int func_80015650(void);
struct Ent66 {
    int m_00, m_04, m_08;
};
Ent66 *func_80096240(int id);
extern int *D_800C9F30;
extern char *D_800CC030[];
extern char *
    D_800CBE84; // declared small: maspsx loads it with its own lui at each use (not one of this file's small globals)

int func_800A1C10(int a);
void func_800A1B54(void);
extern int D_800D4790[];
void func_800A0C58(void *p);
void func_800A0148(Obj4C *o);
void func_800A084C(Slot72 *s);
void qsort(void *base, int n, int size, int (*cmp)(int *, int *));

int func_800A1420(Card72 *c);
void func_800A15A0(void);
int func_800A1170(Card72 *c);
void func_800A12C4(Card72 *c);

int func_800A1110(Card72 *c);
void func_800A13C0(Card72 *c);
int DisableEvent(int ev);
int CloseEvent(int ev);
int printf(const char *fmt, ...);
void *malloc(unsigned int n);
// A work buffer (chunk_58's Buf58)
struct Buf72 {
    void *m_00;
    int m_04;
    int m_08;
};
extern char D_800C9F1C[]; // the default picture's name
Buf72 *func_80086E68(Buf72 *b);
void func_80086E7C(Buf72 *b, int f);
void func_80086F14(Buf72 *b, void *p, int n);
int func_80087468(Buf72 *b, void *img, int c, int d, int e, int f);
void func_80015678(void (*f)(void));
void func_800A1654(void);
void func_800A17EC(int x, char *name);
// A three-point Gouraud line (LINE_G3) as words
struct Line72 {
    u32 m_tag;
    u32 m_c0;
    u32 m_xy0;
    u32 m_c1;
    u32 m_xy1;
    u32 m_c2;
    u32 m_xy2;
};
extern int D_800C9F14;          // the spinner's size, 0 to 5
extern int D_800C9F18;          // its step
extern short gSinCosTable[][2]; // sines and cosines by angle (4.12)
void DrawPrim(void *p);
void *func_800B5730(void *p, int size);

void *__builtin_new(unsigned int n);
void func_8009793C(void);
void func_800A0CC4(Card72 *c);
void func_800AEBF0(int a, int b);
void func_800AFB8C(int a);
void func_800B0258(int a);
void func_800450C0(char *s, int a);
// It ends with func_80087A58's call, whose result it leaves in $v0
int func_80078C78(Display *o, int a, int b, int c, int e, int f, int g, int h, int i, ...);
extern s8 D_800C9D3C;
extern char D_800CABC0[];
int func_800A195C(void);

void func_800A1228(Card72 *c);
void func_800A1248(Card72 *c);
void func_800A1268(Card72 *c);
int func_800A1284(int *a, int *b);
void func_800A12A0(Card72 *c);
int func_800A138C(Card72 *c, int x);
Dir72 *func_800A14B8(int i);
Dir72 *func_800A14CC(void);
Pos72 *func_800A14E8(int i);
Pos72 *func_800A1504(void);
int func_800A1528(Dir72 *d, Pos72 *p);
int func_800A1558(void);
int func_800A158C(int *p);
void func_800A164C(int *p);
void func_800A1B4C(void);
void func_800A2290(void);
void func_800A22B0(void);
int func_800A22D0(void);
void func_800A22D8(void);
void func_800A22F8(int a);
}

void CardSwOnIoe(void) {
    int ch = _card_chan();

    gCardSwResult[0] = 0;
    gCardChan[0] = ch;
    gCardSwCounts[0]++;
}

void CardSwOnError(void) {
    int ch = _card_chan();

    gCardSwResult[0] = 1;
    gCardChan[0] = ch;
    gCardSwCounts[1]++;
}

void CardSwOnTimeout(void) {
    int ch = _card_chan();

    gCardSwResult[0] = 2;
    gCardChan[0] = ch;
    gCardSwCounts[2]++;
}

void CardSwOnNewCard(void) {
    int ch = _card_chan();

    gCardSwResult[0] = 3;
    gCardChan[0] = ch;
    gCardSwCounts[3]++;
}

void CardHwOnIoe(void) {
    int ch = _card_chan();

    gCardHwResult[0] = 0;
    gCardChan[0] = ch;
    gCardHwCounts[0]++;
}

void CardHwOnError(void) {
    int ch = _card_chan();

    gCardHwResult[0] = 1;
    gCardChan[0] = ch;
    gCardHwCounts[1]++;
}

void CardHwOnTimeout(void) {
    int ch = _card_chan();

    gCardHwResult[0] = 2;
    gCardChan[0] = ch;
    gCardHwCounts[2]++;
}

void CardHwOnNewCard(void) {
    int ch = _card_chan();

    gCardHwResult[0] = 3;
    gCardChan[0] = ch;
    gCardHwCounts[3]++;
}

/* The events' counts cleared. */
void CardEventsClear(void) {
    int i;

    for (i = 0; i < 4; i++) {
        gCardSwCounts[i] = gCardHwCounts[i] = 0;
    }
}

/* The card's events opened (their handlers above), then enabled. */
void CardEventsOpen(void) {
    EnterCriticalSection();
    gCardSwEvIoe[0] = OpenEvent(0xF4000001, 4, 0x1000, CardSwOnIoe);
    gCardSwEvError[0] = OpenEvent(0xF4000001, 0x8000, 0x1000, CardSwOnError);
    gCardSwEvTimeout[0] = OpenEvent(0xF4000001, 0x100, 0x1000, CardSwOnTimeout);
    gCardSwEvNewCard[0] = OpenEvent(0xF4000001, 0x2000, 0x1000, CardSwOnNewCard);
    gCardHwEvIoe[0] = OpenEvent(0xF0000011, 4, 0x1000, CardHwOnIoe);
    gCardHwEvError[0] = OpenEvent(0xF0000011, 0x8000, 0x1000, CardHwOnError);
    gCardHwEvTimeout[0] = OpenEvent(0xF0000011, 0x100, 0x1000, CardHwOnTimeout);
    gCardHwEvNewCard[0] = OpenEvent(0xF0000011, 0x2000, 0x1000, CardHwOnNewCard);
    ExitCriticalSection();
    EnableEvent(gCardSwEvIoe[0]);
    EnableEvent(gCardSwEvError[0]);
    EnableEvent(gCardSwEvTimeout[0]);
    EnableEvent(gCardSwEvNewCard[0]);
    EnableEvent(gCardHwEvIoe[0]);
    EnableEvent(gCardHwEvError[0]);
    EnableEvent(gCardHwEvTimeout[0]);
    EnableEvent(gCardHwEvNewCard[0]);
}

/* The card's events closed. */
void CardEventsClose(void) {
    DisableEvent(gCardSwEvIoe[0]);
    DisableEvent(gCardSwEvError[0]);
    DisableEvent(gCardSwEvTimeout[0]);
    DisableEvent(gCardSwEvNewCard[0]);
    DisableEvent(gCardHwEvIoe[0]);
    DisableEvent(gCardHwEvError[0]);
    DisableEvent(gCardHwEvTimeout[0]);
    DisableEvent(gCardHwEvNewCard[0]);
    EnterCriticalSection();
    CloseEvent(gCardSwEvIoe[0]);
    CloseEvent(gCardSwEvError[0]);
    CloseEvent(gCardSwEvTimeout[0]);
    CloseEvent(gCardSwEvNewCard[0]);
    CloseEvent(gCardHwEvIoe[0]);
    CloseEvent(gCardHwEvError[0]);
    CloseEvent(gCardHwEvTimeout[0]);
    CloseEvent(gCardHwEvNewCard[0]);
    ExitCriticalSection();
}

void CardSwReset(void) {
    TestEvent(gCardSwEvIoe[0]);
    TestEvent(gCardSwEvError[0]);
    TestEvent(gCardSwEvTimeout[0]);
    TestEvent(gCardSwEvNewCard[0]);
    gCardSwResult[0] = -1;
}

void CardHwReset(void) {
    TestEvent(gCardHwEvIoe[0]);
    TestEvent(gCardHwEvError[0]);
    TestEvent(gCardHwEvTimeout[0]);
    TestEvent(gCardHwEvNewCard[0]);
    gCardHwResult[0] = -1;
}

int CardSwResult(void) {
    return gCardSwResult[0];
}

int CardHwResult(void) {
    return gCardHwResult[0];
}

INCLUDE_RODATA("asm/langimg/nonmatchings/chunk_72c", D_800B7B60);

extern "C" {
extern char D_800B7B60[];
int sprintf(char *buf, const char *fmt, ...);
int open(char *name, int mode);
int close(int fd);
int lseek(int fd, int off, int whence);
int read(int fd, void *buf, int n);
}

/* A file read from card n, a sector of 0x800 bytes at a time, each ending
 * with the sum of what came before: flags 0 opens it and starts on the first
 * sector; flags 1 polls the sector's read, checks its sum, starts on the next
 * (or tries again up to four times) and gives the progress in thousandths.
 * Returns 0 while reading, 1 when done, 2, 4, 0x11 (a bad sum) or 7 (not
 * opened). */
int CardFileRead(int n, char *name, int *buf, int size, int flags) {
    char path[0x20];
    int r = 0;
    int *fd;
    u32 sum;

    sprintf(path, D_800B7B60, gCardNames[n], gCardPrefix[0], name);
    switch (flags & 0xF) {
    case 0:
        CardSwReset();
        CardHwReset();
        fd = gCardRdFd;
        if ((*fd = open(path, 0xC001)) >= 0) {
            int s = (size + 0x7FF) / 0x800;

            gCardRdLeft[0] = s;
            gCardRdBuf[0] = (u8 *)buf;
            gCardRdEvents[0] = s * 16;
            gCardRdPos[0] = 0;
            CardEventsClear();
            gCardSum[0] = 0;
            goto next;
        }
        r = 7;
        break;
    case 1:
        switch (gCardSwResult[0]) {
        case -1:
            r = 0;
            break;
        case 3:
            r = 4;
            break;
        case 1:
            r = 4;
            goto retry;
        case 2:
            r = 2;
            break;
        case 0: {
            sum = Crc32(gCardRdBuf[0], 0x7FC, gCardSum[0]);

            if (sum != *(u32 *)(gCardRdBuf[0] + 0x7FC)) {
                r = 0x11;
            retry:
                if (gCardRdTries[0]) {
                    gCardRdTries[0]--;
                    gCardRdEvents[0] += gCardHwCounts[0] - gCardRdStart[0];
                    goto again;
                }
            } else if (--gCardRdLeft[0]) {
                gCardSum[0] = sum;
                gCardRdBuf[0] += 0x7FC;
                gCardRdPos[0] += 0x800;
            next:
                gCardRdTries[0] = 4;
            again:
                CardSwReset();
                gCardRdStart[0] = gCardHwCounts[0];
                lseek(gCardRdFd[0], gCardRdPos[0], 0);
                r = 0;
                read(gCardRdFd[0], gCardRdBuf[0], 0x800);
            } else {
                r = 1;
            }
            break;
        }
        }
        if (buf) {
            *buf = gCardHwCounts[0] * 1000 / gCardRdEvents[0];
        }
        break;
    }
    if (r && r != 7) {
        close(gCardRdFd[0]);
    }
    return r;
}

extern "C" {
int write(int fd, void *buf, int n);
}

/* A file written to card n, 0x7FC bytes at a time, each block with the sum
 * of what came before and read back to check it: flags 0 opens it and starts
 * on the first block; flags 1 polls the write or the read, moves on (or
 * tries again up to four times) and gives the progress in thousandths.
 * Returns 0 while writing, 1 when done, 2, 4, 0x11 (a bad sum) or 7 (not
 * opened). */
int CardFileWrite(int n, char *path, u8 *hdr, int size, int flags) {
    u32 sum = 0;
    int r = 0;
    int *fd;

    switch (flags & 0xF) {
    case 0:
        CardSwReset();
        CardHwReset();
        fd = gCardWrFd;
        if ((*fd = open(path, 0xC003)) >= 0) {
            gCardWrSrc[0] = hdr;
            gCardWrPos[0] = 0;
            gCardWrLeft[0] = (size + 0x7F8) / 0x7FC;
            gCardWrEvents[0] = gCardWrLeft[0] * 33;
            CardEventsClear();
            gCardSum[0] = 0;
            goto next;
        }
        r = 7;
        break;
    case 1:
        switch (gCardSwResult[0]) {
        case -1:
            r = 0;
            break;
        case 3:
            r = 4;
            break;
        case 1:
            r = 4;
            goto retry;
        case 2:
            r = 2;
            break;
        case 0:
            if (!gCardWrCheck[0]) {
                gCardWrTries[0] = 4;
            reread:
                CardSwReset();
                gCardWrStart[0] = gCardHwCounts[0];
                lseek(gCardWrFd[0], gCardWrPos[0], 0);
                r = 0;
                read(gCardWrFd[0], gCardSlots[0][n].m_block.m_sector.m_data, 0x800);
                gCardWrCheck[0] = 1;
            } else {
                sum = Crc32(gCardSlots[0][n].m_block.m_sector.m_data, 0x7FC, gCardSum[0]);
                if (sum != gCardSlots[0][n].m_block.m_sector.m_sum) {
                    r = 0x11;
                retry:
                    if (gCardWrTries[0]) {
                        gCardWrTries[0]--;
                        if (gCardWrCheck[0]) {
                            gCardWrEvents[0] += gCardHwCounts[0] - gCardWrStart[0];
                            goto reread;
                        }
                        gCardWrEvents[0] += gCardHwCounts[0] - gCardWrStart[0];
                        goto rewrite;
                    }
                } else if (--gCardWrLeft[0]) {
                    gCardSum[0] = gCardSlots[0][n].m_block.m_sector.m_sum;
                    gCardWrSrc[0] += 0x7FC;
                    gCardWrPos[0] += 0x800;
                next:
                    gCardWrTries[0] = 4;
                    sum = Crc32(gCardWrSrc[0], 0x7FC, gCardSum[0]);
                rewrite: {
                    u32 *d = gCardSlots[0][n].m_block.m_sector.m_data;
                    u32 *s = (u32 *)gCardWrSrc[0];

                    gCardWrCheck[0] = 0;
                    do {
                        *d++ = *s++;
                    } while (d < &gCardSlots[0][n].m_block.m_sector.m_sum);
                }
                    r = 0;
                    gCardSlots[0][n].m_block.m_sector.m_sum = sum;
                    CardSwReset();
                    gCardWrStart[0] = gCardHwCounts[0];
                    lseek(gCardWrFd[0], gCardWrPos[0], 0);
                    write(gCardWrFd[0], gCardSlots[0][n].m_block.m_sector.m_data, 0x800);
                } else {
                    r = 1;
                }
            }
            break;
        }
        if (hdr) {
            *(int *)hdr = gCardHwCounts[0] * 1000 / gCardWrEvents[0];
        }
        break;
    }
    if (r && r != 7) {
        close(gCardWrFd[0]);
    }
    return r;
}
