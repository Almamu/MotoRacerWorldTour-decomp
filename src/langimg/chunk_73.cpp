#include "common.h"
#include "match.h"
#include "langimg/strutil.h"
#include "langimg/memcard.h"

extern char D_800B7B60[];
extern const char D_800B7BD4[]; // "%s%s%s", in .rodata (a literal this short would go to .sdata)

extern "C" {
int sprintf(char *buf, const char *fmt, ...);
int erase(char *name);
int strcmp(const char *a, const char *b);
int printf(const char *fmt, ...);
int open(char *name, int mode);
int close(int fd);
}

// The literals CardFileSave reads, in .rodata (defined after it, see D_800B7BD4)
extern const char D_800B7B9C[];
extern const char D_800B7BA4[];
extern const char D_800B7BA8[];

/* A file saved: its path from the card's name, the game's directory and the
 * name; unless the flags say otherwise, the card header filled in (the
 * title in Shift-JIS, the icon's palette and frames, the size in blocks)
 * and the file created first. */
int CardFileSave(int n, char *name, char *title, u8 *hdr, int size, int flags) {
    char path[0x20];
    char text[0x40];

    sprintf(path, D_800B7B60, gCardNames[n], gCardPrefix[0], name);
    if (!(flags & 0xF)) {
        s8 *t;
        u8 *q;
        CardIcon *ic;
        u32 i;
        CardHeader *h = (CardHeader *)hdr;
        int blocks;

        if (title) {
            sprintf(text, D_800B7B9C, gCardTitle[0], title);
        } else {
            sprintf(text, D_800B7BA4, gCardTitle[0]);
        }
        t = (s8 *)text;
        q = hdr + 4;
        MemFill(q, 0, 0x40);
        MemFill(hdr + 0x44, 0, 0x1C);
        blocks = (size + 0x1FFF) / 0x2000;
        hdr[0] = 'S';
        hdr[1] = 'C';
        hdr[2] = gCardIcon[0]->m_frames + 0x10;
        blocks *= 0x2000;
        hdr[3] = blocks / 0x2000;
        while (*t) {
            int c = CharToSjis((u8)*t++);

            *q++ = c >> 8;
            *q++ = c;
        }
        ic = gCardIcon[0];
        h->m_clut = *ic->m_clut;
        for (i = 0; i < gCardIcon[0]->m_frames; i++) {
            *(CardFrame *)(hdr + 0x80 + i * 0x80) = *gCardIcon[0]->m_frame[i];
        }
        if (!(flags & 0x20)) {
            int fd;

            printf(D_800B7BA8, path, (s8)hdr[3]);
            fd = open(path, ((s8)hdr[3] << 16) | 0x200);
            if (fd == -1) {
                return 8;
            }
            if (close(fd) == -1) {
                return 11;
            }
        }
    }
    return CardFileWrite(n, path, hdr, size, flags);
}
extern "C" const char D_800B7B9C[8] __attribute__((section(".rodata"))) = "%s :%s";
extern "C" const char D_800B7BA4[4] __attribute__((section(".rodata"))) = "%s";
extern "C" const char D_800B7BA8[24] __attribute__((section(".rodata"))) =
    "save filename : %s %d\n";

extern "C" {
int lseek(int fd, int off, int whence);
int read(int fd, void *buf, int n);
}

/* A file read from the card, in two steps: flags 0 opens it and starts the
 * read (the events cleared unless flags has 0x10); flags 1 polls the read's
 * event, tries again up to four times on an error and gives the progress in
 * thousandths. Returns 0 while reading, 1 when done, 2, 4 or 7 (not opened)
 * on errors. */
int CardFileReadAll(char *name, int *buf, int size, int flags) {
    int r = 0;
    int *fd;

    switch (flags & 0xF) {
    case 0:
        fd = gCardAllFd;
        if ((*fd = open(name, 0xC001)) >= 0) {
            gCardAllSize[0] = (size + 0x7F) / 0x80 * 0x80;
            gCardAllBuf[0] = (u8 *)buf;
            gCardAllEvents[0] = gCardAllSize[0] / 0x80;
            if (!(flags & 0x10)) {
                CardEventsClear();
            }
            gCardAllTries[0] = 4;
        again:
            CardSwReset();
            lseek(gCardAllFd[0], 0, 0);
            read(gCardAllFd[0], gCardAllBuf[0], gCardAllSize[0]);
            r = 0;
        } else {
            r = 7;
        }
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
            if (gCardAllTries[0]) {
                gCardAllTries[0]--;
                gCardAllEvents[0] += gCardAllSize[0] / 0x80;
                goto again;
            }
            break;
        case 2:
            r = 2;
            break;
        case 0:
            r = 1;
            break;
        }
        if (buf) {
            *buf = gCardHwCounts[0] * 1000 / gCardAllEvents[0];
        }
        break;
    }
    if (r && r != 7) {
        close(gCardAllFd[0]);
    }
    return r;
}

