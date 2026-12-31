#ifndef LANGIMG_MEMCARD_H
#define LANGIMG_MEMCARD_H

// The memory card (chunks 72b, 72c and 73): the card's events and their
// counts, files read and written a sector at a time with a running sum,
// saves with their header (title in Shift-JIS, icon), the directory, and a
// slot's requests run by a state machine (Card::Update) a step at a time.
// The driver is class Card (static methods and members): its words are read
// split (each through its own address), so they're arrays used as [0].

#include "common.h"
#include <kernel.h>

// A card file's title (0x40 bytes of Shift-JIS)
union CardTitle {
  u8 m_c[0x40];
  int m_w[0x10];
};

// The save icon: how many frames, its palette and its frames
struct CardClut {
  char m_colours[0x20]; // 16 colours (copied whole, not as a field)
};
struct CardFrame {
  char m_pixels[0x80]; // 16 by 16, 4 bits each (copied whole)
};
struct CardIcon {
  int m_frames;
  CardClut *m_clut;
  CardFrame *m_frame[3];
};

// A card file's header (the BIOS's: its first sector)
struct CardHeader {
  char m_magic[2];     // "SC"
  u8 m_iconFlag;       // 0x10 plus the icon's frame count
  u8 m_blocks;         // the file's size, in 8 KB blocks
  u8 m_title[0x40];    // in Shift-JIS
  u8 m_reserved[0x1C]; // zeroed
  CardClut m_clut;
  CardFrame m_frames[3];
};

// A file of the directory: what firstfile and nextfile give (a DIRENTRY),
// then its title and its header's first 0x200 bytes (0x268 bytes)
struct CardFile {
  DIRENTRY m_entry;        // its name and size
  CardTitle m_title;       // its title, from the header (empty until read)
  u8 m_header[4];          // its header's first 0x200 bytes are read here
  CardTitle m_headerTitle; // (the header's title)
  u8 m_headerRest[0x1BC];  // the rest of the header's 0x200 bytes
};

// A sector as written: 0x7FC bytes, then the sum of what came before
struct CardSector {
  u32 m_data[0x1FF];
  u32 m_sum;
};

// the kinds Card::s_swCounts and s_hwCounts count
#define CARD_SLOT_EVENT_COUNT 4

// A memory card slot (0x46CC bytes): its state, and the request it runs
struct CardSlot {
  // The request's steps (m_state, Card::Update's cases): each call starts a
  // BIOS operation or polls the one started
  enum {
    STATE_CHECK,         // ask the card's status (Card::RequestCheck)
    STATE_CHECK_WAIT,    // wait for it
    STATE_CLEAR,         // clear the new card's flag
    STATE_CLEAR_WAIT,    // wait for it
    STATE_LOAD_DIR,      // load the card's directory
    STATE_LOAD_DIR_WAIT, // wait for it
    STATE_READ_DIR,      // list the files, start reading the first header
    STATE_READ_DIR_WAIT, // read the headers' titles
    STATE_LOAD_WAIT,     // read the file's sectors
    STATE_LOAD,          // open the file to load (Card::RequestLoad)
    STATE_SAVE,          // create the file to save (Card::RequestSave)
    STATE_SAVE_EXISTING, // open the file to save, already there
    STATE_SAVE_WAIT,     // write the file's sectors
    STATE_FORMAT,        // format the card (Card::RequestFormat)
    STATE_FORMAT_WAIT,   // only polls the card (nothing sets it)
    STATE_FORMAT_CHECK,  // the format's first block read: the result
    STATE_INFO,          // ask the card's status again (nothing sets it)
    STATE_INFO_WAIT,     // wait for it, to STATE_CHECK_WAIT unless done
    STATE_IDLE           // no request: poll the card's status
  };
  // What Card::Update returns (m_result), and the file and directory
  // functions
  enum {
    RESULT_BUSY,            // still running
    RESULT_DONE,            // done (or cancelled)
    RESULT_NO_CARD,         // the card didn't answer
    RESULT_NEW_CARD,        // a card was put in
    RESULT_ERROR,           // the card or the BIOS gave an error
    RESULT_NOT_OPENED = 7,  // the file couldn't be opened
    RESULT_NOT_CREATED,     // the file couldn't be created
    RESULT_NOT_CLOSED = 11, // the file created couldn't be closed
    RESULT_NO_FILES = 0xE,  // the directory read found no files
    RESULT_UNFORMATTED,     // the card isn't formatted
    RESULT_FORMAT_FAILED,   // the format failed
    RESULT_BAD_SUM,         // a sector's sum didn't match
    RESULT_DIR_READ         // the directory read is done
  };
  // The card's events (m_status, Card::SwResult, Card::HwResult): which handler
  // ran last
  enum {
    EVENT_NONE = -1, // none since the reset
    EVENT_IOE,       // the operation is done
    EVENT_ERROR,     // it failed
    EVENT_TIMEOUT,   // no card
    EVENT_NEW_CARD   // a new card
  };

