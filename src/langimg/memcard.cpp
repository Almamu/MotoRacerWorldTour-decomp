#include "langimg/memcard.h"
#include "common.h"
#include "langimg/strutil.h"
#include <libapi.h>
#include <libcard.h>
#include <stdio.h>
#include <sys/file.h>

/* The memory cards, from Card::SwOnIoe on: chunk_72 is cut on both sides of
 * Card::CharToSjis (chunk_72b, docs/matching/issue-73-langimg-chunk72.md). */

void Card::SwOnIoe(void) {
  int channel = _card_chan();

  s_swResult[0] = CardSlot::EVENT_IOE;
  s_chan[0] = channel;
  s_swCounts[CardSlot::EVENT_IOE]++;
}

void Card::SwOnError(void) {
  int channel = _card_chan();

  s_swResult[0] = CardSlot::EVENT_ERROR;
  s_chan[0] = channel;
  s_swCounts[CardSlot::EVENT_ERROR]++;
}

void Card::SwOnTimeout(void) {
  int channel = _card_chan();

  s_swResult[0] = CardSlot::EVENT_TIMEOUT;
  s_chan[0] = channel;
  s_swCounts[CardSlot::EVENT_TIMEOUT]++;
}

void Card::SwOnNewCard(void) {
  int channel = _card_chan();

  s_swResult[0] = CardSlot::EVENT_NEW_CARD;
  s_chan[0] = channel;
  s_swCounts[CardSlot::EVENT_NEW_CARD]++;
}

void Card::HwOnIoe(void) {
  int channel = _card_chan();

  s_hwResult[0] = CardSlot::EVENT_IOE;
  s_chan[0] = channel;
  s_hwCounts[CardSlot::EVENT_IOE]++;
}

void Card::HwOnError(void) {
  int channel = _card_chan();

  s_hwResult[0] = CardSlot::EVENT_ERROR;
  s_chan[0] = channel;
  s_hwCounts[CardSlot::EVENT_ERROR]++;
}

void Card::HwOnTimeout(void) {
  int channel = _card_chan();

  s_hwResult[0] = CardSlot::EVENT_TIMEOUT;
  s_chan[0] = channel;
  s_hwCounts[CardSlot::EVENT_TIMEOUT]++;
}

void Card::HwOnNewCard(void) {
  int channel = _card_chan();

  s_hwResult[0] = CardSlot::EVENT_NEW_CARD;
  s_chan[0] = channel;
  s_hwCounts[CardSlot::EVENT_NEW_CARD]++;
}

