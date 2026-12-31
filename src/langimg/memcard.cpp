#include "langimg/memcard.h"
#include "common.h"
#include "langimg/archive.h"
#include "langimg/display.h"
#include "langimg/gamestate.h"
#include "langimg/loading.h"
#include "langimg/strutil.h"
#include "langimg/vrm.h"
#include <libapi.h>
#include <libcard.h>
#include <stdio.h>
#include <sys/file.h>

/* The memory cards, from Card::SwOnIoe on: chunk_72 is cut on both sides of
 * Card::CharToSjis (chunk_72b, docs/matching/issue-73-langimg-chunk72.md). */

void Card::SwOnIoe(void) {
  int ch = _card_chan();

  s_swResult[0] = 0;
  s_chan[0] = ch;
  s_swCounts[0]++;
}

void Card::SwOnError(void) {
  int ch = _card_chan();

  s_swResult[0] = 1;
  s_chan[0] = ch;
  s_swCounts[1]++;
}

void Card::SwOnTimeout(void) {
  int ch = _card_chan();

  s_swResult[0] = 2;
  s_chan[0] = ch;
  s_swCounts[2]++;
}

void Card::SwOnNewCard(void) {
  int ch = _card_chan();

  s_swResult[0] = 3;
  s_chan[0] = ch;
  s_swCounts[3]++;
}

void Card::HwOnIoe(void) {
  int ch = _card_chan();

  s_hwResult[0] = 0;
  s_chan[0] = ch;
  s_hwCounts[0]++;
}

void Card::HwOnError(void) {
  int ch = _card_chan();

  s_hwResult[0] = 1;
  s_chan[0] = ch;
  s_hwCounts[1]++;
}

void Card::HwOnTimeout(void) {
  int ch = _card_chan();

  s_hwResult[0] = 2;
  s_chan[0] = ch;
  s_hwCounts[2]++;
}

void Card::HwOnNewCard(void) {
  int ch = _card_chan();

  s_hwResult[0] = 3;
  s_chan[0] = ch;
  s_hwCounts[3]++;
}

/* The events' counts cleared. */
void Card::EventsClear(void) {
  int i;

  for (i = 0; i < 4; i++) {
    s_swCounts[i] = s_hwCounts[i] = 0;
  }
}

/* The card's events opened (their handlers above), then enabled. */
void Card::EventsOpen(void) {
  EnterCriticalSection();
  s_swEvIoe[0] = OpenEvent(SwCARD, EvSpIOE, EvMdINTR, SwOnIoe);
  s_swEvError[0] = OpenEvent(SwCARD, EvSpERROR, EvMdINTR, SwOnError);
  s_swEvTimeout[0] = OpenEvent(SwCARD, EvSpTIMOUT, EvMdINTR, SwOnTimeout);
  s_swEvNewCard[0] = OpenEvent(SwCARD, EvSpNEW, EvMdINTR, SwOnNewCard);
  s_hwEvIoe[0] = OpenEvent(HwCARD, EvSpIOE, EvMdINTR, HwOnIoe);
  s_hwEvError[0] = OpenEvent(HwCARD, EvSpERROR, EvMdINTR, HwOnError);
  s_hwEvTimeout[0] = OpenEvent(HwCARD, EvSpTIMOUT, EvMdINTR, HwOnTimeout);
  s_hwEvNewCard[0] = OpenEvent(HwCARD, EvSpNEW, EvMdINTR, HwOnNewCard);
  ExitCriticalSection();
  EnableEvent(s_swEvIoe[0]);
  EnableEvent(s_swEvError[0]);
  EnableEvent(s_swEvTimeout[0]);
  EnableEvent(s_swEvNewCard[0]);
  EnableEvent(s_hwEvIoe[0]);
  EnableEvent(s_hwEvError[0]);
  EnableEvent(s_hwEvTimeout[0]);
  EnableEvent(s_hwEvNewCard[0]);
}