/* A file erased from card n and taken out of its directory (the space it
 * took given back). */
int CardFileErase(int n, char *name) {
    char path[0x20];
    int r;
    int i;

    sprintf(gCardSlots[0][n].m_path, D_800B7B60, gCardNames[n], gCardPrefix[0], name);
    sprintf(path, D_800B7BD4, gCardNames[n], gCardPrefix[0], name);
    r = erase(gCardSlots[0][n].m_path);
    if (r) {
        CardFile *p, *q;

        r = 0;
        p = q = gCardSlots[0][n].m_dir;
        for (i = 0; i < gCardSlots[0][n].m_count; p++, i++) {
            if (p != q) {
                *p = *q;
            }
            if (strcmp(p->m_name, path)) {
                q++;
            } else {
                gCardSlots[0][n].m_count--;
                gCardSlots[0][n].m_free += (p->m_size + 0x1FFF) / 0x2000 << 13;
                r = 1;
            }
        }
    }
    return r;
}

extern "C" const char D_800B7BD4[8] __attribute__((section(".rodata"))) = "%s%s%s";
// Unused (it follows the format above)
extern "C" const char D_800B7BDC[] __attribute__((section(".rodata"))) = "bu%02x:%s";

// A card's root, the next functions' format
extern "C" char D_800B7BE8_def[] asm("D_800B7BE8") __attribute__((section(".rodata"))) = "bu%02x:";

extern "C" {
CardFile *firstfile(char *name, CardFile *d);
CardFile *nextfile(CardFile *d);
char *strcpy(char *d, const char *s);
int strncmp(const char *a, const char *b, int n);
extern const char D_800B7BE8[];
}
extern "C" const char D_800B7BF0[]; // "%s*", in .rodata (defined after its use)
extern "C" const char D_800B7BF4[]; // "%s%s"

// The polls' test of the index against the count, as the original compares it: the index loaded
// into $v1 and a copy of the count in $v0 (in the load's delay slot), the count itself in $a0.
// Both pinned and the copy kept by OPAQUE (a workaround): as pseudos, CSE and combine compare the
// count's own register, and sched1 moves the copy above the index's load (its boost for a pseudo
// set once); without either pin or the OPAQUE, 12 to 16 instructions differ.
#define DIR_MORE73() \
    ({ \
        register int i asm("$3") = gCardDirIndex[0]; \
        register int v asm("$2") = gCardDirCount[0]; \
        OPAQUE(v); \
        i != v; \
    })

/* Card n's directory read: mode 0 (or 2, without the headers) lists its
 * files (only the game's when gCardGameOnly is set), counts the free space and
 * starts reading the first file's header; mode 1 polls that read, keeps the
 * title and starts on the next file's, and gives the progress in
 * thousandths. Returns 0x12 when done, 0xE with no files. */
