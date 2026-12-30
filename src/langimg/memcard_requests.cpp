#include "common.h"
#include "langimg/memcard.h"
#include "langimg/strutil.h"
#include "match.h"
#include <stdio.h>
#include <string.h>

extern char gCardSlotFileFormat[];
extern const char gCardPathFormat[]; // "%s%s%s", in .rodata (a literal this
                                     // short would go to .sdata)

extern "C" {
int erase(char *name);
int open(char *name, int mode);
int close(int fd);
}

// The literals CardFileSave reads, in .rodata (defined after it, see
// gCardPathFormat)
extern const char gCardTitleFormat[];
extern const char gCardStrFormat[];
extern const char gCardSaveLogFormat[];

/* A file saved: its path from the card's name, the game's directory and the
 * name; unless the flags say otherwise, the card header filled in (the
 * title in Shift-JIS, the icon's palette and frames, the size in blocks)
 * and the file created first. */
int CardFileSave(int n, char *name, char *title, u8 *hdr, int size, int flags) {
  char path[0x20];
  char text[0x40];

  sprintf(path, gCardSlotFileFormat, gCardNames[n], gCardPrefix[0], name);
  if (!(flags & 0xF)) {
    s8 *t;
    u8 *q;
    CardIcon *ic;
    u32 i;
    CardHeader *h = (CardHeader *)hdr;
    int blocks;

    if (title) {
      sprintf(text, gCardTitleFormat, gCardTitle[0], title);
    } else {
      sprintf(text, gCardStrFormat, gCardTitle[0]);
    }
    t = (s8 *)text;
    q = h->m_title;
    MemFill(q, 0, 0x40);
    MemFill(h->m_44, 0, 0x1C);
    blocks = (size + 0x1FFF) / 0x2000;
    h->m_magic[0] = 'S';
    h->m_magic[1] = 'C';
    h->m_iconFlag = gCardIcon[0]->m_frames + 0x10;
    blocks *= 0x2000;
    h->m_blocks = blocks / 0x2000;
    while (*t) {
      int c = CharToSjis((u8)*t++);

      *q++ = c >> 8;
      *q++ = c;
    }
    ic = gCardIcon[0];
    h->m_clut = *ic->m_clut;
    for (i = 0; i < (u32)gCardIcon[0]->m_frames; i++) {
      h->m_frames[i] = *gCardIcon[0]->m_frame[i];
    }
    if (!(flags & 0x20)) {
      int fd;

      printf(gCardSaveLogFormat, path, (s8)h->m_blocks);
      fd = open(path, ((s8)h->m_blocks << 16) | 0x200);
      if (fd == -1) {
        return CardSlot::RESULT_NOT_CREATED;
      }
      if (close(fd) == -1) {
        return CardSlot::RESULT_NOT_CLOSED;
      }
    }
  }
  return CardFileWrite(n, path, hdr, size, flags);
}
extern "C" const char gCardTitleFormat[8] __attribute__((section(".rodata"))) =
    "%s :%s";
extern "C" const char gCardStrFormat[4] __attribute__((section(".rodata"))) =
    "%s";
extern "C" const char gCardSaveLogFormat[24]
    __attribute__((section(".rodata"))) = "save filename : %s %d\n";

extern "C" {
int lseek(int fd, int off, int whence);
int read(int fd, void *buf, int n);
}

/* A file read from the card, in two steps: flags 0 opens it and starts the
 * read (the events cleared unless flags has 0x10); flags 1 polls the read's
 * event, tries again up to four times on an error and gives the progress in
 * thousandths. Returns a CardSlot::RESULT_*: BUSY while reading, DONE,
 * NO_CARD, ERROR or NOT_OPENED. */