  int m_state;        // the request's step (STATE_*)
  int m_result;       // what Card::Update returns (RESULT_*)
  int m_status;       // the last event's (EVENT_*)
  char *m_text;       // a load's file name, a save's title
  char *m_saveName;   // a save's file name
  u8 *m_buf;          // the data loaded or saved
  int m_size;         // its size
  char m_path[0x20];  // the file's path
  CardFile m_dir[16]; // the directory
  union {
    u8 m_raw[0x2000];    // a block (formatting)
    CardSector m_sector; // a sector written, read back here
  } m_block;
  int m_free;      // the free space, in bytes
  int m_count;     // how many files
  int m_gameCount; // how many of them are the game's
  int m_dirStale;  // 1 from the start and once cleared, 0 as the directory
                   // is loaded
};

// A range of characters with Shift-JIS glyphs: its first glyph, its first
// character
struct SjisRange {
  u16 m_glyph;
  u16 m_char;
};

// read and written at a time: its data, then a sum
#define CARD_SECTOR_SIZE 0x800
#define CARD_SECTOR_DATA 0x7FC // before the sum (CardSector::m_sum)
#define CARD_FRAME_SIZE 0x80   // the card's frame: a hardware event each
#define CARD_BLOCK_SIZE 0x2000 // a file's sizes are in 8 KB blocks
#define CARD_BLOCK_SHIFT 13
#define CARD_FREE 0x1E000      // a formatted card's space: 15 blocks
#define CARD_MAX_FILES 16      // a directory's
#define CARD_HEADER_READ 0x200 // a file's header bytes DirRead reads
#define CARD_FILE_TRIES 4 // a sector's or a file's reads again after an error
// The hardware events a sector read takes (CARD_SECTOR_SIZE / CARD_FRAME_SIZE),
// and a block written and read back (twice that, and one more): the progress'
// estimates
#define CARD_READ_SECTOR_EVENTS 16
#define CARD_WRITE_BLOCK_EVENTS 33
#define CARD_PROGRESS_SCALE 1000 // the progress given in thousandths
#define CARD_INFO_TRIES 30       // _card_info's polls (s_infoTries, s_infoWait)
#define CARD_POLL_FRAMES 10      // the idle slot's frames between status polls
#define CARD_SLOTS_USED 1        // the slots Init sets up (s_ports lists eight)
#define CARD_ICON_FLAG 0x10      // CardHeader::m_iconFlag, plus the frame count

// The file functions' flags: the step's bits (Card::FILE_START, FILE_POLL)
#define CARD_FILE_STEP_MASK 0xF
#define CARD_SJIS_RANGES 3 // s_sjisRanges' (Card::SJIS_*)

// The memory card driver: the BIOS's card events, the files read and written
// on a card, its directory, and the slots' requests (on Card::s_slots)
class Card {
public:
  // The file functions' flags: the step (FILE_START, then FILE_POLL each
  // frame), and FileReadAll's and FileSave's options
  enum {
    FILE_START = 0,
    FILE_POLL = 1,
    FILE_KEEP_EVENTS = 0x10, // FileReadAll: the events not reset or cleared
    FILE_NO_CREATE = 0x20    // FileSave: the file there already
  };
  // DirRead's modes
  enum { DIR_LIST_READ, DIR_POLL, DIR_LIST };
  // s_sjisRanges': the digits', the capitals' and the small letters' glyphs
  enum { SJIS_DIGITS, SJIS_UPPER, SJIS_LOWER };

