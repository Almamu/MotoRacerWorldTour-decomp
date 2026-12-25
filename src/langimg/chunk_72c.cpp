#include "common.h"
#include "psyq.h"

/* The memory cards, from func_800A2490 on: chunk_72 is cut on both sides of
 * func_800A2380 (chunk_72b, docs/matching/issue-73-langimg-chunk72.md). */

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

// Something with a count at 6
struct Item72 {
    u8 m_00[6];
    u16 m_06;
};

extern int D_800B887C[]; // not one of the small globals
extern int D_800C9F34;
extern volatile int D_800D6094[]; // not one of the small globals
extern volatile int D_800D60C0[]; // not one of the small globals
extern Dir72 *D_800C9EE8[];       // not one of the small globals
extern int D_800D4914[];          // not one of the small globals
extern Pos72 D_800D48D8[];
extern Card72 D_800D4898;
extern int D_800D4898_s asm("D_800D4898"); // the same, declared small (one `la` at its use)
void func_80015210(void);
void func_800152E4(void);
void func_80014CB8(void);
int _card_chan(void);
extern int D_800D6070[];
extern volatile int D_800D60A0[]; // the events counted, by kind
extern volatile int D_800D60C8[];
extern int D_800C9D60[];
extern int *D_800C9EEC[]; // an array: its address is taken apart (lui, then lw %lo)
extern char D_800BC88C[];
extern char D_800D4958[];
// A block's header: its CRC, its size
struct Blk72 {
    u32 m_crc;
    int m_size;
    CdlLOC m_loc;
    u32 m_hash; // its name's
};

// A pack: its blocks' count, flags, the blocks' size, the blocks from 0x10
struct Pack72 {
    u32 m_count;
    u16 m_flags; // 8: sorted by hash
    u16 m_size;
};

// A file's header: its entries' count, then the entries from 0x18
struct Hdr72 {
    u32 m_count;
    int m_04;
    int m_08;
};

Blk72 *func_800A1EFC(Pack72 *h, char *name);
void *func_800A2148(Pack72 *h, Blk72 *b, void *buf, int *out);
int TestEvent(int ev);
extern int D_800D6074[], D_800D6078[], D_800D607C[], D_800D6080[], D_800D6084[], D_800D6088[];
extern int D_800D60B0[], D_800D60B8[]; // the card's events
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

void func_800A29E0(void);
void func_800A2A40(void);
int func_800A1C10(int a);
void func_800A1B54(void);
void func_800A2304(u8 *d, u32 c, int n);
CdlFILE *func_800A1C74(CdlFILE *fp, char *name);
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
void *func_800A2234(Pack72 *h, char *name, void *buf, int *out);
int DisableEvent(int ev);
int CloseEvent(int ev);
int func_800A5DA4(const char *fmt, ...);
// A range of characters with glyphs: its first glyph, its first character
struct Range72 {
    u16 m_glyph;
    u16 m_char;
};
extern Range72 D_800BC8BC[];
extern u16 D_800BC8C8[]; // the punctuation's glyphs
void func_800A63FC(void);
u32 func_800A645C(void *p, int n, int a);
void func_800A6448(void);
void *func_800A1CF8(int mode, CdlLOC *loc, int size, void *buf);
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
void *func_800A06AC(char *name, void *buf, int *size);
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
typedef void (*Hook72)(void *p);
extern Hook72 *D_800D6000[]; // a hook on what's read (unsized: GCC builds its address)

void func_800A28B8(void);
int func_800A2380(int ch);
Hdr72 *func_800A207C(char *name, void *buf);
void func_800A2490(void);
void func_800A24CC(void);
void func_800A2510(void);
void func_800A2554(void);
void func_800A2598(void);
void func_800A25D4(void);
void func_800A2618(void);
void func_800A265C(void);
void func_800A26A0(void);
void func_800A26DC(void);
// The display (chunk_51's A51): its sizes at 0xC and 0x10
struct Disp72 {
    u8 m_00[0xC];
    int m_0C, m_10;
};
// chunk_51's G51
struct Gfx72 {
    u8 m_00[4];
    Disp72 *m_04;
};
void *__builtin_new(unsigned int n);
void func_8009793C(void);
void func_800A0CC4(Card72 *c);
void func_800AEBF0(int a, int b);
void func_800AFB8C(int a);
void func_800B0258(int a);
void func_800450C0(char *s, int a);
Gfx72 *func_80078DA8(Gfx72 *g, int a, int b, int c, int d, int e);
int func_80078F5C(int *t, Gfx72 *g);
// It ends with func_80087A58's call, whose result it leaves in $v0
int func_80078C78(Disp72 *o, int a, int b, int c, int e, int f, int g, int h, int i, ...);
void func_800A0680(void);
extern s8 D_800C9D3C;
extern char D_800CABC0[];
extern int D_800CBC94[];
extern Disp72 *D_800C886C;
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
void func_800A1BD0(void);
void func_800A1BE0(void);
int func_800A1BEC(Item72 *p);
void func_800A2290(void);
void func_800A22B0(void);
int func_800A22D0(void);
void func_800A22D8(void);
void func_800A22F8(int a);
int func_800A2AA0(void);
int func_800A2AB0(void);
}