int CardDirRead(int n, int *out, int mode) {
    char buf[0x20];
    int r = 0;

    switch (mode) {
    case 0:
    case 2: {
        CardFile *d;

        gCardSlots[0][n].m_free = 0x1E000;
        gCardSlots[0][n].m_count = 0;
        gCardSlots[0][n].m_gameCount = 0;
        d = gCardSlots[0][n].m_dir;
        sprintf(gCardSlots[0][n].m_path, D_800B7BE8, gCardNames[n]);
        strcpy(gCardDirPath, gCardSlots[0][n].m_path);
        sprintf(buf, D_800B7BF0, gCardSlots[0][n].m_path);
        if (firstfile(buf, d) == d) {
            do {
                gCardSlots[0][n].m_free -= (d->m_size + 0x1FFF) / 0x2000 << 13;
                if (gCardGameOnly[0]) {
                    if (!strncmp(d->m_name, gCardPrefix[0], strlen(gCardPrefix[0]))) {
                        d->m_title.m_c[0] = 0;
                        d++;
                        gCardSlots[0][n].m_gameCount++;
                    }
                } else {
                    if (!strncmp(d->m_name, gCardPrefix[0], strlen(gCardPrefix[0]))) {
                        gCardSlots[0][n].m_gameCount++;
                    }
                    d->m_title.m_c[0] = 0;
                    d++;
                }
                gCardSlots[0][n].m_count++;
            } while (nextfile(d) == d && gCardSlots[0][n].m_count != 16);
        }
        gCardDirIndex[0] = 0;
        if (gCardGameOnly[0]) {
            if (gCardSlots[0][n].m_gameCount) {
                if (!mode) {
                    sprintf(buf, D_800B7BF4, gCardDirPath,
                            gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
                    gCardDirCount[0] = gCardSlots[0][n].m_gameCount;
                    r = CardFileReadAll(
                        buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header, 0x200, 0);
                } else {
                    r = 0x12;
                }
            } else {
                r = 0xE;
            }
        } else {
            if (gCardSlots[0][n].m_count) {
                if (!mode) {
                    sprintf(buf, D_800B7BF4, gCardDirPath,
                            gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
                    gCardDirCount[0] = gCardSlots[0][n].m_count;
                    r = CardFileReadAll(
                        buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header, 0x200, 0);
                } else {
                    r = 0x12;
                }
            } else {
                r = 0xE;
            }
        }
        break;
    }
    case 1:
        r = CardFileReadAll(0, 0, 0, 1);
        if (gCardGameOnly[0]) {
            {
                // In $a0 as the original's (pinned: as a pseudo it takes $v0 and every
                // temporary after it one register lower)
                register int c asm("$4") = gCardSlots[0][n].m_gameCount;

                gCardDirCount[0] = c;
            }
            if (r == 1 && DIR_MORE73()) {
                gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_title =
                    gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_headerTitle;
                gCardDirIndex[0]++;
                if (gCardDirIndex[0] != gCardSlots[0][n].m_gameCount) {
                    sprintf(buf, D_800B7BF4, gCardDirPath,
                            gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
                    r = CardFileReadAll(
                        buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header, 0x200, 0x10);
                } else {
                    r = 0x12;
                }
            }
        } else {
            {
                // In $a0 too (pinned, as the other arm's)
                register int c asm("$4") = gCardSlots[0][n].m_count;

                gCardDirCount[0] = c;
            }
            if (r == 1 && DIR_MORE73()) {
                gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_title =
                    gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_headerTitle;
                gCardDirIndex[0]++;
                if (gCardDirIndex[0] != gCardSlots[0][n].m_count) {
                    sprintf(buf, D_800B7BF4, gCardDirPath,
                            gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
                    r = CardFileReadAll(
                        buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header, 0x200, 0x10);
                } else {
                    r = 0x12;
                }
            }
        }
        if (out) {
            *out = gCardHwCounts[0] / 4 * 1000 / gCardDirCount[0];
        }
        break;
    }
    return r;
}
extern "C" const char D_800B7BF0[4] __attribute__((section(".rodata"))) = "%s*";
extern "C" const char D_800B7BF4[8] __attribute__((section(".rodata"))) = "%s%s";

/* The slots made idle. */
int CardInit(void) {
    int i;

    for (i = 0; i < 1; i++) {
        gCardSlots[0][i].m_state = 0x12;
        gCardSlots[0][i].m_result = 0;
        gCardSlots[0][i].m_status = -1;
        gCardSlots[0][i].m_46C8 = 1;
    }
    CardEventsOpen();
    CardEventsClear();
    return 1;
}

int CardQuit(void) {
    CardEventsClose();
    return 1;
}

int CardSetup(CardIcon *a, char *b, char *c) {
    gCardIcon[0] = a;
    gCardPrefix[0] = b;
    gCardTitle[0] = c;
    return 1;
}

/* Slot n's request cleared, if it's idle. */
int CardRequestCheck(int n) {
    if (gCardSlots[0][n].m_state == 0x12) {
        gCardSlots[0][n].m_state = 0;
        gCardSlots[0][n].m_result = 0;
        return 1;
    }
    return 0;
}

/* A request 9 on slot n, if it's idle. */
int CardRequestLoad(int n, char *a, u8 *b, int c) {
    if (gCardSlots[0][n].m_state == 0x12) {
        gCardSlots[0][n].m_text = a;
        gCardSlots[0][n].m_buf = b;
        gCardSlots[0][n].m_size = c;
        gCardSlots[0][n].m_state = 9;
        gCardSlots[0][n].m_result = 0;
        return 1;
    }
    return 0;
}

/* A request 10 on slot n, if it's idle. */
int CardRequestSave(int n, char *a, char *b, u8 *c, int d) {
    if (gCardSlots[0][n].m_state == 0x12) {
        gCardSlots[0][n].m_saveName = a;
        gCardSlots[0][n].m_text = b;
        gCardSlots[0][n].m_buf = c;
        gCardSlots[0][n].m_size = d;
        gCardSlots[0][n].m_state = 10;
        gCardSlots[0][n].m_result = 0;
        return 1;
    }
    return 0;
}

int CardErase(int n, char *name) {
    return CardFileErase(n, name);
}

/* A request 13 on slot n, if it's idle. */
int CardRequestFormat(int n) {
    if (gCardSlots[0][n].m_state == 0x12) {
        gCardSlots[0][n].m_state = 13;
        gCardSlots[0][n].m_result = 0;
        return 1;
    }
    return 0;
}

int CardFreeSpace(int n) {
    return gCardSlots[0][n].m_free;
}

/* Slot n's state, 8 and 9 as 9, 10 and 12 as 10. */
int CardState(int n) {
    switch (gCardSlots[0][n].m_state) {
    case 8:
    case 9:
        return 9;
    case 10:
    case 12:
        return 10;
    }
    return gCardSlots[0][n].m_state;
}

void CardCancel(int n) {
    gCardSlots[0][n].m_result = 1;
    gCardSlots[0][n].m_state = 0x12;
}

void CardSetGameOnly(int v) {
    gCardGameOnly[0] = v;
}

extern "C" {
int _card_info(char *name);
int _card_clear(char *name);
int _card_load(char *name);
int _card_read(char *name, int block, u8 *buf);
int _card_chan(void);
int format(char *name);
void *memset(void *d, int c, int n);
}
extern int D_800BC930[];
extern int D_800D60BC[];
extern "C" const char D_800B7BE8[];
extern "C" const char D_800B7BFC[8] __attribute__((section(".rodata"))) = "%d %d\n";
// "%d %d\n" in .rodata (a literal this short goes to .sdata), defined before
// CardUpdate's literals and read through an unsized alias: as the 8-byte
// array above, GCC would read it through $gp
extern "C" const char D_800B7BFC_r[] __asm__("D_800B7BFC");

// (*(CardSlot **)gCardSlots)[n] in states 6 and 17: read through a cast
// pointer, not as the array's element, the base is a scalar to GCC 2.91's
// alias rules (not MEM_IN_STRUCT_P), so the field stores after the test
// don't make it load the base again, as the original's don't. Case 9 is
// written before case 8 and state 15's cases in their code's order (2/3, 0,
// 1/5): the original's blocks are in that order
/* A memory card slot's state machine stepped: the request it's running
 * moved on a step; returns the slot's result (the card's status when idle). */
int CardUpdate(int n, int *out) {
    int r;

    switch (gCardSlots[0][n].m_state) {
    case 0:
        CardSwReset();
        gCardInfoTries[0] = 30;
        if (!_card_info(gCardNames[n])) {
            gCardSlots[0][n].m_result = 4;
            gCardSlots[0][n].m_state = 0x12;
        } else {
            gCardSlots[0][n].m_result = 0;
            gCardSlots[0][n].m_state = 1;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 1:
        if ((gCardSlots[0][n].m_status = CardSwResult()) != -1) {
            switch (gCardSlots[0][n].m_status) {
            case 0:
                gCardSlots[0][n].m_result = 1;
                gCardSlots[0][n].m_state = 2;
                break;
            case 1:
                gCardSlots[0][n].m_result = 4;
                gCardSlots[0][n].m_state = 0x12;
                break;
            case 2:
                CardSwReset();
                _card_info(gCardNames[n]);
                if (--gCardInfoTries[0] < 0) {
                    gCardSlots[0][n].m_result = 2;
                    gCardSlots[0][n].m_state = 0x12;
                }
                break;
            case 3:
                gCardSlots[0][n].m_result = 1;
                gCardSlots[0][n].m_state = 2;
                break;
            }
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 2:
        CardHwReset();
        if (!_card_clear(gCardNames[n])) {
            gCardSlots[0][n].m_result = 4;
            gCardSlots[0][n].m_state = 0x12;
        } else {
            gCardSlots[0][n].m_result = 0;
            gCardSlots[0][n].m_state = 3;
            gCardSlots[0][n].m_46C8 = 1;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 3:
        if ((gCardSlots[0][n].m_status = CardHwResult()) != -1) {
            switch (gCardSlots[0][n].m_status) {
            case 0:
                gCardSlots[0][n].m_result = 1;
                gCardSlots[0][n].m_state = 4;
                break;
            case 1:
            case 3:
                gCardSlots[0][n].m_result = 4;
                gCardSlots[0][n].m_state = 0x12;
                break;
            case 2:
                gCardSlots[0][n].m_result = 1;
                gCardSlots[0][n].m_state = 4;
                break;
            }
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 4:
        CardEventsClear();
        CardSwReset();
        gCardSlots[0][n].m_46C8 = 0;
        if (!_card_load(gCardNames[n])) {
            gCardSlots[0][n].m_result = 4;
            gCardSlots[0][n].m_state = 0x12;
        } else {
            gCardSlots[0][n].m_result = 0;
            gCardSlots[0][n].m_state = 5;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 5:
        if ((gCardSlots[0][n].m_status = CardSwResult()) != -1) {
            switch (gCardSlots[0][n].m_status) {
            case 0:
                gCardSlots[0][n].m_result = 1;
                gCardSlots[0][n].m_state = 6;
                break;
            case 1:
                gCardSlots[0][n].m_result = 4;
                gCardSlots[0][n].m_state = 0x12;
                break;
            case 2:
                gCardSlots[0][n].m_result = 1;
                gCardSlots[0][n].m_state = 6;
                break;
            case 3:
                gCardSlots[0][n].m_result = 0xF;
                gCardSlots[0][n].m_state = 0x12;
                break;
            }
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 6:
        if ((gCardSlots[0][n].m_result = CardDirRead(n, out, 0)) != 0xE) {
            *out = 0;
            gCardSlots[0][n].m_state = 7;
        }
        if ((*(CardSlot **)gCardSlots)[n].m_result == 0xE) {
            (*(CardSlot **)gCardSlots)[n].m_state = 0x12;
        }
        r = (*(CardSlot **)gCardSlots)[n].m_result;
        break;
    case 7:
        if ((gCardSlots[0][n].m_result = CardDirRead(n, out, 1)) == 0x12) {
            gCardSlots[0][n].m_state = 0x12;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 9:
        if ((gCardSlots[0][n].m_result =
                 CardFileRead(n, gCardSlots[0][n].m_text, (int *)gCardSlots[0][n].m_buf,
                              gCardSlots[0][n].m_size, 0)) == 0) {
            *out = 0;
            gCardSlots[0][n].m_state = 8;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 8:
        if ((gCardSlots[0][n].m_result = CardFileRead(n, 0, out, 0, 1)) != 0) {
            gCardSlots[0][n].m_state = 0x12;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 10:
        if ((gCardSlots[0][n].m_result =
                 CardFileSave(n, gCardSlots[0][n].m_saveName, gCardSlots[0][n].m_text,
                              gCardSlots[0][n].m_buf, gCardSlots[0][n].m_size, 0)) == 0) {
            *out = 0;
            gCardSlots[0][n].m_state = 0xC;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 11:
        if ((gCardSlots[0][n].m_result =
                 CardFileSave(n, gCardSlots[0][n].m_saveName, gCardSlots[0][n].m_text,
                              gCardSlots[0][n].m_buf, gCardSlots[0][n].m_size, 0x20)) == 0) {
            *out = 0;
            gCardSlots[0][n].m_state = 0xC;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 12:
        if ((gCardSlots[0][n].m_result = CardFileSave(n, 0, 0, (u8 *)out, 0, 1)) != 0) {
            gCardSlots[0][n].m_state = 0x12;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 13:
        sprintf(gCardSlots[0][n].m_path, D_800B7BE8, gCardNames[n]);
        CardEventsClear();
        CardHwReset();
        gCardSlots[0][n].m_status = format(gCardSlots[0][n].m_path);
        printf(D_800B7BFC_r, gCardHwCounts[0], gCardSlots[0][n].m_status);
        if (gCardHwCounts[0] != 0x24 && gCardHwCounts[0] != 0x48 && !gCardHwResult[0]) {
            memset(gCardSlots[0][n].m_block.m_raw, 0, 0x2000);
            gCardSlots[0][n].m_status = 1;
            gCardSlots[0][n].m_result = 4;
            gCardSlots[0][n].m_state = 0x12;
        } else {
            printf("Format pOK\n");
            gCardSlots[0][n].m_status = gCardHwResult[0];
            switch (gCardSlots[0][n].m_status) {
            case 2:
            case 3:
                gCardSlots[0][n].m_result = 2;
                gCardSlots[0][n].m_state = 0x12;
                printf("Format No card\n");
                break;
            case 0:
                CardHwReset();
                if (!_card_read(gCardNames[n], 0, (u8 *)gCardSlots[0][n].m_block.m_raw)) {
                    gCardSlots[0][n].m_result = 4;
                    gCardSlots[0][n].m_state = 0x12;
                    printf("Format Error\n");
                } else {
                    gCardSlots[0][n].m_result = 0;
                    gCardSlots[0][n].m_state = 0xF;
                }
                break;
            }
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 14:
        CardHwResult();
        break;
    case 15:
        CardHwResult();
        switch (gCardSlots[0][n].m_status) {
        case 2:
        case 3:
            gCardSlots[0][n].m_result = 2;
            gCardSlots[0][n].m_state = 0x12;
            break;
        case 0:
            gCardSlots[0][n].m_result = 1;
            gCardSlots[0][n].m_state = 0x12;
            break;
        case 1:
        case 5:
            gCardSlots[0][n].m_result = 0x10;
            gCardSlots[0][n].m_state = 0x12;
            break;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 16:
        CardSwReset();
        if (!_card_info(gCardNames[n])) {
            gCardSlots[0][n].m_result = 4;
            gCardSlots[0][n].m_state = 0x12;
        } else {
            gCardSlots[0][n].m_result = 0;
            gCardSlots[0][n].m_state = 0x11;
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 17:
        if ((gCardSlots[0][n].m_status = CardSwResult()) != -1) {
            if ((*(CardSlot **)gCardSlots)[n].m_status) {
                (*(CardSlot **)gCardSlots)[n].m_result = 0;
                (*(CardSlot **)gCardSlots)[n].m_state = 1;
            } else {
                gCardSlots[0][n].m_result = 1;
                gCardSlots[0][n].m_state = 0x12;
            }
        }
        r = gCardSlots[0][n].m_result;
        break;
    case 18:
        if (gCardPollFrames[0] > 10) {
            gCardPollFrames[0] = 0;
            D_800D60BC[0] = 30;
            CardSwReset();
            _card_info(gCardNames[n]);
        } else {
            gCardSlots[0][n].m_status = CardSwResult();
            switch (gCardSlots[0][n].m_status) {
            case -1:
                r = 0;
                break;
            case 0:
                r = 1;
                D_800BC930[0] = 0;
                break;
            case 1:
                r = 4;
                printf("ERROR:[%d,%d](%d)\n", gCardChan[0], _card_chan(), D_800BC930[0]);
                D_800BC930[0] = 0;
                break;
            case 2:
                r = 2;
                break;
            case 3:
                r = 1;
                if (gCardChan[0] == (int)gCardNames[n]) {
                    r = 3;
                }
                break;
            }
        }
        gCardPollFrames[0]++;
        break;
    }
    if (gCardSlots[0][n].m_state != 0x12) {
        D_800BC930[0] = 0;
    }
    return r;
}

/* The memory card's file (chunk_72b, chunk_72c and this chunk: one file, its
 * words interleaved, but built with different flags, so three objects), built
 * with -G0 as the original was (no $gp in its code): its initialized data
 * .data before the libraries' (0x800BC898), its uninitialized globals .bss
 * (0x800D6008), in this order (docs/data_map.md, ".bss"; the definitions
 * under names of their own, as words, so the order is theirs). */
extern "C" {
int gCardGameOnly_def[1] asm("gCardGameOnly") = {0}; /* list only the game's files */
/* The cards' ports, printed as "bu%02x" (memcard.h's gCardNames) */
int gCardNames_def[8] asm("gCardNames") = {0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13};
/* The ranges of characters with Shift-JIS glyphs: their first glyph, their first character */
unsigned short gSjisRanges_def[3][2] asm("gSjisRanges") = {
    {0x824F, 0x0030},
    {0x8260, 0x0041},
    {0x8281, 0x0061},
};
/* The punctuation's glyphs */
unsigned short gSjisPunct_def[52] asm("gSjisPunct") = {
    0x8140, 0x8149, 0x8168, 0x8194, 0x8190, 0x8193, 0x8195, 0x8166, 0x8169, 0x816A, 0x8196,
    0x817B, 0x8143, 0x817C, 0x8144, 0x815E, 0x8146, 0x8147, 0x8171, 0x8181, 0x8172, 0x8148,
    0x8197, 0x816D, 0x818F, 0x816E, 0x814F, 0x8151, 0x8165, 0x816F, 0x8162, 0x8170, 0x8150,
    0x0000, 0x2120, 0x2322, 0x2524, 0x2726, 0x2928, 0x2B2A, 0x2D2C, 0x2F2E, 0x3B3A, 0x3D3C,
    0x3F3E, 0x5B40, 0x5D5C, 0x5F5E, 0x7B60, 0x7D7C, 0x007E, 0x0000,
};
int D_800BC930_def[1] asm("D_800BC930") = {0}; /* the last error (chunk_73) */
int gCardPollFrames_def[1] asm("gCardPollFrames") = {
    0}; /* frames since the card's status was asked */

int gCardRdFd_def asm("gCardRdFd");
int gCardRdPos_def asm("gCardRdPos");
int gCardRdLeft_def asm("gCardRdLeft");
int gCardRdTries_def asm("gCardRdTries");
int gCardRdEvents_def asm("gCardRdEvents");
int gCardRdBuf_def asm("gCardRdBuf");
int gCardRdStart_def asm("gCardRdStart");
int gCardWrFd_def asm("gCardWrFd");
int gCardWrPos_def asm("gCardWrPos");
int gCardWrLeft_def asm("gCardWrLeft");
int gCardWrTries_def asm("gCardWrTries");
int gCardWrCheck_def asm("gCardWrCheck");
int gCardWrEvents_def asm("gCardWrEvents");
int gCardWrSrc_def asm("gCardWrSrc");
int gCardWrStart_def asm("gCardWrStart");
int gCardAllFd_def asm("gCardAllFd");
int gCardAllSize_def asm("gCardAllSize");
int gCardAllTries_def asm("gCardAllTries");
int gCardAllEvents_def asm("gCardAllEvents");
int gCardAllBuf_def asm("gCardAllBuf");
int gCardDirIndex_def[2] asm("gCardDirIndex");
int gCardDirPath_def[2] asm("gCardDirPath");
int gCardDirCount_def asm("gCardDirCount");
int gCardIcon_def asm("gCardIcon");
int gCardChan_def asm("gCardChan");
int gCardHwEvTimeout_def asm("gCardHwEvTimeout");
int gCardSwEvTimeout_def asm("gCardSwEvTimeout");
int gCardHwEvIoe_def asm("gCardHwEvIoe");
int gCardSwEvIoe_def asm("gCardSwEvIoe");
int gCardHwEvNewCard_def asm("gCardHwEvNewCard");
int gCardSwEvNewCard_def asm("gCardSwEvNewCard");
int gCardTitle_def asm("gCardTitle");
int gCardInfoTries_def asm("gCardInfoTries");
int gCardSwResult_def asm("gCardSwResult");
int gCardSlots_def[2] asm("gCardSlots");
int gCardSwCounts_def[4] asm("gCardSwCounts");
int gCardHwEvError_def asm("gCardHwEvError");
int gCardSum_def asm("gCardSum");
int gCardSwEvError_def asm("gCardSwEvError");
int D_800D60BC_def asm("D_800D60BC");
int gCardHwResult_def[2] asm("gCardHwResult");
int gCardHwCounts_def[4] asm("gCardHwCounts");
int gCardPrefix_def[2] asm("gCardPrefix");
}
