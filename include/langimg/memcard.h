#ifndef LANGIMG_MEMCARD_H
#define LANGIMG_MEMCARD_H

// The memory card (chunks 72b, 72c and 73): the card's events and their
// counts, files read and written a sector at a time with a running sum,
// saves with their header (title in Shift-JIS, icon), the directory, and a
// slot's requests run by a state machine (Card::Update) a step at a time.
// The globals are read split (their addresses taken apart), so they're
// declared as arrays of unknown size and used as [0].

#include "common.h"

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
  char m_name[0x18];       // its name
  int m_size;              // its size
  u8 m_direntryRest[0xC];  // the DIRENTRY's next, head and system words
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

// memcard_requests.cpp's uninitialized globals, in the order of its .bss (GCC
// writes them in the order of their first declarations, these):
// - the file read a sector at a time (Card::FileRead), written
// (Card::FileWrite)
//   and read in one go (Card::FileReadAll), and the directory read's
//   (Card::DirRead), each with its file, position, bytes left, tries, events,
//   buffer and the sum so far (gCardSum, Crc32's)
extern int gCardRdFd[], gCardRdPos[], gCardRdLeft[], gCardRdTries[],
    gCardRdEvents[];
extern u8 *gCardRdBuf[];
extern int gCardRdStart[];
extern int gCardWrFd[], gCardWrPos[], gCardWrLeft[], gCardWrTries[],
    gCardWrCheck[], gCardWrEvents[];
extern u8 *gCardWrSrc[];
extern int gCardWrStart[];
extern int gCardAllFd[], gCardAllSize[], gCardAllTries[], gCardAllEvents[];
extern u8 *gCardAllBuf[];
extern int gCardDirIndex[];
extern char gCardDirPath[];
extern int gCardDirCount[];
extern CardIcon *gCardIcon[]; // the saves' icon
extern int gCardChan[];       // the channel of the last event
// - the card's events: the software's (SwCARD) and the hardware's (HwCARD),
//   each I/O done, error, time-out and new card; the last one's kind (0 to 3,
//   -1 when none) and the events counted by kind
extern int gCardHwEvTimeout[], gCardSwEvTimeout[], gCardHwEvIoe[],
    gCardSwEvIoe[], gCardHwEvNewCard[], gCardSwEvNewCard[];
extern char *gCardTitle[];   // the saves' title's start
extern int gCardInfoTries[]; // _card_info's polls left
extern volatile int gCardSwResult[];
extern CardSlot *gCardSlots; // the slots (allocated by chunk_27)
extern volatile int gCardSwCounts[];
extern int gCardHwEvError[];
extern u32 gCardSum[];
extern int gCardSwEvError[];
extern int gCardInfoWait[]; // set (to 30) as a card is read, never read
extern volatile int gCardHwResult[];
extern volatile int gCardHwCounts[];
extern char *gCardPrefix[]; // the game's files' prefix

extern int gCardNames[];      // the cards' ports (printed bu%02x)
extern int gCardGameOnly[];   // list only the game's files
extern int gCardPollFrames[]; // frames since the card's status was asked

// A range of characters with Shift-JIS glyphs: its first glyph, its first
// character
struct SjisRange {
  u16 m_glyph;
  u16 m_char;
};
extern SjisRange gSjisRanges[];
extern u16 gSjisPunct[]; // the punctuation's glyphs

// The memory card driver: the BIOS's card events, the files read and written
// on a card, its directory, and the slots' requests (on gCardSlots)
class Card {
public:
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

  // A file read and written a sector (0x800 bytes) at a time, each with the
  // sum (Crc32) of what came before: flags 0 starts, flags 1 polls (the
  // progress in thousandths to *buf). 0 while busy, 1 when done, else an error
  static int FileRead(int n, char *name, int *buf, int size, int flags);
  static int FileWrite(int n, char *path, u8 *hdr, int size, int flags);
  // A save: the header filled in and the file created, then written
  static int FileSave(int n, char *name, char *title, u8 *hdr, int size,
                      int flags);
  // A file read in one go, polled the same way
  static int FileReadAll(char *name, int *buf, int size, int flags);
  // A file erased and taken out of the directory
  static int FileErase(int n, char *name);
  // The directory read: mode 0 lists the files and reads their headers, mode
  // 1 polls, mode 2 lists only. RESULT_DIR_READ when done, RESULT_NO_FILES with
  // no files
  static int DirRead(int n, int *out, int mode);

  // The slots: set up, and the requests put on an idle one; Card::Update runs
  // a slot's request a step at a time
  static int Init(void);
  static int Quit(void);
  static int Setup(CardIcon *icon, char *prefix, char *title);
  static int RequestCheck(int n);
  static int RequestLoad(int n, char *name, u8 *buf, int size);
  static int RequestSave(int n, char *name, char *title, u8 *hdr, int size);
  static int Erase(int n, char *name);
  static int RequestFormat(int n);
  static int FreeSpace(int n);
  static int State(int n);
  static void Cancel(int n);
  static void SetGameOnly(int v);
  static int Update(int n, int *out);

  // A character's Shift-JIS code (chunk_72b)
  static int CharToSjis(int ch);
};

#endif