void func_800A2490(void) {
    int ch = _card_chan();

    D_800D6094[0] = 0;
    D_800D6070[0] = ch;
    D_800D60A0[0]++;
}

void func_800A24CC(void) {
    int ch = _card_chan();

    D_800D6094[0] = 1;
    D_800D6070[0] = ch;
    D_800D60A0[1]++;
}

void func_800A2510(void) {
    int ch = _card_chan();

    D_800D6094[0] = 2;
    D_800D6070[0] = ch;
    D_800D60A0[2]++;
}

void func_800A2554(void) {
    int ch = _card_chan();

    D_800D6094[0] = 3;
    D_800D6070[0] = ch;
    D_800D60A0[3]++;
}

void func_800A2598(void) {
    int ch = _card_chan();

    D_800D60C0[0] = 0;
    D_800D6070[0] = ch;
    D_800D60C8[0]++;
}

void func_800A25D4(void) {
    int ch = _card_chan();

    D_800D60C0[0] = 1;
    D_800D6070[0] = ch;
    D_800D60C8[1]++;
}

void func_800A2618(void) {
    int ch = _card_chan();

    D_800D60C0[0] = 2;
    D_800D6070[0] = ch;
    D_800D60C8[2]++;
}

void func_800A265C(void) {
    int ch = _card_chan();

    D_800D60C0[0] = 3;
    D_800D6070[0] = ch;
    D_800D60C8[3]++;
}

/* The events' counts cleared. */
void func_800A26A0(void) {
    int i;

    for (i = 0; i < 4; i++) {
        D_800D60A0[i] = D_800D60C8[i] = 0;
    }
}

/* The card's events opened (their handlers above), then enabled. */
void func_800A26DC(void) {
    EnterCriticalSection();
    D_800D6080[0] = OpenEvent(0xF4000001, 4, 0x1000, func_800A2490);
    D_800D60B8[0] = OpenEvent(0xF4000001, 0x8000, 0x1000, func_800A24CC);
    D_800D6078[0] = OpenEvent(0xF4000001, 0x100, 0x1000, func_800A2510);
    D_800D6088[0] = OpenEvent(0xF4000001, 0x2000, 0x1000, func_800A2554);
    D_800D607C[0] = OpenEvent(0xF0000011, 4, 0x1000, func_800A2598);
    D_800D60B0[0] = OpenEvent(0xF0000011, 0x8000, 0x1000, func_800A25D4);
    D_800D6074[0] = OpenEvent(0xF0000011, 0x100, 0x1000, func_800A2618);
    D_800D6084[0] = OpenEvent(0xF0000011, 0x2000, 0x1000, func_800A265C);
    ExitCriticalSection();
    EnableEvent(D_800D6080[0]);
    EnableEvent(D_800D60B8[0]);
    EnableEvent(D_800D6078[0]);
    EnableEvent(D_800D6088[0]);
    EnableEvent(D_800D607C[0]);
    EnableEvent(D_800D60B0[0]);
    EnableEvent(D_800D6074[0]);
    EnableEvent(D_800D6084[0]);
}

/* The card's events closed. */
void func_800A28B8(void) {
    DisableEvent(D_800D6080[0]);
    DisableEvent(D_800D60B8[0]);
    DisableEvent(D_800D6078[0]);
    DisableEvent(D_800D6088[0]);
    DisableEvent(D_800D607C[0]);
    DisableEvent(D_800D60B0[0]);
    DisableEvent(D_800D6074[0]);
    DisableEvent(D_800D6084[0]);
    EnterCriticalSection();
    CloseEvent(D_800D6080[0]);
    CloseEvent(D_800D60B8[0]);
    CloseEvent(D_800D6078[0]);
    CloseEvent(D_800D6088[0]);
    CloseEvent(D_800D607C[0]);
    CloseEvent(D_800D60B0[0]);
    CloseEvent(D_800D6074[0]);
    CloseEvent(D_800D6084[0]);
    ExitCriticalSection();
}