  // The driver's state, memcard_requests.cpp's .data then its .bss. GCC 2.91
  // writes a class's static members in the reverse of their declarations, so
  // they're declared here last first; the words are read split (each through
  // its own address), as arrays used as [0]
  static char *s_prefix[2]; // the game's files' prefix
  static volatile int
      s_hwCounts[CARD_SLOT_EVENT_COUNT]; // the hardware's events counted by
                                         // kind
  static volatile int s_hwResult[2];     // the hardware's last event (EVENT_*)
  static int s_infoWait[1]; // set (to 30) as a card is read, never read
  static int s_swEvError[1];
  static u32 s_sum[1]; // the sum so far (Crc32's) of a file read or written
  static int s_hwEvError[1];
  static volatile int
      s_swCounts[CARD_SLOT_EVENT_COUNT]; // the software's events counted by
                                         // kind
  static CardSlot *s_slots;              // the slots (allocated by chunk_27)
  static volatile int s_swResult[1];     // the software's last event (EVENT_*)
  static int s_infoTries[1];             // _card_info's polls left
  static char *s_title[1];               // the saves' title's start
  // The card's events: the software's (SwCARD) and the hardware's (HwCARD),
  // each I/O done, error, time-out and new card
  static int s_swEvNewCard[1];
  static int s_hwEvNewCard[1];
  static int s_swEvIoe[1];
  static int s_hwEvIoe[1];
  static int s_swEvTimeout[1];
  static int s_hwEvTimeout[1];
  static int s_chan[1];       // the channel of the last event
  static CardIcon *s_icon[1]; // the saves' icon
  // The directory read's (DirRead): the file whose header is read, the path
  // and the files
  static int s_dirCount[1];
  static char s_dirPath[8];
  static int s_dirIndex[2];
  // The file read in one go (FileReadAll), written (FileWrite) and read a
  // sector at a time (FileRead): each with its file, position, bytes left,
  // tries, events, buffer
  static u8 *s_allBuf[1];
  static int s_allEvents[1];
  static int s_allTries[1];
  static int s_allSize[1];
  static int s_allFd[1];
  static int s_writeStart[1];
  static u8 *s_writeSrc[1];
  static int s_writeEvents[1];
  static int s_writeCheck[1];
  static int s_writeTries[1];
  static int s_writeLeft[1];
  static int s_writePos[1];
  static int s_writeFd[1];
  static int s_readStart[1];
  static u8 *s_readBuf[1];
  static int s_readEvents[1];
  static int s_readTries[1];
  static int s_readLeft[1];
  static int s_readPos[1];
  static int s_readFd[1];
  // .data
  static int s_pollFrames[1]; // frames since the card's status was asked
  static int s_lastError[1];  // the last error
  static u16 s_sjisPunct[52]; // the punctuation's Shift-JIS glyphs
  static SjisRange
      s_sjisRanges[CARD_SJIS_RANGES]; // the characters with Shift-JIS glyphs
  static int s_ports[8];              // the cards' ports (printed bu%02x)
  static int s_gameOnly[1];           // list only the game's files

  // The events' handlers (opened by EventsOpen)
  static void SwOnIoe(void);
  static void SwOnError(void);
  static void SwOnTimeout(void);
  static void SwOnNewCard(void);
  static void HwOnIoe(void);
  static void HwOnError(void);
  static void HwOnTimeout(void);
  static void HwOnNewCard(void);
  static void EventsClear(void);
  static void EventsOpen(void);
  static void EventsClose(void);
  // The pending events taken, the result set to -1
  static void SwReset(void);
  static void HwReset(void);
  static int SwResult(void);
  static int HwResult(void);

  // A file read and written a sector (CARD_SECTOR_SIZE bytes) at a time, each
  // with the sum (Crc32) of what came before: FILE_START starts, FILE_POLL
  // polls (the progress in thousandths to *buf). 0 while busy, 1 when done,
  // else an error
  static int FileRead(int slot, char *name, int *buf, int size, int flags);
  static int FileWrite(int slot, char *path, u8 *hdr, int size, int flags);
  // A save: the header filled in and the file created, then written
  static int FileSave(int slot, char *name, char *title, u8 *hdr, int size,
                      int flags);
  // A file read in one go, polled the same way
  static int FileReadAll(char *name, int *buf, int size, int flags);
  // A file erased and taken out of the directory
  static int FileErase(int slot, char *name);
  // The directory read: mode DIR_LIST_READ lists the files and reads their
  // headers, DIR_POLL polls, DIR_LIST lists only. RESULT_DIR_READ when done,
  // RESULT_NO_FILES with no files
  static int DirRead(int slot, int *out, int mode);

private:
  // The directory read's polls: more headers to read
  static int DirMore(void);

public:
  // The slots: set up, and the requests put on an idle one; Card::Update runs
  // a slot's request a step at a time
  static int Init(void);
  static int Quit(void);
  static int Setup(CardIcon *icon, char *prefix, char *title);
  static int RequestCheck(int slot);
  static int RequestLoad(int slot, char *name, u8 *buf, int size);
  static int RequestSave(int slot, char *name, char *title, u8 *hdr, int size);
  static int Erase(int slot, char *name);
  static int RequestFormat(int slot);
  static int FreeSpace(int slot);
  static int State(int slot);
  static void Cancel(int slot);
  static void SetGameOnly(int gameOnly);
  static int Update(int slot, int *out);

  // A character's Shift-JIS code (chunk_72b)
  static int CharToSjis(int character);
};

#endif