/* The events' counts cleared. */
void Card::EventsClear(void) {
  int i;

  for (i = 0; i < CARD_SLOT_EVENT_COUNT; i++) {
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
  s_swResult[0] = CardSlot::EVENT_NONE;
}

void Card::HwReset(void) {
  TestEvent(s_hwEvIoe[0]);
  TestEvent(s_hwEvError[0]);
  TestEvent(s_hwEvTimeout[0]);
  TestEvent(s_hwEvNewCard[0]);
  s_hwResult[0] = CardSlot::EVENT_NONE;
}

int Card::SwResult(void) { return s_swResult[0]; }

int Card::HwResult(void) { return s_hwResult[0]; }

// The card's paths' format (chunk_73 reads it), then an empty string nothing
// reads: this file's last .rodata
char gCardSlotFileFormat[] __attribute__((section(".rodata"))) = "bu%02x:%s%s";
char gUnreadCardEmptyString[] __attribute__((section(".rodata"))) = "";

/* A file read from a card slot, a sector of CARD_SECTOR_SIZE bytes at a time,
 * each ending with the sum of what came before: flags 0 opens it and starts on
 * the first sector; flags 1 polls the sector's read, checks its sum, starts on
 * the next (or tries again up to four times) and gives the progress in
 * thousandths. Returns a CardSlot::RESULT_*: BUSY while reading, DONE, NO_CARD,
 * ERROR, BAD_SUM or NOT_OPENED. */
int Card::FileRead(int slot, char *name, int *buf, int size, int flags) {
  char path[0x20];
  int result = CardSlot::RESULT_BUSY;
  int *file;
  u32 sum;

  sprintf(path, gCardSlotFileFormat, s_ports[slot], s_prefix[0], name);
  switch (flags & CARD_FILE_STEP_MASK) {
  case FILE_START:
    SwReset();
    HwReset();
    file = s_readFd;
    if ((*file = open(path, O_RDONLY | O_NOBUF | O_NOWAIT)) >= 0) {
      int sectors = (size + CARD_SECTOR_SIZE - 1) / CARD_SECTOR_SIZE;

      s_readLeft[0] = sectors;
      s_readBuf[0] = (u8 *)buf;
      s_readEvents[0] = sectors * CARD_READ_SECTOR_EVENTS;
      s_readPos[0] = 0;
      EventsClear();
      s_sum[0] = 0;
      goto next;
    }
    result = CardSlot::RESULT_NOT_OPENED;
    break;
  case FILE_POLL:
    switch (s_swResult[0]) {
    case CardSlot::EVENT_NONE:
      result = CardSlot::RESULT_BUSY;
      break;
    case CardSlot::EVENT_NEW_CARD:
      result = CardSlot::RESULT_ERROR;
      break;
    case CardSlot::EVENT_ERROR:
      result = CardSlot::RESULT_ERROR;
      goto retry;
    case CardSlot::EVENT_TIMEOUT:
      result = CardSlot::RESULT_NO_CARD;
      break;
    case CardSlot::EVENT_IOE: {
      sum = Crc32(s_readBuf[0], CARD_SECTOR_DATA, s_sum[0]);

      if (sum != ((CardSector *)s_readBuf[0])->m_sum) {
        result = CardSlot::RESULT_BAD_SUM;
      retry:
        if (s_readTries[0]) {
          s_readTries[0]--;
          s_readEvents[0] += s_hwCounts[CardSlot::EVENT_IOE] - s_readStart[0];
          goto again;
        }
      } else if (--s_readLeft[0]) {
        s_sum[0] = sum;
        s_readBuf[0] += CARD_SECTOR_DATA;
        s_readPos[0] += CARD_SECTOR_SIZE;
      next:
        s_readTries[0] = CARD_FILE_TRIES;
      again:
        SwReset();
        s_readStart[0] = s_hwCounts[CardSlot::EVENT_IOE];
        lseek(s_readFd[0], s_readPos[0], SEEK_SET);
        result = CardSlot::RESULT_BUSY;
        read(s_readFd[0], s_readBuf[0], CARD_SECTOR_SIZE);
      } else {
        result = CardSlot::RESULT_DONE;
      }
      break;
    }
    }
    if (buf) {
      *buf = Card::s_hwCounts[CardSlot::EVENT_IOE] * CARD_PROGRESS_SCALE /
             Card::s_readEvents[0];
    }
    break;
  }
  if (result && result != CardSlot::RESULT_NOT_OPENED) {
    close(s_readFd[0]);
  }
  return result;
}

/* A file written to a card slot, CARD_SECTOR_DATA bytes at a time, each block
 * with the sum of what came before and read back to check it: flags 0 opens it
 * and starts on the first block; flags 1 polls the write or the read, moves on
 * (or tries again up to four times) and gives the progress in thousandths.
 * Returns a CardSlot::RESULT_*: BUSY while writing, DONE, NO_CARD, ERROR,
 * BAD_SUM or NOT_OPENED. */
int Card::FileWrite(int slot, char *path, u8 *hdr, int size, int flags) {
  u32 sum = 0;
  int result = CardSlot::RESULT_BUSY;
  int *file;

  switch (flags & CARD_FILE_STEP_MASK) {
  case FILE_START:
    SwReset();
    HwReset();
    file = s_writeFd;
    if ((*file = open(path, O_RDWR | O_NOBUF | O_NOWAIT)) >= 0) {
      s_writeSrc[0] = hdr;
      s_writePos[0] = 0;
      s_writeLeft[0] = (size + CARD_SECTOR_DATA - 4) / CARD_SECTOR_DATA;
      s_writeEvents[0] = s_writeLeft[0] * CARD_WRITE_BLOCK_EVENTS;
      EventsClear();
      s_sum[0] = 0;
      goto next;
    }
    result = CardSlot::RESULT_NOT_OPENED;
    break;
  case FILE_POLL:
    switch (s_swResult[0]) {
    case CardSlot::EVENT_NONE:
      result = CardSlot::RESULT_BUSY;
      break;
    case CardSlot::EVENT_NEW_CARD:
      result = CardSlot::RESULT_ERROR;
      break;
    case CardSlot::EVENT_ERROR:
      result = CardSlot::RESULT_ERROR;
      goto retry;
    case CardSlot::EVENT_TIMEOUT:
      result = CardSlot::RESULT_NO_CARD;
      break;
    case CardSlot::EVENT_IOE:
      if (!s_writeCheck[0]) {
        s_writeTries[0] = CARD_FILE_TRIES;
      reread:
        SwReset();
        s_writeStart[0] = s_hwCounts[CardSlot::EVENT_IOE];
        lseek(s_writeFd[0], s_writePos[0], SEEK_SET);
        result = CardSlot::RESULT_BUSY;
        read(s_writeFd[0], s_slots[slot].m_block.m_sector.m_data,
             CARD_SECTOR_SIZE);
        s_writeCheck[0] = 1;
      } else {
        sum = Crc32(s_slots[slot].m_block.m_sector.m_data, CARD_SECTOR_DATA,
                    s_sum[0]);
        if (sum != s_slots[slot].m_block.m_sector.m_sum) {
          result = CardSlot::RESULT_BAD_SUM;
        retry:
          if (s_writeTries[0]) {
            s_writeTries[0]--;
            if (s_writeCheck[0]) {
              s_writeEvents[0] +=
                  s_hwCounts[CardSlot::EVENT_IOE] - s_writeStart[0];
              goto reread;
            }
            s_writeEvents[0] +=
                s_hwCounts[CardSlot::EVENT_IOE] - s_writeStart[0];
            goto rewrite;
          }
        } else if (--s_writeLeft[0]) {
          s_sum[0] = s_slots[slot].m_block.m_sector.m_sum;
          s_writeSrc[0] += CARD_SECTOR_DATA;
          s_writePos[0] += CARD_SECTOR_SIZE;
        next:
          s_writeTries[0] = CARD_FILE_TRIES;
          sum = Crc32(s_writeSrc[0], CARD_SECTOR_DATA, s_sum[0]);
        rewrite: {
          u32 *dst = s_slots[slot].m_block.m_sector.m_data;
          u32 *src = (u32 *)s_writeSrc[0];

          s_writeCheck[0] = 0;
          do {
            *dst++ = *src++;
          } while (dst < &s_slots[slot].m_block.m_sector.m_sum);
        }
          result = CardSlot::RESULT_BUSY;
          s_slots[slot].m_block.m_sector.m_sum = sum;
          SwReset();
          s_writeStart[0] = s_hwCounts[CardSlot::EVENT_IOE];
          lseek(s_writeFd[0], s_writePos[0], SEEK_SET);
          write(s_writeFd[0], s_slots[slot].m_block.m_sector.m_data,
                CARD_SECTOR_SIZE);
        } else {
          result = CardSlot::RESULT_DONE;
        }
      }
      break;
    }
    if (hdr) {
      *(int *)hdr = Card::s_hwCounts[CardSlot::EVENT_IOE] *
                    CARD_PROGRESS_SCALE / Card::s_writeEvents[0];
    }
    break;
  }
  if (result && result != CardSlot::RESULT_NOT_OPENED) {
    close(s_writeFd[0]);
  }
  return result;
}