void func_800A29E0(void) {
    TestEvent(D_800D6080[0]);
    TestEvent(D_800D60B8[0]);
    TestEvent(D_800D6078[0]);
    TestEvent(D_800D6088[0]);
    D_800D6094[0] = -1;
}

void func_800A2A40(void) {
    TestEvent(D_800D607C[0]);
    TestEvent(D_800D60B0[0]);
    TestEvent(D_800D6074[0]);
    TestEvent(D_800D6084[0]);
    D_800D60C0[0] = -1;
}

int func_800A2AA0(void) {
    return D_800D6094[0];
}

int func_800A2AB0(void) {
    return D_800D60C0[0];
}

INCLUDE_RODATA("asm/langimg/nonmatchings/chunk_72c", D_800B7B60);

extern int D_800D6008[]; // the file being read
extern int D_800D600C[]; // where in it
extern int D_800D6010[]; // the sectors left
extern int D_800D6014[]; // the retries left
extern int D_800D6018[]; // the events to wait for
extern int D_800D6020[]; // the events counted when the sector's read started
extern u8 *D_800D601C[]; // where it goes
extern u32 D_800D60B4[]; // the sum so far
extern int D_800D60D8[];
extern char *D_800BC89C[]; // the cards' names
extern "C" {
extern char D_800B7B60[];
int sprintf(char *buf, const char *fmt, ...);
int open(char *name, int mode);
int close(int fd);
int lseek(int fd, int off, int whence);
int read(int fd, void *buf, int n);
int func_800A2AC0(int n, char *name, int *buf, int size, int flags);
}

/* A file read from card n, a sector of 0x800 bytes at a time, each ending
 * with the sum of what came before: flags 0 opens it and starts on the first
 * sector; flags 1 polls the sector's read, checks its sum, starts on the next
 * (or tries again up to four times) and gives the progress in thousandths.
 * Returns 0 while reading, 1 when done, 2, 4, 0x11 (a bad sum) or 7 (not
 * opened). */
int func_800A2AC0(int n, char *name, int *buf, int size, int flags) {
    char path[0x20];
    int r = 0;
    int *fd;
    u32 sum;

    sprintf(path, D_800B7B60, D_800BC89C[n], (char *)D_800D60D8[0], name);
    switch (flags & 0xF) {
    case 0:
        func_800A29E0();
        func_800A2A40();
        fd = D_800D6008;
        if ((*fd = open(path, 0xC001)) >= 0) {
            int s = (size + 0x7FF) / 0x800;

            D_800D6010[0] = s;
            D_800D601C[0] = (u8 *)buf;
            D_800D6018[0] = s * 16;
            D_800D600C[0] = 0;
            func_800A26A0();
            D_800D60B4[0] = 0;
            goto next;
        }
        r = 7;
        break;
    case 1:
        switch (D_800D6094[0]) {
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
            sum = func_800A645C(D_800D601C[0], 0x7FC, D_800D60B4[0]);

            if (sum != *(u32 *)(D_800D601C[0] + 0x7FC)) {
                r = 0x11;
            retry:
                if (D_800D6014[0]) {
                    D_800D6014[0]--;
                    D_800D6018[0] += D_800D60C8[0] - D_800D6020[0];
                    goto again;
                }
            } else if (--D_800D6010[0]) {
                D_800D60B4[0] = sum;
                D_800D601C[0] += 0x7FC;
                D_800D600C[0] += 0x800;
            next:
                D_800D6014[0] = 4;
            again:
                func_800A29E0();
                D_800D6020[0] = D_800D60C8[0];
                lseek(D_800D6008[0], D_800D600C[0], 0);
                r = 0;
                read(D_800D6008[0], D_800D601C[0], 0x800);
            } else {
                r = 1;
            }
            break;
        }
        }
        if (buf) {
            *buf = D_800D60C8[0] * 1000 / D_800D6018[0];
        }
        break;
    }
    if (r && r != 7) {
        close(D_800D6008[0]);
    }
    return r;
}