/* The card's events closed. */
void Card::EventsClose(void) {
  DisableEvent(s_swEvIoe[0]);
  DisableEvent(s_swEvError[0]);
  DisableEvent(s_swEvTimeout[0]);
  DisableEvent(s_swEvNewCard[0]);
  DisableEvent(s_hwEvIoe[0]);
  DisableEvent(s_hwEvError[0]);
  DisableEvent(s_hwEvTimeout[0]);
  DisableEvent(s_hwEvNewCard[0]);
  EnterCriticalSection();
  CloseEvent(s_swEvIoe[0]);
  CloseEvent(s_swEvError[0]);
  CloseEvent(s_swEvTimeout[0]);
  CloseEvent(s_swEvNewCard[0]);
  CloseEvent(s_hwEvIoe[0]);
  CloseEvent(s_hwEvError[0]);
  CloseEvent(s_hwEvTimeout[0]);
  CloseEvent(s_hwEvNewCard[0]);
  ExitCriticalSection();
}

void Card::SwReset(void) {
  TestEvent(s_swEvIoe[0]);
  TestEvent(s_swEvError[0]);
  TestEvent(s_swEvTimeout[0]);
  TestEvent(s_swEvNewCard[0]);
  s_swResult[0] = -1;
}

void Card::HwReset(void) {
  TestEvent(s_hwEvIoe[0]);
  TestEvent(s_hwEvError[0]);
  TestEvent(s_hwEvTimeout[0]);
  TestEvent(s_hwEvNewCard[0]);
  s_hwResult[0] = -1;
}

int Card::SwResult(void) { return s_swResult[0]; }

int Card::HwResult(void) { return s_hwResult[0]; }

// The card's paths' format (chunk_73 reads it), then an empty string nothing
// reads: this file's last .rodata
char gCardSlotFileFormat[] __attribute__((section(".rodata"))) = "bu%02x:%s%s";
char gUnreadCardEmptyString[] __attribute__((section(".rodata"))) = "";

/* A file read from card n, a sector of 0x800 bytes at a time, each ending
 * with the sum of what came before: flags 0 opens it and starts on the first
 * sector; flags 1 polls the sector's read, checks its sum, starts on the next
 * (or tries again up to four times) and gives the progress in thousandths.
 * Returns a CardSlot::RESULT_*: BUSY while reading, DONE, NO_CARD, ERROR,
 * BAD_SUM or NOT_OPENED. */
int Card::FileRead(int n, char *name, int *buf, int size, int flags) {
  char path[0x20];
  int r = CardSlot::RESULT_BUSY;
  int *fd;
  u32 sum;

  sprintf(path, gCardSlotFileFormat, s_ports[n], s_prefix[0], name);
  switch (flags & 0xF) {
  case 0:
    SwReset();
    HwReset();
    fd = s_readFd;
    if ((*fd = open(path, O_RDONLY | O_NOBUF | O_NOWAIT)) >= 0) {
      int s = (size + 0x7FF) / 0x800;

      s_readLeft[0] = s;
      s_readBuf[0] = (u8 *)buf;
      s_readEvents[0] = s * 16;
      s_readPos[0] = 0;
      EventsClear();
      s_sum[0] = 0;
      goto next;
    }
    r = CardSlot::RESULT_NOT_OPENED;
    break;
  case 1:
    switch (s_swResult[0]) {
    case -1:
      r = CardSlot::RESULT_BUSY;
      break;
    case 3:
      r = CardSlot::RESULT_ERROR;
      break;
    case 1:
      r = CardSlot::RESULT_ERROR;
      goto retry;
    case 2:
      r = CardSlot::RESULT_NO_CARD;
      break;
    case 0: {
      sum = Crc32(s_readBuf[0], 0x7FC, s_sum[0]);

      if (sum != ((CardSector *)s_readBuf[0])->m_sum) {
        r = CardSlot::RESULT_BAD_SUM;
      retry:
        if (s_readTries[0]) {
          s_readTries[0]--;
          s_readEvents[0] += s_hwCounts[0] - s_readStart[0];
          goto again;
        }
      } else if (--s_readLeft[0]) {
        s_sum[0] = sum;
        s_readBuf[0] += 0x7FC;
        s_readPos[0] += 0x800;
      next:
        s_readTries[0] = 4;
      again:
        SwReset();
        s_readStart[0] = s_hwCounts[0];
        lseek(s_readFd[0], s_readPos[0], 0);
        r = CardSlot::RESULT_BUSY;
        read(s_readFd[0], s_readBuf[0], 0x800);
      } else {
        r = CardSlot::RESULT_DONE;
      }
      break;
    }
    }
    if (buf) {
      *buf = Card::s_hwCounts[0] * 1000 / Card::s_readEvents[0];
    }
    break;
  }
  if (r && r != CardSlot::RESULT_NOT_OPENED) {
    close(s_readFd[0]);
  }
  return r;
}