int CardFileReadAll(char *name, int *buf, int size, int flags) {
  int r = CardSlot::RESULT_BUSY;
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
      r = CardSlot::RESULT_BUSY;
    } else {
      r = CardSlot::RESULT_NOT_OPENED;
    }
    break;
  case 1:
    switch (gCardSwResult[0]) {
    case -1:
      r = CardSlot::RESULT_BUSY;
      break;
    case 3:
      r = CardSlot::RESULT_ERROR;
      break;
    case 1:
      r = CardSlot::RESULT_ERROR;
      if (gCardAllTries[0]) {
        gCardAllTries[0]--;
        gCardAllEvents[0] += gCardAllSize[0] / 0x80;
        goto again;
      }
      break;
    case 2:
      r = CardSlot::RESULT_NO_CARD;
      break;
    case 0:
      r = CardSlot::RESULT_DONE;
      break;
    }
    if (buf) {
      *buf = gCardHwCounts[0] * 1000 / gCardAllEvents[0];
    }
    break;
  }
  if (r && r != CardSlot::RESULT_NOT_OPENED) {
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

  sprintf(gCardSlots[0][n].m_path, gCardSlotFileFormat, gCardNames[n],
          gCardPrefix[0], name);
  sprintf(path, gCardPathFormat, gCardNames[n], gCardPrefix[0], name);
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

extern "C" const char gCardPathFormat[8] __attribute__((section(".rodata"))) =
    "%s%s%s";
// Unused (it follows the format above)
extern "C" const char D_800B7BDC[] __attribute__((section(".rodata"))) =
    "bu%02x:%s";

// A card's root, the next functions' format
extern "C" {
char gCardRootFormat[] __attribute__((section(".rodata"))) = "bu%02x:";
}

extern "C" {
CardFile *firstfile(char *name, CardFile *d);
CardFile *nextfile(CardFile *d);
}
extern "C" const char
    gCardDirPatternFormat[]; // "%s*", in .rodata (defined after its use)
extern "C" const char gCardDirPathFormat[]; // "%s%s"

// The polls' test of the index against the count, as the original compares it:
// the index loaded into $v1 and a copy of the count in $v0 (in the load's delay
// slot), the count itself in $a0. Both pinned and the copy kept by OPAQUE (a
// workaround): as pseudos, CSE and combine compare the count's own register,
// and sched1 moves the copy above the index's load (its boost for a pseudo set
// once); without either pin or the OPAQUE, 12 to 16 instructions differ.
static inline int CardDirMore(void) {
  register int i asm("$3") = gCardDirIndex[0];
  register int v asm("$2") = gCardDirCount[0];
  OPAQUE(v);
  return i != v;
}

/* Card n's directory read: mode 0 (or 2, without the headers) lists its
 * files (only the game's when gCardGameOnly is set), counts the free space and
 * starts reading the first file's header; mode 1 polls that read, keeps the
 * title and starts on the next file's, and gives the progress in
 * thousandths. Returns RESULT_DIR_READ when done, RESULT_NO_FILES with no
 * files. */
int CardDirRead(int n, int *out, int mode) {
  char buf[0x20];
  int r = CardSlot::RESULT_BUSY;

  switch (mode) {
  case 0:
  case 2: {
    CardFile *d;

    gCardSlots[0][n].m_free = 0x1E000;
    gCardSlots[0][n].m_count = 0;
    gCardSlots[0][n].m_gameCount = 0;
    d = gCardSlots[0][n].m_dir;
    sprintf(gCardSlots[0][n].m_path, gCardRootFormat, gCardNames[n]);
    strcpy(gCardDirPath, gCardSlots[0][n].m_path);
    sprintf(buf, gCardDirPatternFormat, gCardSlots[0][n].m_path);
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
          sprintf(buf, gCardDirPathFormat, gCardDirPath,
                  gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
          gCardDirCount[0] = gCardSlots[0][n].m_gameCount;
          r = CardFileReadAll(
              buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header,
              0x200, 0);
        } else {
          r = CardSlot::RESULT_DIR_READ;
        }
      } else {
        r = CardSlot::RESULT_NO_FILES;
      }
    } else {
      if (gCardSlots[0][n].m_count) {
        if (!mode) {
          sprintf(buf, gCardDirPathFormat, gCardDirPath,
                  gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
          gCardDirCount[0] = gCardSlots[0][n].m_count;
          r = CardFileReadAll(
              buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header,
              0x200, 0);
        } else {
          r = CardSlot::RESULT_DIR_READ;
        }
      } else {
        r = CardSlot::RESULT_NO_FILES;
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
      if (r == CardSlot::RESULT_DONE && CardDirMore()) {
        gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_title =
            gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_headerTitle;
        gCardDirIndex[0]++;
        if (gCardDirIndex[0] != gCardSlots[0][n].m_gameCount) {
          sprintf(buf, gCardDirPathFormat, gCardDirPath,
                  gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
          r = CardFileReadAll(
              buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header,
              0x200, 0x10);
        } else {
          r = CardSlot::RESULT_DIR_READ;
        }
      }
    } else {
      {
        // In $a0 too (pinned, as the other arm's)
        register int c asm("$4") = gCardSlots[0][n].m_count;

        gCardDirCount[0] = c;
      }
      if (r == CardSlot::RESULT_DONE && CardDirMore()) {
        gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_title =
            gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_headerTitle;
        gCardDirIndex[0]++;
        if (gCardDirIndex[0] != gCardSlots[0][n].m_count) {
          sprintf(buf, gCardDirPathFormat, gCardDirPath,
                  gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_name);
          r = CardFileReadAll(
              buf, (int *)gCardSlots[0][n].m_dir[gCardDirIndex[0]].m_header,
              0x200, 0x10);
        } else {
          r = CardSlot::RESULT_DIR_READ;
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
extern "C" const char gCardDirPatternFormat[4]
    __attribute__((section(".rodata"))) = "%s*";
extern "C" const char gCardDirPathFormat[8]
    __attribute__((section(".rodata"))) = "%s%s";

/* The slots made idle. */
int CardInit(void) {
  int i;

  for (i = 0; i < 1; i++) {
    gCardSlots[0][i].m_state = CardSlot::STATE_IDLE;
    gCardSlots[0][i].m_result = CardSlot::RESULT_BUSY;
    gCardSlots[0][i].m_status = CardSlot::EVENT_NONE;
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
  if (gCardSlots[0][n].m_state == CardSlot::STATE_IDLE) {
    gCardSlots[0][n].m_state = CardSlot::STATE_CHECK;
    gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

/* A load (STATE_LOAD) on slot n, if it's idle. */
int CardRequestLoad(int n, char *a, u8 *b, int c) {
  if (gCardSlots[0][n].m_state == CardSlot::STATE_IDLE) {
    gCardSlots[0][n].m_text = a;
    gCardSlots[0][n].m_buf = b;
    gCardSlots[0][n].m_size = c;
    gCardSlots[0][n].m_state = CardSlot::STATE_LOAD;
    gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

/* A save (STATE_SAVE) on slot n, if it's idle. */
int CardRequestSave(int n, char *a, char *b, u8 *c, int d) {
  if (gCardSlots[0][n].m_state == CardSlot::STATE_IDLE) {
    gCardSlots[0][n].m_saveName = a;
    gCardSlots[0][n].m_text = b;
    gCardSlots[0][n].m_buf = c;
    gCardSlots[0][n].m_size = d;
    gCardSlots[0][n].m_state = CardSlot::STATE_SAVE;
    gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

int CardErase(int n, char *name) { return CardFileErase(n, name); }

/* A format (STATE_FORMAT) on slot n, if it's idle. */
int CardRequestFormat(int n) {
  if (gCardSlots[0][n].m_state == CardSlot::STATE_IDLE) {
    gCardSlots[0][n].m_state = CardSlot::STATE_FORMAT;
    gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

int CardFreeSpace(int n) { return gCardSlots[0][n].m_free; }

/* Slot n's state, a load's steps as STATE_LOAD, a save's as STATE_SAVE. */
int CardState(int n) {
  switch (gCardSlots[0][n].m_state) {
  case CardSlot::STATE_LOAD_WAIT:
  case CardSlot::STATE_LOAD:
    return CardSlot::STATE_LOAD;
  case CardSlot::STATE_SAVE:
  case CardSlot::STATE_SAVE_WAIT:
    return CardSlot::STATE_SAVE;
  }
  return gCardSlots[0][n].m_state;
}

void CardCancel(int n) {
  gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
  gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
}

void CardSetGameOnly(int v) { gCardGameOnly[0] = v; }

extern "C" {
int _card_info(int chan);
int _card_clear(int chan);
int _card_load(int chan);
int _card_read(int chan, int block, u8 *buf);
int _card_chan(void);
int format(char *name);
}
extern int gCardLastError[];
extern "C" const char D_800B7BFC[8] __attribute__((section(".rodata"))) =
    "%d %d\n";
// "%d %d\n" in .rodata (a literal this short goes to .sdata), defined before
// CardUpdate's literals and read through an unsized alias: read as the 8-byte
// array above, it's addressed from .rodata and CardUpdate's literals after it
// move 8 bytes on (tried)
extern "C" const char D_800B7BFC_r[] __asm__("D_800B7BFC");

// (*(CardSlot **)gCardSlots)[n] in STATE_READ_DIR and STATE_INFO_WAIT: read
// through a cast pointer, not as the array's element, the base is a scalar to
// GCC 2.91's alias rules (not MEM_IN_STRUCT_P), so the field stores after the
// test don't make it load the base again, as the original's don't. STATE_LOAD
// is written before STATE_LOAD_WAIT and STATE_FORMAT_CHECK's cases in their
// code's order (TIMEOUT/NEW_CARD, IOE, ERROR/5): the original's blocks are in
// that order
/* A memory card slot's state machine stepped: the request it's running
 * moved on a step; returns the slot's result (the card's status when idle). */
int CardUpdate(int n, int *out) {
  int r;

  switch (gCardSlots[0][n].m_state) {
  case CardSlot::STATE_CHECK:
    CardSwReset();
    gCardInfoTries[0] = 30;
    if (!_card_info(gCardNames[n])) {
      gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    } else {
      gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
      gCardSlots[0][n].m_state = CardSlot::STATE_CHECK_WAIT;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_CHECK_WAIT:
    if ((gCardSlots[0][n].m_status = CardSwResult()) != CardSlot::EVENT_NONE) {
      switch (gCardSlots[0][n].m_status) {
      case CardSlot::EVENT_IOE:
        gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
        gCardSlots[0][n].m_state = CardSlot::STATE_CLEAR;
        break;
      case CardSlot::EVENT_ERROR:
        gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
        gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
        break;
      case CardSlot::EVENT_TIMEOUT:
        CardSwReset();
        _card_info(gCardNames[n]);
        if (--gCardInfoTries[0] < 0) {
          gCardSlots[0][n].m_result = CardSlot::RESULT_NO_CARD;
          gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
        }
        break;
      case CardSlot::EVENT_NEW_CARD:
        gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
        gCardSlots[0][n].m_state = CardSlot::STATE_CLEAR;
        break;
      }
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_CLEAR:
    CardHwReset();
    if (!_card_clear(gCardNames[n])) {
      gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    } else {
      gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
      gCardSlots[0][n].m_state = CardSlot::STATE_CLEAR_WAIT;
      gCardSlots[0][n].m_46C8 = 1;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_CLEAR_WAIT:
    if ((gCardSlots[0][n].m_status = CardHwResult()) != CardSlot::EVENT_NONE) {
      switch (gCardSlots[0][n].m_status) {
      case CardSlot::EVENT_IOE:
        gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
        gCardSlots[0][n].m_state = CardSlot::STATE_LOAD_DIR;
        break;
      case CardSlot::EVENT_ERROR:
      case CardSlot::EVENT_NEW_CARD:
        gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
        gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
        break;
      case CardSlot::EVENT_TIMEOUT:
        gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
        gCardSlots[0][n].m_state = CardSlot::STATE_LOAD_DIR;
        break;
      }
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_LOAD_DIR:
    CardEventsClear();
    CardSwReset();
    gCardSlots[0][n].m_46C8 = 0;
    if (!_card_load(gCardNames[n])) {
      gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    } else {
      gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
      gCardSlots[0][n].m_state = CardSlot::STATE_LOAD_DIR_WAIT;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_LOAD_DIR_WAIT:
    if ((gCardSlots[0][n].m_status = CardSwResult()) != CardSlot::EVENT_NONE) {
      switch (gCardSlots[0][n].m_status) {
      case CardSlot::EVENT_IOE:
        gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
        gCardSlots[0][n].m_state = CardSlot::STATE_READ_DIR;
        break;
      case CardSlot::EVENT_ERROR:
        gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
        gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
        break;
      case CardSlot::EVENT_TIMEOUT:
        gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
        gCardSlots[0][n].m_state = CardSlot::STATE_READ_DIR;
        break;
      case CardSlot::EVENT_NEW_CARD:
        gCardSlots[0][n].m_result = CardSlot::RESULT_UNFORMATTED;
        gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
        break;
      }
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_READ_DIR:
    if ((gCardSlots[0][n].m_result = CardDirRead(n, out, 0)) != 0xE) {
      *out = 0;
      gCardSlots[0][n].m_state = CardSlot::STATE_READ_DIR_WAIT;
    }
    if ((*(CardSlot **)gCardSlots)[n].m_result == CardSlot::RESULT_NO_FILES) {
      (*(CardSlot **)gCardSlots)[n].m_state = CardSlot::STATE_IDLE;
    }
    r = (*(CardSlot **)gCardSlots)[n].m_result;
    break;
  case CardSlot::STATE_READ_DIR_WAIT:
    if ((gCardSlots[0][n].m_result = CardDirRead(n, out, 1)) ==
        CardSlot::RESULT_DIR_READ) {
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_LOAD:
    if ((gCardSlots[0][n].m_result = CardFileRead(
             n, gCardSlots[0][n].m_text, (int *)gCardSlots[0][n].m_buf,
             gCardSlots[0][n].m_size, 0)) == 0) {
      *out = 0;
      gCardSlots[0][n].m_state = CardSlot::STATE_LOAD_WAIT;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_LOAD_WAIT:
    if ((gCardSlots[0][n].m_result = CardFileRead(n, 0, out, 0, 1)) != 0) {
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_SAVE:
    if ((gCardSlots[0][n].m_result = CardFileSave(
             n, gCardSlots[0][n].m_saveName, gCardSlots[0][n].m_text,
             gCardSlots[0][n].m_buf, gCardSlots[0][n].m_size, 0)) == 0) {
      *out = 0;
      gCardSlots[0][n].m_state = CardSlot::STATE_SAVE_WAIT;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_SAVE_EXISTING:
    if ((gCardSlots[0][n].m_result = CardFileSave(
             n, gCardSlots[0][n].m_saveName, gCardSlots[0][n].m_text,
             gCardSlots[0][n].m_buf, gCardSlots[0][n].m_size, 0x20)) == 0) {
      *out = 0;
      gCardSlots[0][n].m_state = CardSlot::STATE_SAVE_WAIT;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_SAVE_WAIT:
    if ((gCardSlots[0][n].m_result = CardFileSave(n, 0, 0, (u8 *)out, 0, 1)) !=
        0) {
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_FORMAT:
    sprintf(gCardSlots[0][n].m_path, gCardRootFormat, gCardNames[n]);
    CardEventsClear();
    CardHwReset();
    gCardSlots[0][n].m_status = format(gCardSlots[0][n].m_path);
    printf(D_800B7BFC_r, gCardHwCounts[0], gCardSlots[0][n].m_status);
    if (gCardHwCounts[0] != 0x24 && gCardHwCounts[0] != 0x48 &&
        !gCardHwResult[0]) {
      memset(gCardSlots[0][n].m_block.m_raw, 0, 0x2000);
      gCardSlots[0][n].m_status = CardSlot::EVENT_ERROR;
      gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    } else {
      printf("Format pOK\n");
      gCardSlots[0][n].m_status = gCardHwResult[0];
      switch (gCardSlots[0][n].m_status) {
      case CardSlot::EVENT_TIMEOUT:
      case CardSlot::EVENT_NEW_CARD:
        gCardSlots[0][n].m_result = CardSlot::RESULT_NO_CARD;
        gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
        printf("Format No card\n");
        break;
      case CardSlot::EVENT_IOE:
        CardHwReset();
        if (!_card_read(gCardNames[n], 0,
                        (u8 *)gCardSlots[0][n].m_block.m_raw)) {
          gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
          gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
          printf("Format Error\n");
        } else {
          gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
          gCardSlots[0][n].m_state = CardSlot::STATE_FORMAT_CHECK;
        }
        break;
      }
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_FORMAT_WAIT:
    CardHwResult();
    break;
  case CardSlot::STATE_FORMAT_CHECK:
    CardHwResult();
    switch (gCardSlots[0][n].m_status) {
    case CardSlot::EVENT_TIMEOUT:
    case CardSlot::EVENT_NEW_CARD:
      gCardSlots[0][n].m_result = CardSlot::RESULT_NO_CARD;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
      break;
    case CardSlot::EVENT_IOE:
      gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
      break;
    case CardSlot::EVENT_ERROR:
    case 5: // no event gives 5
      gCardSlots[0][n].m_result = CardSlot::RESULT_FORMAT_FAILED;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
      break;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_INFO:
    CardSwReset();
    if (!_card_info(gCardNames[n])) {
      gCardSlots[0][n].m_result = CardSlot::RESULT_ERROR;
      gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
    } else {
      gCardSlots[0][n].m_result = CardSlot::RESULT_BUSY;
      gCardSlots[0][n].m_state = CardSlot::STATE_INFO_WAIT;
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_INFO_WAIT:
    if ((gCardSlots[0][n].m_status = CardSwResult()) != CardSlot::EVENT_NONE) {
      if ((*(CardSlot **)gCardSlots)[n].m_status) {
        (*(CardSlot **)gCardSlots)[n].m_result = CardSlot::RESULT_BUSY;
        (*(CardSlot **)gCardSlots)[n].m_state = CardSlot::STATE_CHECK_WAIT;
      } else {
        gCardSlots[0][n].m_result = CardSlot::RESULT_DONE;
        gCardSlots[0][n].m_state = CardSlot::STATE_IDLE;
      }
    }
    r = gCardSlots[0][n].m_result;
    break;
  case CardSlot::STATE_IDLE:
    if (gCardPollFrames[0] > 10) {
      gCardPollFrames[0] = 0;
      D_800D60BC[0] = 30;
      CardSwReset();
      _card_info(gCardNames[n]);
    } else {
      gCardSlots[0][n].m_status = CardSwResult();
      switch (gCardSlots[0][n].m_status) {
      case CardSlot::EVENT_NONE:
        r = CardSlot::RESULT_BUSY;
        break;
      case CardSlot::EVENT_IOE:
        r = CardSlot::RESULT_DONE;
        gCardLastError[0] = 0;
        break;
      case CardSlot::EVENT_ERROR:
        r = CardSlot::RESULT_ERROR;
        printf("ERROR:[%d,%d](%d)\n", gCardChan[0], _card_chan(),
               gCardLastError[0]);
        gCardLastError[0] = 0;
        break;
      case CardSlot::EVENT_TIMEOUT:
        r = CardSlot::RESULT_NO_CARD;
        break;
      case CardSlot::EVENT_NEW_CARD:
        r = CardSlot::RESULT_DONE;
        if (gCardChan[0] == (int)gCardNames[n]) {
          r = CardSlot::RESULT_NEW_CARD;
        }
        break;
      }
    }
    gCardPollFrames[0]++;
    break;
  }
  if (gCardSlots[0][n].m_state != CardSlot::STATE_IDLE) {
    gCardLastError[0] = 0;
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
int gCardGameOnly[1] = {0}; /* list only the game's files */
/* The cards' ports, printed as "bu%02x" (memcard.h's gCardNames) */
int gCardNames[8] = {0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13};
/* The ranges of characters with Shift-JIS glyphs: their first glyph, their
 * first character */
SjisRange gSjisRanges[3] = {
    {0x824F, 0x0030},
    {0x8260, 0x0041},
    {0x8281, 0x0061},
};
/* The punctuation's glyphs */
unsigned short gSjisPunct[52] = {
    0x8140, 0x8149, 0x8168, 0x8194, 0x8190, 0x8193, 0x8195, 0x8166, 0x8169,
    0x816A, 0x8196, 0x817B, 0x8143, 0x817C, 0x8144, 0x815E, 0x8146, 0x8147,
    0x8171, 0x8181, 0x8172, 0x8148, 0x8197, 0x816D, 0x818F, 0x816E, 0x814F,
    0x8151, 0x8165, 0x816F, 0x8162, 0x8170, 0x8150, 0x0000, 0x2120, 0x2322,
    0x2524, 0x2726, 0x2928, 0x2B2A, 0x2D2C, 0x2F2E, 0x3B3A, 0x3D3C, 0x3F3E,
    0x5B40, 0x5D5C, 0x5F5E, 0x7B60, 0x7D7C, 0x007E, 0x0000,
};
int gCardLastError[1] = {0};  /* the last error (chunk_73) */
int gCardPollFrames[1] = {0}; /* frames since the card's status was asked */

int gCardRdFd[1];
int gCardRdPos[1];
int gCardRdLeft[1];
int gCardRdTries[1];
int gCardRdEvents[1];
u8 *gCardRdBuf[1];
int gCardRdStart[1];
int gCardWrFd[1];
int gCardWrPos[1];
int gCardWrLeft[1];
int gCardWrTries[1];
int gCardWrCheck[1];
int gCardWrEvents[1];
u8 *gCardWrSrc[1];
int gCardWrStart[1];
int gCardAllFd[1];
int gCardAllSize[1];
int gCardAllTries[1];
int gCardAllEvents[1];
u8 *gCardAllBuf[1];
int gCardDirIndex[2];
char gCardDirPath[8];
int gCardDirCount[1];
CardIcon *gCardIcon[1];
int gCardChan[1];
int gCardHwEvTimeout[1];
int gCardSwEvTimeout[1];
int gCardHwEvIoe[1];
int gCardSwEvIoe[1];
int gCardHwEvNewCard[1];
int gCardSwEvNewCard[1];
char *gCardTitle[1];
int gCardInfoTries[1];
volatile int gCardSwResult[1];
CardSlot *gCardSlots[2];
volatile int gCardSwCounts[4];
int gCardHwEvError[1];
u32 gCardSum[1];
int gCardSwEvError[1];
int D_800D60BC[1];
volatile int gCardHwResult[2];
volatile int gCardHwCounts[4];
char *gCardPrefix[2];
}