// A memory card slot (chunk_73's Card73), as far as the writes use it: a
// block's data and its sum in the directory's space
struct CardSlot72 {
    u8 m_00[0x26BC];
    u32 m_26BC[0x1FF]; // a block's 0x7FC bytes
    u32 m_2EB8;        // and its sum
    u8 m_2EBC[0x1810];
};
extern CardSlot72 *D_800D6098[]; // the slots
extern int D_800D6024[];         // the file being written
extern int D_800D6028[];         // where in it
extern int D_800D602C[];         // the blocks left
extern int D_800D6030[];         // the retries left
extern int D_800D6034[];         // set while the block written is read back
extern int D_800D6038[];         // the events to wait for
extern u8 *D_800D603C[];         // what's written
extern int D_800D6040[];         // the events counted when the block's write started
extern "C" {
int write(int fd, void *buf, int n);
int func_800A2DA8(int n, char *path, u8 *hdr, int size, int flags);
}

/* A file written to card n, 0x7FC bytes at a time, each block with the sum
 * of what came before and read back to check it: flags 0 opens it and starts
 * on the first block; flags 1 polls the write or the read, moves on (or
 * tries again up to four times) and gives the progress in thousandths.
 * Returns 0 while writing, 1 when done, 2, 4, 0x11 (a bad sum) or 7 (not
 * opened). */
int func_800A2DA8(int n, char *path, u8 *hdr, int size, int flags) {
    u32 sum = 0;
    int r = 0;
    int *fd;

    switch (flags & 0xF) {
    case 0:
        func_800A29E0();
        func_800A2A40();
        fd = D_800D6024;
        if ((*fd = open(path, 0xC003)) >= 0) {
            D_800D603C[0] = hdr;
            D_800D6028[0] = 0;
            D_800D602C[0] = (size + 0x7F8) / 0x7FC;
            D_800D6038[0] = D_800D602C[0] * 33;
            func_800A26A0();
            D_800D60B4[0] = 0;
            goto next;
        }
        r = 7;
        break;
    case 1:
        switch (D_800D6094[0]) {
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
            if (!D_800D6034[0]) {
                D_800D6030[0] = 4;
            reread:
                func_800A29E0();
                D_800D6040[0] = D_800D60C8[0];
                lseek(D_800D6024[0], D_800D6028[0], 0);
                r = 0;
                read(D_800D6024[0], D_800D6098[0][n].m_26BC, 0x800);
                D_800D6034[0] = 1;
            } else {
                sum = func_800A645C(D_800D6098[0][n].m_26BC, 0x7FC, D_800D60B4[0]);
                if (sum != D_800D6098[0][n].m_2EB8) {
                    r = 0x11;
                retry:
                    if (D_800D6030[0]) {
                        D_800D6030[0]--;
                        if (D_800D6034[0]) {
                            D_800D6038[0] += D_800D60C8[0] - D_800D6040[0];
                            goto reread;
                        }
                        D_800D6038[0] += D_800D60C8[0] - D_800D6040[0];
                        goto rewrite;
                    }
                } else if (--D_800D602C[0]) {
                    D_800D60B4[0] = D_800D6098[0][n].m_2EB8;
                    D_800D603C[0] += 0x7FC;
                    D_800D6028[0] += 0x800;
                next:
                    D_800D6030[0] = 4;
                    sum = func_800A645C(D_800D603C[0], 0x7FC, D_800D60B4[0]);
                rewrite: {
                    u32 *d = D_800D6098[0][n].m_26BC;
                    u32 *s = (u32 *)D_800D603C[0];

                    D_800D6034[0] = 0;
                    do {
                        *d++ = *s++;
                    } while (d < &D_800D6098[0][n].m_2EB8);
                }
                    r = 0;
                    D_800D6098[0][n].m_2EB8 = sum;
                    func_800A29E0();
                    D_800D6040[0] = D_800D60C8[0];
                    lseek(D_800D6024[0], D_800D6028[0], 0);
                    write(D_800D6024[0], D_800D6098[0][n].m_26BC, 0x800);
                } else {
                    r = 1;
                }
            }
            break;
        }
        if (hdr) {
            *(int *)hdr = D_800D60C8[0] * 1000 / D_800D6038[0];
        }
        break;
    }
    if (r && r != 7) {
        close(D_800D6024[0]);
    }
    return r;
}
