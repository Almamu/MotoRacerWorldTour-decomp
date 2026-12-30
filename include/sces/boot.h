#ifndef SCES_BOOT_H
#define SCES_BOOT_H

#include "common.h"
#include <libcd.h>
#include <libgpu.h>

/* The boot executable's own code (src/sces/*.cpp) is C++, built with
 * GCC 2.91.66. Its free functions are declared extern "C" here so their
 * names (the build's symbols) stay plain; that doesn't change the code
 * they compile to. */

/* Placeholder name: a work area, its start and size; one global instance
 * (gPictureBuf), set by main, which PictureShow decodes pictures in. */
class CPair {
public:
  int m_base; /* the area's address */
  int m_size; /* its size in bytes */

  CPair();
  ~CPair();
  void Set(int a, int b);
};

/* A BS picture past its magic (the game's picture.h has the same): its
 * size, then its bitstream, or "MCOL" and a table of the 16-pixel strips'
 * bitstreams */
struct BsPicture {
  u8 unk0[4];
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

struct Archive {
  enum { FLAG_SORTED = 8 };           /* flags: the entries sorted by hash */
  enum { ENTRY_SIZE_DEFAULT = 0x30 }; /* when entrySize is 0 */

  u32 count;
  u16 flags;     /* FLAG_* */
  u16 entrySize; /* 0: ENTRY_SIZE_DEFAULT */
  u32 unk8;
  u32 unkC;
  ArchiveEntry entries[1];
};

/* The language choice (Startup): the pad layer passes it to the language
 * callbacks (LanguageUp...), which step the column and the row. */
struct Choice {
  int done;
  int col;
  int row;

  Choice() {
    done = 0;
    col = 0;
    row = 0;
  }
};

/* A handler of the pad layer (lib/psyq/sces/input/pad2.h's H, 0x98 bytes):
 * its callbacks for the controller's type, each digital and analog button,
 * the axes and any analog change, called with the event (its value first),
 * the poll's argument and the handler's id. InputPoll takes one per
 * port. */
typedef void (*PadCallback)(int *ev, void *arg, int id);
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
extern CPair gPictureBuf;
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
 * over its grid by the pad's callbacks, and where the choice is written
 * for the game (0x80010004). */
extern PadHandler gLanguagePad;
extern u32 *gLanguageOut;
void Startup(void);
void LanguageFrameDraw(int x, int y, int color);
void LanguageDown(int *key, Choice *choice);
void LanguageUp(int *key, Choice *choice);
void LanguageRight(int *key, Choice *choice);
void LanguageLeft(int *key, Choice *choice);
void LanguageSelect(int *key, Choice *choice);
/* A BS picture decoded with the MDEC into VRAM at x, y, buf its scratch */
int PictureShow(CPair *buf, BsPicture *pic, int mode, int x, int y);
int MoviePlay(int a, void *movie, int c, int d); /* plays a movie (movie.h) */

/* src/sces/resources.c: the language choice's sound bank (a VAB's header
 * and body) and the pictures, BSx0 files: PictureShow is given what
 * follows the magic. */
extern u_char gMenuVh[];
extern u_char gMenuVb[];
extern u8 gPresentsBs[];
extern u8 gLanguageBs[];
extern u8 gTitleBs[];

/* MR3.DAT and the CD (system.cpp): the archive's entries found by their
 * names' CRC-32, read, and undone of their LZSS. */
extern u32 Crc32Table[256];
extern Archive *gArchive;               /* MR3.DAT */
extern int gCdReading;                  /* a CD read is going on */
extern void (**gCdReadHook)(void *buf); /* a hook on what CdReadSectors reads */
u32 Crc32(u8 *p, s32 len, u32 crc);
char *StrUpper(char *s);
ArchiveEntry *FindEntry(Archive *arc, const char *name);
Archive *OpenArchive(char *path, void *dest);
u8 *LoadFile(const char *name, u8 *dest, u32 *sizeOut);
void *LoadEntry(Archive *arc, const char *name, void *dest, u32 *size);
/* CdReadSectors' mode: CD_READ_ARCHIVE reads an archive's header, sized by
 * its first sector */
enum { CD_READ_DATA, CD_READ_ARCHIVE = 2 };
void *CdReadSectors(int mode, CdlLOC *loc, u32 size, void *dest);
/* LZSS data unpacked (from after its header: LZSS_MAGIC, the unpacked size) */
enum { LZSS_MAGIC = 0x53535A4C }; /* "LZSS" */
void LzssDecompress(u8 *src, u8 *dest);
/* The CD started: CdInit, then steps that are empty in this build: the
 * game's CdStart (chunk_72d) calls its CD audio's CdDaStart and CdDaReadToc
 * (lib/cdaudio) there, and its CdReadVolume. The boot's empty ones are named
 * for the game's, at the same places in CdStart */
int CdStart(int arg);
int CdDaReadToc(void);   /* empty */
int CdReadVolume(void);  /* empty */
void CdDaStart(int arg); /* empty */

/* The sound (system.cpp): libsnd, the reverb and the menu's sound bank. */
extern short gMenuVab;   /* the menu sound bank's VAB id */
extern char gSeqTable[]; /* the libsnd sequence table */
extern const char gVabTransBodyFailedMessage[]; /* "VAB trans body failed\n" */
int SoundInit(void);
void SoundEnd(void);
void SoundVolumeMax(void);
void ReverbOn(void);
void ReverbOff(void);
int MenuVabTransfer(void);

/* The graphics (system.cpp): double-buffered environments, an ordering
 * table and a primitive buffer. */
extern int D_8019DA50;
extern int gDrawSyncTime;      /* vblanks the last frame's drawing took */
extern volatile int gBufferId; /* the buffer being shown */
extern int D_8019DA60;
extern int D_8019DA64;
extern int D_8019DA68;
extern void *gOtBuf;
extern void *gPrimBuf;
extern DRAWENV gDrawEnv[2];
extern DISPENV gDispEnv[2];
extern int gInterlaced; /* 1: interlaced (h > 256) */
extern int gOtSize;     /* the ordering table's size */
extern void *D_8019DA70;
int GraphicsInit(int x, int y, int w, int h, int mode, int otSize,
                 int primCount, int clear);
void GraphicsFlip(void);
int GraphicsEnd(void);
void VramClear(void);
void GraphicsDrawSyncCb(void);
void GraphicsVSyncCb(void);
#ifdef __cplusplus
extern "C" {
#endif

/* The libraries' functions the signatures don't name, by their use */
void CdSetDebug(int mode); /* libcd, near CdInit */
void DrawPrim(void *prim); /* libgpu: DrawPrim, by its use */
int InputPoll(PadHandler *h,
              void *arg);     /* returns a value (the movie loop ignores it) */
void InputInit(int a, int b); /* libpad */
void InputSetStopAtFirst(int a); /* libpad */
void InputSetModes(int a);       /* libpad */
void InputQuit(void);            /* libpad */
int StopCallback(void);          /* libetc */
#ifdef __cplusplus
}
#endif

#endif
