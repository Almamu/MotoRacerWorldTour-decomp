#ifndef SCES_BOOT_H
#define SCES_BOOT_H

#include "common.h"
#include <libcd.h>
#include <libgpu.h>

/* The boot executable's own code (src/sces/*.cpp) is C++, built with
 * GCC 2.91.66. Its free functions have C++ linkage (mangled names); only
 * the two that ctors.s lists and the input layer's are declared extern "C". */

struct BsPicture;

/* A work area, its start and size (the game's picture.h WorkBuf, a
 * placeholder class name); one global instance (gPictureBuf), set by main,
 * which pictures are decoded in. */
#define WORKBUF_STRIP_WIDTH 16 /* a picture's strips' pixels across */

class WorkBuf {
public:
  u8 *m_base; /* the area */
  int m_size; /* its size in bytes */

  WorkBuf();
  ~WorkBuf();
  /* DecodePicture's modes (libpress's DecDCTin's) */
  enum { DECODE_15BIT, DECODE_24BIT };

  void Set(u8 *base, int size);
  /* 24-bit MDEC output to 15-bit in place, dithered (the area unused) */
  void Rgb24To15(u_long *pixels, int width, int height);
  /* A BS picture decoded with the MDEC into VRAM at x, y, the area its
   * scratch */
  int DecodePicture(BsPicture *pic, int mode, int x, int y);
};

/* A BS picture past its magic (the game's picture.h has the same): its
 * size, then its bitstream, or "MCOL" and a table of the 16-pixel strips'
 * bitstreams */
struct BsPicture {
  u8 unused[4]; /* a word nothing reads */
  u16 width;
  u16 height;
  u32 data[1];
};

/* MR3.DAT, the archive (docs/formats/mr3dat.md) */
struct ArchiveEntry {
  u32 crc;  /* of the stored data */
  u32 size; /* stored size */
  u32 loc;  /* offset in the archive; a CdlLOC once opened */
  u32 hash; /* of the upper-cased name */
};

#define ARCHIVE_HEADER_SIZE 0x10 /* the words before the entries */

struct Archive {
  enum { FLAG_SORTED = 8 };           /* flags: the entries sorted by hash */
  enum { ENTRY_SIZE_DEFAULT = 0x30 }; /* when entrySize is 0 */

  u32 count;
  u16 flags;       /* FLAG_* */
  u16 entrySize;   /* 0: ENTRY_SIZE_DEFAULT */
  u32 reserved[2]; /* 0 in the file; [0] cleared again once opened */
  ArchiveEntry entries[1];

  /* The entry with this name (any case), by its hash; 0 if none */
  ArchiveEntry *FindEntry(const char *name);
  /* An entry read into dest (allocated when 0), read again once if its CRC
   * is wrong; its size to *size */
  void *LoadEntry(const char *name, void *dest, u32 *size);

  static Archive *s_main; /* MR3.DAT */
  /* An archive's header read from the CD (dest, or allocated), its entries'
   * offsets made CdlLOCs */
  static Archive *Open(char *path, void *dest);
  /* A file of the main archive read and undone of its LZSS, into dest (or a
   * new block); its size to *sizeOut */
  static u8 *LoadFile(const char *name, u8 *dest, u32 *sizeOut);
};

/* The CD reader (system.cpp) */
/* A CD data sector's bytes, and their log2 */
#define CD_SECTOR_SIZE 0x800
#define CD_SECTOR_SHIFT 11

class Cd {
public:
  /* ReadSectors' mode: ARCHIVE reads an archive's header, sized by its first
   * sector */
  enum { READ_DATA, READ_ARCHIVE = 2 };

  static int s_reading;                  /* a CD read is going on */
  static void (**s_readHook)(void *buf); /* a hook on what ReadSectors reads */

  static void *ReadSectors(int mode, CdlLOC *loc, u32 size, void *dest);
  /* The CD started: CdInit, then steps that are empty in this build: the
   * game's CdStart (chunk_72d) calls its CD audio's CdDaStart and CdDaReadToc
   * (lib/cdaudio) there, and its CdReadVolume. The boot's empty ones are
   * named for the game's, at the same places */
  static int Start(int arg);
  static int ReadVolume(void); /* empty */
};

/* A handler of the pad layer (lib/psyq/sces/input/pad2.h's H, 0x98 bytes):
 * its callbacks for the controller's type, each digital and analog button,
 * the axes and any analog change, called with the event (its value first),
 * the poll's argument and the handler's id. InputPoll takes one per
 * port. */
typedef void (*PadCallback)(int *ev, void *arg, int id);
#define PAD_KEY_PRESSED 0xFF /* a button's event value: pressed */
struct PadHandler {
  int id;
  PadCallback type;
  PadCallback dig[15];
  PadCallback ana[16];
  PadCallback axis[4];
  PadCallback anaAny;
};

/* main (main.cpp): the pictures' work area and the two buffers it spans,
 * the movies' VLC buffers later; the game's entry point. */