/* A file written to card n, 0x7FC bytes at a time, each block with the sum
 * of what came before and read back to check it: flags 0 opens it and starts
 * on the first block; flags 1 polls the write or the read, moves on (or
 * tries again up to four times) and gives the progress in thousandths.
 * Returns a CardSlot::RESULT_*: BUSY while writing, DONE, NO_CARD, ERROR,
 * BAD_SUM or NOT_OPENED. */
int Card::FileWrite(int n, char *path, u8 *hdr, int size, int flags) {
  u32 sum = 0;
  int r = CardSlot::RESULT_BUSY;
  int *fd;

  switch (flags & 0xF) {
  case 0:
    SwReset();
    HwReset();
    fd = s_writeFd;
    if ((*fd = open(path, O_RDWR | O_NOBUF | O_NOWAIT)) >= 0) {
      s_writeSrc[0] = hdr;
      s_writePos[0] = 0;
      s_writeLeft[0] = (size + 0x7F8) / 0x7FC;
      s_writeEvents[0] = s_writeLeft[0] * 33;
      EventsClear();
      s_sum[0] = 0;
      goto next;
    }
    r = CardSlot::RESULT_NOT_OPENED;
    break;
  case 1:
    switch (s_swResult[0]) {
    case -1:
      r = CardSlot::RESULT_BUSY;
      break;
    case 3:
      r = CardSlot::RESULT_ERROR;
      break;
    case 1:
      r = CardSlot::RESULT_ERROR;
      goto retry;
    case 2:
      r = CardSlot::RESULT_NO_CARD;
      break;
    case 0:
      if (!s_writeCheck[0]) {
        s_writeTries[0] = 4;
      reread:
        SwReset();
        s_writeStart[0] = s_hwCounts[0];
        lseek(s_writeFd[0], s_writePos[0], 0);
        r = CardSlot::RESULT_BUSY;
        read(s_writeFd[0], s_slots[n].m_block.m_sector.m_data, 0x800);
        s_writeCheck[0] = 1;
      } else {
        sum = Crc32(s_slots[n].m_block.m_sector.m_data, 0x7FC, s_sum[0]);
        if (sum != s_slots[n].m_block.m_sector.m_sum) {
          r = CardSlot::RESULT_BAD_SUM;
        retry:
          if (s_writeTries[0]) {
            s_writeTries[0]--;
            if (s_writeCheck[0]) {
              s_writeEvents[0] += s_hwCounts[0] - s_writeStart[0];
              goto reread;
            }
            s_writeEvents[0] += s_hwCounts[0] - s_writeStart[0];
            goto rewrite;
          }
        } else if (--s_writeLeft[0]) {
          s_sum[0] = s_slots[n].m_block.m_sector.m_sum;
          s_writeSrc[0] += 0x7FC;
          s_writePos[0] += 0x800;
        next:
          s_writeTries[0] = 4;
          sum = Crc32(s_writeSrc[0], 0x7FC, s_sum[0]);
        rewrite: {
          u32 *d = s_slots[n].m_block.m_sector.m_data;
          u32 *s = (u32 *)s_writeSrc[0];

          s_writeCheck[0] = 0;
          do {
            *d++ = *s++;
          } while (d < &s_slots[n].m_block.m_sector.m_sum);
        }
          r = CardSlot::RESULT_BUSY;
          s_slots[n].m_block.m_sector.m_sum = sum;
          SwReset();
          s_writeStart[0] = s_hwCounts[0];
          lseek(s_writeFd[0], s_writePos[0], 0);
          write(s_writeFd[0], s_slots[n].m_block.m_sector.m_data, 0x800);
        } else {
          r = CardSlot::RESULT_DONE;
        }
      }
      break;
    }
    if (hdr) {
      *(int *)hdr = Card::s_hwCounts[0] * 1000 / Card::s_writeEvents[0];
    }
    break;
  }
  if (r && r != CardSlot::RESULT_NOT_OPENED) {
    close(s_writeFd[0]);
  }
  return r;
}
