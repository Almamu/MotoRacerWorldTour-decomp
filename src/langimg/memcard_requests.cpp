#include "common.h"
#include "langimg/memcard.h"
#include "langimg/strutil.h"
#include "match.h"
#include <libapi.h>
#include <libcard.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>

extern char gCardSlotFileFormat[];
extern const char gCardPathFormat[]; // "%s%s%s", in .rodata (a literal this
                                     // short would go to .sdata)

// The literals Card::FileSave reads, in .rodata (defined after it, see
// gCardPathFormat)
extern const char gCardTitleFormat[];
extern const char gCardStrFormat[];
extern const char gCardSaveLogFormat[];

/* A file saved: its path from the card's name, the game's directory and the
 * name; unless the flags say otherwise, the card header filled in (the
 * title in Shift-JIS, the icon's palette and frames, the size in blocks)
 * and the file created first. */
int Card::FileSave(int slot, char *name, char *title, u8 *hdr, int size,
                   int flags) {
  char path[0x20];
  char text[0x40];

  sprintf(path, gCardSlotFileFormat, s_ports[slot], s_prefix[0], name);
  if (!(flags & CARD_FILE_STEP_MASK)) {
    s8 *textChar;
    u8 *titleChar;
    CardIcon *icon;
    u32 i;
    CardHeader *header = (CardHeader *)hdr;
    int blocks;

    if (title) {
      sprintf(text, gCardTitleFormat, s_title[0], title);
    } else {
      sprintf(text, gCardStrFormat, s_title[0]);
    }
    textChar = (s8 *)text;
    titleChar = header->m_title;
    MemFill(titleChar, 0, sizeof(header->m_title));
    MemFill(header->m_reserved, 0, sizeof(header->m_reserved));
    blocks = (size + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE;
    header->m_magic[0] = 'S';
    header->m_magic[1] = 'C';
    header->m_iconFlag = s_icon[0]->m_frames + CARD_ICON_FLAG;
    blocks *= CARD_BLOCK_SIZE;
    header->m_blocks = blocks / CARD_BLOCK_SIZE;
    while (*textChar) {
      int glyph = CharToSjis((u8)*textChar++);

      *titleChar++ = glyph >> 8;
      *titleChar++ = glyph;
    }
    icon = s_icon[0];
    header->m_clut = *icon->m_clut;
    for (i = 0; i < (u32)s_icon[0]->m_frames; i++) {
      header->m_frames[i] = *s_icon[0]->m_frame[i];
    }
    if (!(flags & FILE_NO_CREATE)) {
      int file;

      printf(gCardSaveLogFormat, path, (s8)header->m_blocks);
      // the blocks to take in the mode's high half (the BIOS's)
      file = open(path, ((s8)header->m_blocks << 16) | O_CREAT);
      if (file == -1) {
        return CardSlot::RESULT_NOT_CREATED;
      }
      if (close(file) == -1) {
        return CardSlot::RESULT_NOT_CLOSED;
      }
    }
  }
  return FileWrite(slot, path, hdr, size, flags);
}
extern const char gCardTitleFormat[8] __attribute__((section(".rodata"))) =
    "%s :%s";
extern const char gCardStrFormat[4] __attribute__((section(".rodata"))) = "%s";
extern const char gCardSaveLogFormat[24] __attribute__((section(".rodata"))) =
    "save filename : %s %d\n";

/* A file read from the card, in two steps: flags 0 opens it and starts the
 * read (the events cleared unless flags has 0x10); flags 1 polls the read's
 * event, tries again up to four times on an error and gives the progress in
 * thousandths. Returns a CardSlot::RESULT_*: BUSY while reading, DONE,
 * NO_CARD, ERROR or NOT_OPENED. */
int Card::FileReadAll(char *name, int *buf, int size, int flags) {
  int result = CardSlot::RESULT_BUSY;
  int *file;

  switch (flags & CARD_FILE_STEP_MASK) {
  case FILE_START:
    file = s_allFd;
    if ((*file = open(name, O_RDONLY | O_NOBUF | O_NOWAIT)) >= 0) {
      s_allSize[0] =
          (size + CARD_FRAME_SIZE - 1) / CARD_FRAME_SIZE * CARD_FRAME_SIZE;
      s_allBuf[0] = (u8 *)buf;
      s_allEvents[0] = s_allSize[0] / CARD_FRAME_SIZE;
      if (!(flags & FILE_KEEP_EVENTS)) {
        EventsClear();
      }
      s_allTries[0] = CARD_FILE_TRIES;
    again:
      SwReset();
      lseek(s_allFd[0], 0, SEEK_SET);
      read(s_allFd[0], s_allBuf[0], s_allSize[0]);
      result = CardSlot::RESULT_BUSY;
    } else {
      result = CardSlot::RESULT_NOT_OPENED;
    }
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
      if (s_allTries[0]) {
        s_allTries[0]--;
        s_allEvents[0] += s_allSize[0] / CARD_FRAME_SIZE;
        goto again;
      }
      break;
    case CardSlot::EVENT_TIMEOUT:
      result = CardSlot::RESULT_NO_CARD;
      break;
    case CardSlot::EVENT_IOE:
      result = CardSlot::RESULT_DONE;
      break;
    }
    if (buf) {
      *buf = Card::s_hwCounts[CardSlot::EVENT_IOE] * CARD_PROGRESS_SCALE /
             Card::s_allEvents[0];
    }
    break;
  }
  if (result && result != CardSlot::RESULT_NOT_OPENED) {
    close(s_allFd[0]);
  }
  return result;
}