extern WorkBuf gPictureBuf;
extern u8 gWorkBuf0[];
extern u8 gWorkBuf1[];
#ifdef __cplusplus
extern "C" {
#endif
void PictureBufStaticInit(void); /* gPictureBuf's construction (_GLOBAL_.I) */
void PictureBufStaticFini(void); /* and destruction (_GLOBAL_.D) */
#ifdef __cplusplus
}
#endif
/* The game's entry point: LANGIMG.DAT's first word. The game loads at a
 * fixed address and main reads it through this constant pointer (an extern
 * symbol puts the address in another register). */
void (**const gGameEntry)(void) = (void (**)(void))0x800117F0;

/* The language choice (movie.cpp, main.cpp): the picture, the frame moved
 * over its 3x2 grid by the pad's callbacks, and where the choice is written
 * for the game (0x80010004). An object is the choice being made: the pad
 * layer passes it to the callbacks (Up...), which step the column and the
 * row. */
/* The language grid's size, and the menu bank's note its sounds play */
#define LANGUAGE_COLUMNS 3
#define LANGUAGE_ROWS 2
#define LANGUAGE_NOTE 0x71

struct LanguageChoice {
  /* the menu bank's sounds (SsUtKeyOn's tone and note) */
  enum { TONE_SELECT, TONE_MOVE };

  int done;
  int col;
  int row;

  LanguageChoice() {
    done = 0;
    col = 0;
    row = 0;
  }

  static PadHandler s_pad; /* the choice's pad handler */
  static u32 *s_out;       /* where the choice goes (0x80010004) */

  /* Opens MR3.DAT and loads the game first, then runs the choice */
  static void Run(void);
  /* The frame around the box at x, y */
  static void DrawFrame(int x, int y, int color);
  /* The pad callbacks */
  static void Down(int *key, LanguageChoice *choice);
  static void Up(int *key, LanguageChoice *choice);
  static void Right(int *key, LanguageChoice *choice);
  static void Left(int *key, LanguageChoice *choice);
  static void Select(int *key, LanguageChoice *choice);
};

/* src/sces/resources.c: the language choice's sound bank (a VAB's header
 * and body) and the pictures, BSx0 files: DecodePicture is given what
 * follows the magic. */
extern u_char gMenuVh[];
extern u_char gMenuVb[];
extern u8 gPresentsBs[];
extern u8 gLanguageBs[];
extern u8 gTitleBs[];

/* MR3.DAT and the CD (system.cpp): the archive's entries found by their
 * names' CRC-32, read, and undone of their LZSS. */
extern u32 Crc32Table[256];
u32 Crc32(u8 *p, s32 len, u32 crc);
char *StrUpper(char *s);
/* LZSS data unpacked (from after its header: LZSS_MAGIC, the unpacked size) */
enum { LZSS_MAGIC = 0x53535A4C }; /* "LZSS" */
#define LZSS_HEADER_SIZE 8        /* the magic and the size */
void LzssDecompress(u8 *src, u8 *dest);
/* The game's CD audio's (lib/cdaudio), empty here: Cd::Start calls them */
int CdDaReadToc(void);   /* empty */
void CdDaStart(int arg); /* empty */

/* The sound (system.cpp): libsnd, the reverb and the menu's sound bank. */
#define SOUND_VOLUME_MAX 127 /* libsnd's volumes' */

class Sound {
public:
  static short s_menuVab;   /* the menu sound bank's VAB id */
  static char s_seqTable[]; /* the libsnd sequence table */

  static int Init(void);
  static void End(void);
  static void VolumeMax(void);
  static void ReverbOn(void);
  static void ReverbOff(void);
  static int MenuVabTransfer(void);
};
extern char gVabTransBodyFailedMessage[]; /* "VAB trans body failed\n" */

/* The graphics (system.cpp): double-buffered environments, an ordering
 * table and a primitive buffer. */
class Graphics {
public:
  enum { VIDEO_PAL = 1, VIDEO_NTSC = 2 }; /* Init's mode bits */

  static int s_drawStartTime;     /* the frame's start (vblanks); never set */
  static int s_drawSyncTime;      /* vblanks the last frame's drawing took */
  static volatile int s_bufferId; /* the buffer being shown */
  static void *s_otBuf;
  static void *s_primBuf;
  static DRAWENV s_drawEnv[2];
  static DISPENV s_dispEnv[2];
  static int s_interlaced; /* 1: interlaced (h > 256) */
  static int s_otSize;     /* the ordering table's size */

  static int Init(int x, int y, int w, int h, int mode, int otSize,
                  int primCount, int clear);
  static void Flip(void);
  static int End(void);
  static void ClearVram(void);
  static void DrawSyncCb(void);
  static void VSyncCb(void);
};
/* Placeholders: cleared by Graphics::End (DA68 by Graphics::Init too),
 * nothing reads them */
extern int D_8019DA60;
extern int D_8019DA64;
extern int D_8019DA68;
extern void *D_8019DA70; /* placeholder: a copy of s_otBuf nothing reads */
#ifdef __cplusplus
extern "C" {
#endif

/* The input layer's (lib/psyq/sces/input), as the code calls it */
int InputPoll(PadHandler *h,
              void *arg);     /* returns a value (the movie loop ignores it) */
void InputInit(int a, int b); /* libpad */
void InputSetStopAtFirst(int a); /* libpad */
void InputSetModes(int a);       /* libpad */
void InputQuit(void);            /* libpad */
#ifdef __cplusplus
}
#endif

#endif