/* A file erased from a card slot and taken out of its directory (the space it
 * took given back). */
int Card::FileErase(int slot, char *name) {
  char path[0x20];
  int erased;
  int i;

  sprintf(s_slots[slot].m_path, gCardSlotFileFormat, s_ports[slot], s_prefix[0],
          name);
  sprintf(path, gCardPathFormat, s_ports[slot], s_prefix[0], name);
  erased = erase(s_slots[slot].m_path);
  if (erased) {
    CardFile *entry, *kept;

    erased = 0;
    entry = kept = s_slots[slot].m_dir;
    for (i = 0; i < s_slots[slot].m_count; entry++, i++) {
      if (entry != kept) {
        *entry = *kept;
      }
      if (strcmp(entry->m_entry.name, path)) {
        kept++;
      } else {
        s_slots[slot].m_count--;
        s_slots[slot].m_free +=
            (entry->m_entry.size + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE
            << CARD_BLOCK_SHIFT;
        erased = 1;
      }
    }
  }
  return erased;
}

extern const char gCardPathFormat[8] __attribute__((section(".rodata"))) =
    "%s%s%s";
// Unused (it follows the format above)
extern const char gUnreadCardFileFormat[] __attribute__((section(".rodata"))) =
    "bu%02x:%s";

// A card's root, the next functions' format
char gCardRootFormat[] __attribute__((section(".rodata"))) = "bu%02x:";

extern const char
    gCardDirPatternFormat[]; // "%s*", in .rodata (defined after its use)
extern const char gCardDirPathFormat[]; // "%s%s"

// The polls' test of the index against the count, as the original compares it:
// the index loaded into $v1 and a copy of the count in $v0 (in the load's delay
// slot), the count itself in $a0. Both pinned and the copy kept by OPAQUE (a
// workaround): as pseudos, CSE and combine compare the count's own register,
// and sched1 moves the copy above the index's load (its boost for a pseudo set
// once); without either pin or the OPAQUE, 12 to 16 instructions differ.
inline int Card::DirMore(void) {
  register int index asm("$3") = s_dirIndex[0];
  register int count asm("$2") = s_dirCount[0];
  OPAQUE(count);
  return index != count;
}

/* Card n's directory read: mode 0 (or 2, without the headers) lists its
 * files (only the game's when Card::s_gameOnly is set), counts the free space
 * and starts reading the first file's header; mode 1 polls that read, keeps the
 * title and starts on the next file's, and gives the progress in
 * thousandths. Returns RESULT_DIR_READ when done, RESULT_NO_FILES with no
 * files. */
int Card::DirRead(int slot, int *out, int mode) {
  char pattern[0x20];
  int result = CardSlot::RESULT_BUSY;

  switch (mode) {
  case DIR_LIST_READ:
  case DIR_LIST: {
    CardFile *entry;

    s_slots[slot].m_free = CARD_FREE;
    s_slots[slot].m_count = 0;
    s_slots[slot].m_gameCount = 0;
    entry = s_slots[slot].m_dir;
    sprintf(s_slots[slot].m_path, gCardRootFormat, s_ports[slot]);
    strcpy(s_dirPath, s_slots[slot].m_path);
    sprintf(pattern, gCardDirPatternFormat, s_slots[slot].m_path);
    if (firstfile(pattern, &entry->m_entry) == &entry->m_entry) {
      do {
        s_slots[slot].m_free -=
            (entry->m_entry.size + CARD_BLOCK_SIZE - 1) / CARD_BLOCK_SIZE
            << CARD_BLOCK_SHIFT;
        if (s_gameOnly[0]) {
          if (!strncmp(entry->m_entry.name, s_prefix[0], strlen(s_prefix[0]))) {
            entry->m_title.m_c[0] = 0;
            entry++;
            s_slots[slot].m_gameCount++;
          }
        } else {
          if (!strncmp(entry->m_entry.name, s_prefix[0], strlen(s_prefix[0]))) {
            s_slots[slot].m_gameCount++;
          }
          entry->m_title.m_c[0] = 0;
          entry++;
        }
        s_slots[slot].m_count++;
      } while (nextfile(&entry->m_entry) == &entry->m_entry &&
               s_slots[slot].m_count != CARD_MAX_FILES);
    }
    s_dirIndex[0] = 0;
    if (s_gameOnly[0]) {
      if (s_slots[slot].m_gameCount) {
        if (!mode) {
          sprintf(pattern, gCardDirPathFormat, s_dirPath,
                  s_slots[slot].m_dir[s_dirIndex[0]].m_entry.name);
          s_dirCount[0] = s_slots[slot].m_gameCount;
          result = FileReadAll(
              pattern, (int *)s_slots[slot].m_dir[s_dirIndex[0]].m_header,
              CARD_HEADER_READ, FILE_START);
        } else {
          result = CardSlot::RESULT_DIR_READ;
        }
      } else {
        result = CardSlot::RESULT_NO_FILES;
      }
    } else {
      if (s_slots[slot].m_count) {
        if (!mode) {
          sprintf(pattern, gCardDirPathFormat, s_dirPath,
                  s_slots[slot].m_dir[s_dirIndex[0]].m_entry.name);
          s_dirCount[0] = s_slots[slot].m_count;
          result = FileReadAll(
              pattern, (int *)s_slots[slot].m_dir[s_dirIndex[0]].m_header,
              CARD_HEADER_READ, FILE_START);
        } else {
          result = CardSlot::RESULT_DIR_READ;
        }
      } else {
        result = CardSlot::RESULT_NO_FILES;
      }
    }
    break;
  }
  case DIR_POLL:
    result = FileReadAll(0, 0, 0, FILE_POLL);
    if (s_gameOnly[0]) {
      {
        // In $a0 as the original's (pinned: as a pseudo it takes $v0 and every
        // temporary after it one register lower)
        register int count asm("$4") = s_slots[slot].m_gameCount;

        s_dirCount[0] = count;
      }
      if (result == CardSlot::RESULT_DONE && DirMore()) {
        s_slots[slot].m_dir[s_dirIndex[0]].m_title =
            s_slots[slot].m_dir[s_dirIndex[0]].m_headerTitle;
        s_dirIndex[0]++;
        if (s_dirIndex[0] != s_slots[slot].m_gameCount) {
          sprintf(pattern, gCardDirPathFormat, s_dirPath,
                  s_slots[slot].m_dir[s_dirIndex[0]].m_entry.name);
          result = FileReadAll(
              pattern, (int *)s_slots[slot].m_dir[s_dirIndex[0]].m_header,
              CARD_HEADER_READ, FILE_KEEP_EVENTS);
        } else {
          result = CardSlot::RESULT_DIR_READ;
        }
      }
    } else {
      {
        // In $a0 too (pinned, as the other arm's)
        register int count asm("$4") = s_slots[slot].m_count;

        s_dirCount[0] = count;
      }
      if (result == CardSlot::RESULT_DONE && DirMore()) {
        s_slots[slot].m_dir[s_dirIndex[0]].m_title =
            s_slots[slot].m_dir[s_dirIndex[0]].m_headerTitle;
        s_dirIndex[0]++;
        if (s_dirIndex[0] != s_slots[slot].m_count) {
          sprintf(pattern, gCardDirPathFormat, s_dirPath,
                  s_slots[slot].m_dir[s_dirIndex[0]].m_entry.name);
          result = FileReadAll(
              pattern, (int *)s_slots[slot].m_dir[s_dirIndex[0]].m_header,
              CARD_HEADER_READ, FILE_KEEP_EVENTS);
        } else {
          result = CardSlot::RESULT_DIR_READ;
        }
      }
    }
    if (out) {
      // (four events a header)
      *out = Card::s_hwCounts[CardSlot::EVENT_IOE] / 4 * CARD_PROGRESS_SCALE /
             Card::s_dirCount[0];
    }
    break;
  }
  return result;
}
extern const char gCardDirPatternFormat[4] __attribute__((section(".rodata"))) =
    "%s*";
extern const char gCardDirPathFormat[8] __attribute__((section(".rodata"))) =
    "%s%s";

/* The slots made idle. */
int Card::Init(void) {
  int i;

  for (i = 0; i < CARD_SLOTS_USED; i++) {
    s_slots[i].m_state = CardSlot::STATE_IDLE;
    s_slots[i].m_result = CardSlot::RESULT_BUSY;
    s_slots[i].m_status = CardSlot::EVENT_NONE;
    s_slots[i].m_dirStale = 1;
  }
  EventsOpen();
  EventsClear();
  return 1;
}

int Card::Quit(void) {
  EventsClose();
  return 1;
}

int Card::Setup(CardIcon *icon, char *prefix, char *title) {
  s_icon[0] = icon;
  s_prefix[0] = prefix;
  s_title[0] = title;
  return 1;
}

/* Slot n's request cleared, if it's idle. */
int Card::RequestCheck(int slot) {
  if (s_slots[slot].m_state == CardSlot::STATE_IDLE) {
    s_slots[slot].m_state = CardSlot::STATE_CHECK;
    s_slots[slot].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

/* A load (STATE_LOAD) on the slot, if it's idle. */
int Card::RequestLoad(int slot, char *name, u8 *buf, int size) {
  if (s_slots[slot].m_state == CardSlot::STATE_IDLE) {
    s_slots[slot].m_text = name;
    s_slots[slot].m_buf = buf;
    s_slots[slot].m_size = size;
    s_slots[slot].m_state = CardSlot::STATE_LOAD;
    s_slots[slot].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

/* A save (STATE_SAVE) on the slot, if it's idle. */
int Card::RequestSave(int slot, char *name, char *title, u8 *hdr, int size) {
  if (s_slots[slot].m_state == CardSlot::STATE_IDLE) {
    s_slots[slot].m_saveName = name;
    s_slots[slot].m_text = title;
    s_slots[slot].m_buf = hdr;
    s_slots[slot].m_size = size;
    s_slots[slot].m_state = CardSlot::STATE_SAVE;
    s_slots[slot].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

int Card::Erase(int slot, char *name) { return Card::FileErase(slot, name); }

/* A format (STATE_FORMAT) on the slot, if it's idle. */
int Card::RequestFormat(int slot) {
  if (s_slots[slot].m_state == CardSlot::STATE_IDLE) {
    s_slots[slot].m_state = CardSlot::STATE_FORMAT;
    s_slots[slot].m_result = CardSlot::RESULT_BUSY;
    return 1;
  }
  return 0;
}

int Card::FreeSpace(int slot) { return s_slots[slot].m_free; }

/* Slot n's state, a load's steps as STATE_LOAD, a save's as STATE_SAVE. */
int Card::State(int slot) {
  switch (s_slots[slot].m_state) {
  case CardSlot::STATE_LOAD_WAIT:
  case CardSlot::STATE_LOAD:
    return CardSlot::STATE_LOAD;
  case CardSlot::STATE_SAVE:
  case CardSlot::STATE_SAVE_WAIT:
    return CardSlot::STATE_SAVE;
  }
  return s_slots[slot].m_state;
}

void Card::Cancel(int slot) {
  s_slots[slot].m_result = CardSlot::RESULT_DONE;
  s_slots[slot].m_state = CardSlot::STATE_IDLE;
}

void Card::SetGameOnly(int gameOnly) { s_gameOnly[0] = gameOnly; }

// STATE_LOAD is written before STATE_LOAD_WAIT and STATE_FORMAT_CHECK's cases
// in their code's order (TIMEOUT/NEW_CARD, IOE, ERROR/5): the original's blocks
// are in that order
/* A memory card slot's state machine stepped: the request it's running
 * moved on a step; returns the slot's result (the card's status when idle). */
int Card::Update(int slot, int *out) {
  int result;

  switch (s_slots[slot].m_state) {
  case CardSlot::STATE_CHECK:
    SwReset();
    s_infoTries[0] = CARD_INFO_TRIES;
    if (!_card_info(s_ports[slot])) {
      s_slots[slot].m_result = CardSlot::RESULT_ERROR;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    } else {
      s_slots[slot].m_result = CardSlot::RESULT_BUSY;
      s_slots[slot].m_state = CardSlot::STATE_CHECK_WAIT;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_CHECK_WAIT:
    if ((s_slots[slot].m_status = SwResult()) != CardSlot::EVENT_NONE) {
      switch (s_slots[slot].m_status) {
      case CardSlot::EVENT_IOE:
        s_slots[slot].m_result = CardSlot::RESULT_DONE;
        s_slots[slot].m_state = CardSlot::STATE_CLEAR;
        break;
      case CardSlot::EVENT_ERROR:
        s_slots[slot].m_result = CardSlot::RESULT_ERROR;
        s_slots[slot].m_state = CardSlot::STATE_IDLE;
        break;
      case CardSlot::EVENT_TIMEOUT:
        SwReset();
        _card_info(s_ports[slot]);
        if (--s_infoTries[0] < 0) {
          s_slots[slot].m_result = CardSlot::RESULT_NO_CARD;
          s_slots[slot].m_state = CardSlot::STATE_IDLE;
        }
        break;
      case CardSlot::EVENT_NEW_CARD:
        s_slots[slot].m_result = CardSlot::RESULT_DONE;
        s_slots[slot].m_state = CardSlot::STATE_CLEAR;
        break;
      }
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_CLEAR:
    HwReset();
    if (!_card_clear(s_ports[slot])) {
      s_slots[slot].m_result = CardSlot::RESULT_ERROR;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    } else {
      s_slots[slot].m_result = CardSlot::RESULT_BUSY;
      s_slots[slot].m_state = CardSlot::STATE_CLEAR_WAIT;
      s_slots[slot].m_dirStale = 1;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_CLEAR_WAIT:
    if ((s_slots[slot].m_status = HwResult()) != CardSlot::EVENT_NONE) {
      switch (s_slots[slot].m_status) {
      case CardSlot::EVENT_IOE:
        s_slots[slot].m_result = CardSlot::RESULT_DONE;
        s_slots[slot].m_state = CardSlot::STATE_LOAD_DIR;
        break;
      case CardSlot::EVENT_ERROR:
      case CardSlot::EVENT_NEW_CARD:
        s_slots[slot].m_result = CardSlot::RESULT_ERROR;
        s_slots[slot].m_state = CardSlot::STATE_IDLE;
        break;
      case CardSlot::EVENT_TIMEOUT:
        s_slots[slot].m_result = CardSlot::RESULT_DONE;
        s_slots[slot].m_state = CardSlot::STATE_LOAD_DIR;
        break;
      }
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_LOAD_DIR:
    EventsClear();
    SwReset();
    s_slots[slot].m_dirStale = 0;
    if (!_card_load(s_ports[slot])) {
      s_slots[slot].m_result = CardSlot::RESULT_ERROR;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    } else {
      s_slots[slot].m_result = CardSlot::RESULT_BUSY;
      s_slots[slot].m_state = CardSlot::STATE_LOAD_DIR_WAIT;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_LOAD_DIR_WAIT:
    if ((s_slots[slot].m_status = SwResult()) != CardSlot::EVENT_NONE) {
      switch (s_slots[slot].m_status) {
      case CardSlot::EVENT_IOE:
        s_slots[slot].m_result = CardSlot::RESULT_DONE;
        s_slots[slot].m_state = CardSlot::STATE_READ_DIR;
        break;
      case CardSlot::EVENT_ERROR:
        s_slots[slot].m_result = CardSlot::RESULT_ERROR;
        s_slots[slot].m_state = CardSlot::STATE_IDLE;
        break;
      case CardSlot::EVENT_TIMEOUT:
        s_slots[slot].m_result = CardSlot::RESULT_DONE;
        s_slots[slot].m_state = CardSlot::STATE_READ_DIR;
        break;
      case CardSlot::EVENT_NEW_CARD:
        s_slots[slot].m_result = CardSlot::RESULT_UNFORMATTED;
        s_slots[slot].m_state = CardSlot::STATE_IDLE;
        break;
      }
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_READ_DIR:
    if ((s_slots[slot].m_result = DirRead(slot, out, DIR_LIST_READ)) !=
        CardSlot::RESULT_NO_FILES) {
      *out = 0;
      s_slots[slot].m_state = CardSlot::STATE_READ_DIR_WAIT;
    }
    if (s_slots[slot].m_result == CardSlot::RESULT_NO_FILES) {
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_READ_DIR_WAIT:
    if ((s_slots[slot].m_result = DirRead(slot, out, DIR_POLL)) ==
        CardSlot::RESULT_DIR_READ) {
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_LOAD:
    if ((s_slots[slot].m_result = FileRead(
             slot, s_slots[slot].m_text, (int *)s_slots[slot].m_buf,
             s_slots[slot].m_size, FILE_START)) == CardSlot::RESULT_BUSY) {
      *out = 0;
      s_slots[slot].m_state = CardSlot::STATE_LOAD_WAIT;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_LOAD_WAIT:
    if ((s_slots[slot].m_result = FileRead(slot, 0, out, 0, FILE_POLL)) !=
        CardSlot::RESULT_BUSY) {
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_SAVE:
    if ((s_slots[slot].m_result =
             FileSave(slot, s_slots[slot].m_saveName, s_slots[slot].m_text,
                      s_slots[slot].m_buf, s_slots[slot].m_size, FILE_START)) ==
        CardSlot::RESULT_BUSY) {
      *out = 0;
      s_slots[slot].m_state = CardSlot::STATE_SAVE_WAIT;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_SAVE_EXISTING:
    if ((s_slots[slot].m_result =
             FileSave(slot, s_slots[slot].m_saveName, s_slots[slot].m_text,
                      s_slots[slot].m_buf, s_slots[slot].m_size,
                      FILE_NO_CREATE)) == CardSlot::RESULT_BUSY) {
      *out = 0;
      s_slots[slot].m_state = CardSlot::STATE_SAVE_WAIT;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_SAVE_WAIT:
    if ((s_slots[slot].m_result = FileSave(
             slot, 0, 0, (u8 *)out, 0, FILE_POLL)) != CardSlot::RESULT_BUSY) {
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_FORMAT:
    sprintf(s_slots[slot].m_path, gCardRootFormat, s_ports[slot]);
    EventsClear();
    HwReset();
    s_slots[slot].m_status = format(s_slots[slot].m_path);
    printf("%d %d\n", s_hwCounts[0], s_slots[slot].m_status);
    if (s_hwCounts[0] != 0x24 && s_hwCounts[0] != 0x48 && !s_hwResult[0]) {
      memset(s_slots[slot].m_block.m_raw, 0,
             sizeof(s_slots[slot].m_block.m_raw));
      s_slots[slot].m_status = CardSlot::EVENT_ERROR;
      s_slots[slot].m_result = CardSlot::RESULT_ERROR;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    } else {
      printf("Format pOK\n");
      s_slots[slot].m_status = s_hwResult[0];
      switch (s_slots[slot].m_status) {
      case CardSlot::EVENT_TIMEOUT:
      case CardSlot::EVENT_NEW_CARD:
        s_slots[slot].m_result = CardSlot::RESULT_NO_CARD;
        s_slots[slot].m_state = CardSlot::STATE_IDLE;
        printf("Format No card\n");
        break;
      case CardSlot::EVENT_IOE:
        HwReset();
        if (!_card_read(s_ports[slot], 0, (u8 *)s_slots[slot].m_block.m_raw)) {
          s_slots[slot].m_result = CardSlot::RESULT_ERROR;
          s_slots[slot].m_state = CardSlot::STATE_IDLE;
          printf("Format Error\n");
        } else {
          s_slots[slot].m_result = CardSlot::RESULT_BUSY;
          s_slots[slot].m_state = CardSlot::STATE_FORMAT_CHECK;
        }
        break;
      }
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_FORMAT_WAIT:
    HwResult();
    break;
  case CardSlot::STATE_FORMAT_CHECK:
    HwResult();
    switch (s_slots[slot].m_status) {
    case CardSlot::EVENT_TIMEOUT:
    case CardSlot::EVENT_NEW_CARD:
      s_slots[slot].m_result = CardSlot::RESULT_NO_CARD;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
      break;
    case CardSlot::EVENT_IOE:
      s_slots[slot].m_result = CardSlot::RESULT_DONE;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
      break;
    case CardSlot::EVENT_ERROR:
    case 5: // no event gives 5
      s_slots[slot].m_result = CardSlot::RESULT_FORMAT_FAILED;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
      break;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_INFO:
    SwReset();
    if (!_card_info(s_ports[slot])) {
      s_slots[slot].m_result = CardSlot::RESULT_ERROR;
      s_slots[slot].m_state = CardSlot::STATE_IDLE;
    } else {
      s_slots[slot].m_result = CardSlot::RESULT_BUSY;
      s_slots[slot].m_state = CardSlot::STATE_INFO_WAIT;
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_INFO_WAIT:
    if ((s_slots[slot].m_status = SwResult()) != CardSlot::EVENT_NONE) {
      if (s_slots[slot].m_status) {
        s_slots[slot].m_result = CardSlot::RESULT_BUSY;
        s_slots[slot].m_state = CardSlot::STATE_CHECK_WAIT;
      } else {
        s_slots[slot].m_result = CardSlot::RESULT_DONE;
        s_slots[slot].m_state = CardSlot::STATE_IDLE;
      }
    }
    result = s_slots[slot].m_result;
    break;
  case CardSlot::STATE_IDLE:
    if (s_pollFrames[0] > CARD_POLL_FRAMES) {
      s_pollFrames[0] = 0;
      s_infoWait[0] = CARD_INFO_TRIES;
      SwReset();
      _card_info(s_ports[slot]);
    } else {
      s_slots[slot].m_status = SwResult();
      switch (s_slots[slot].m_status) {
      case CardSlot::EVENT_NONE:
        result = CardSlot::RESULT_BUSY;
        break;
      case CardSlot::EVENT_IOE:
        result = CardSlot::RESULT_DONE;
        s_lastError[0] = 0;
        break;
      case CardSlot::EVENT_ERROR:
        result = CardSlot::RESULT_ERROR;
        printf("ERROR:[%d,%d](%d)\n", s_chan[0], _card_chan(), s_lastError[0]);
        s_lastError[0] = 0;
        break;
      case CardSlot::EVENT_TIMEOUT:
        result = CardSlot::RESULT_NO_CARD;
        break;
      case CardSlot::EVENT_NEW_CARD:
        result = CardSlot::RESULT_DONE;
        if (s_chan[0] == (int)s_ports[slot]) {
          result = CardSlot::RESULT_NEW_CARD;
        }
        break;
      }
    }
    s_pollFrames[0]++;
    break;
  }
  if (s_slots[slot].m_state != CardSlot::STATE_IDLE) {
    s_lastError[0] = 0;
  }
  return result;
}

/* The memory card's file (chunk_72b, chunk_72c and this chunk: one file, its
 * words interleaved, but built with different flags, so three objects), built
 * with -G0 as the original was (no $gp in its code): its initialized data
 * .data before the libraries' (0x800BC898), its uninitialized globals .bss
 * (0x800D6008), in this order (docs/data_map.md, ".bss"; the definitions
 * under names of their own, as words, so the order is theirs). */
int Card::s_gameOnly[1] = {0}; /* list only the game's files */
/* The cards' ports, printed as "bu%02x" (memcard.h's Card::s_ports) */
int Card::s_ports[8] = {0x00, 0x01, 0x02, 0x03, 0x10, 0x11, 0x12, 0x13};
/* The ranges of characters with Shift-JIS glyphs: their first glyph, their
 * first character */
SjisRange Card::s_sjisRanges[CARD_SJIS_RANGES] = {
    {0x824F, 0x0030},
    {0x8260, 0x0041},
    {0x8281, 0x0061},
};
/* The punctuation's glyphs */
unsigned short Card::s_sjisPunct[52] = {
    0x8140, 0x8149, 0x8168, 0x8194, 0x8190, 0x8193, 0x8195, 0x8166, 0x8169,
    0x816A, 0x8196, 0x817B, 0x8143, 0x817C, 0x8144, 0x815E, 0x8146, 0x8147,
    0x8171, 0x8181, 0x8172, 0x8148, 0x8197, 0x816D, 0x818F, 0x816E, 0x814F,
    0x8151, 0x8165, 0x816F, 0x8162, 0x8170, 0x8150, 0x0000, 0x2120, 0x2322,
    0x2524, 0x2726, 0x2928, 0x2B2A, 0x2D2C, 0x2F2E, 0x3B3A, 0x3D3C, 0x3F3E,
    0x5B40, 0x5D5C, 0x5F5E, 0x7B60, 0x7D7C, 0x007E, 0x0000,
};
int Card::s_lastError[1] = {0};  /* the last error (chunk_73) */
int Card::s_pollFrames[1] = {0}; /* frames since the card's status was asked */

int Card::s_readFd[1];
int Card::s_readPos[1];
int Card::s_readLeft[1];
int Card::s_readTries[1];
int Card::s_readEvents[1];
u8 *Card::s_readBuf[1];
int Card::s_readStart[1];
int Card::s_writeFd[1];
int Card::s_writePos[1];
int Card::s_writeLeft[1];
int Card::s_writeTries[1];
int Card::s_writeCheck[1];
int Card::s_writeEvents[1];
u8 *Card::s_writeSrc[1];
int Card::s_writeStart[1];
int Card::s_allFd[1];
int Card::s_allSize[1];
int Card::s_allTries[1];
int Card::s_allEvents[1];
u8 *Card::s_allBuf[1];
int Card::s_dirIndex[2];
char Card::s_dirPath[8];
int Card::s_dirCount[1];
CardIcon *Card::s_icon[1];
int Card::s_chan[1];
int Card::s_hwEvTimeout[1];
int Card::s_swEvTimeout[1];
int Card::s_hwEvIoe[1];
int Card::s_swEvIoe[1];
int Card::s_hwEvNewCard[1];
int Card::s_swEvNewCard[1];
char *Card::s_title[1];
int Card::s_infoTries[1];
volatile int Card::s_swResult[1];
CardSlot *Card::s_slots;
volatile int Card::s_swCounts[4];
int Card::s_hwEvError[1];
u32 Card::s_sum[1];
int Card::s_swEvError[1];
int Card::s_infoWait[1];
volatile int Card::s_hwResult[2];
volatile int Card::s_hwCounts[4];
char *Card::s_prefix[2];
