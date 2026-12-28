#ifndef SCES_BOOT_H
#define SCES_BOOT_H

#include "common.h"
#include "psyq.h"

/* The boot executable's own code (src/sces/chunk_*.cpp) is C++, built
 * with GCC 2.91.66. Its free functions are declared extern "C" here so
 * their names in config/sces/symbol_addrs.txt stay plain; that doesn't
 * change the code they compile to. */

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
    u32 count;
    u16 flags;     /* bit 3: entries sorted by hash */
    u16 entrySize; /* 0: 0x30 */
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

#ifdef __cplusplus
extern "C" {
#endif

/* main (chunk_01): the pictures' work area and the two buffers it spans,
 * the movies' VLC buffers later; the game's entry point. */
extern CPair gPictureBuf;
extern u8 gWorkBuf0[];
extern u8 gWorkBuf1[];
void PictureBufStaticInit(void); /* gPictureBuf's construction (_GLOBAL_.I) */
void PictureBufStaticFini(void); /* and destruction (_GLOBAL_.D) */
/* The game's entry point: LANGIMG.DAT's first word. The game loads at a
 * fixed address and main reads it through a literal pointer (a declared
 * symbol puts the address in another register). */
#define GAME_ENTRY (*(void (**)(void))0x800117F0)

/* The language choice (chunk_00, chunk_01): the picture, the frame moved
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

/* MR3.DAT and the CD (chunk_01b): the archive's entries found by their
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
void *CdReadSectors(int mode, CdlLOC *loc, u32 size, void *dest);
void LzssDecompress(u8 *src, u8 *dest);
/* The CD started: CdInit, then steps that are empty in this build: the
 * game's CdStart (chunk_72d) calls its CD audio's CdDaStart and CdDaReadToc
 * (lib/cdaudio) there, and its CdReadVolume. The boot's empty ones are named
 * for the game's, at the same places in CdStart */
int CdStart(int arg);
int CdDaReadToc(void);   /* empty */
int CdReadVolume(void);  /* empty */
void CdDaStart(int arg); /* empty */

/* The sound (chunk_01b): libsnd, the reverb and the menu's sound bank. */
extern short gMenuVab;                          /* the menu sound bank's VAB id */
extern char gSeqTable[];                        /* the libsnd sequence table */
extern const char gVabTransBodyFailedMessage[]; /* "VAB trans body failed\n" */
int SoundInit(void);
void SoundEnd(void);
void SoundVolumeMax(void);
void ReverbOn(void);
void ReverbOff(void);
int MenuVabTransfer(void);

/* The graphics (chunk_01b): double-buffered environments, an ordering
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
int GraphicsInit(int x, int y, int w, int h, int mode, int otSize, int primCount, int clear);
void GraphicsFlip(void);
int GraphicsEnd(void);
void VramClear(void);
void GraphicsDrawSyncCb(void);
void GraphicsVSyncCb(void);

/* The libraries' functions the signatures don't name, by their use */
void CdSetDebug(int mode); /* libcd, near CdInit */
/* The heap's malloc and realloc (lib/psyq/src/heap), declared returning int
 * as the boot executable was built (it changes the registers after the
 * calls), under C names of their own: psyq.h declares the standard ones. */
int BootMalloc(u32 size) __asm__("malloc");
int BootRealloc(void *p, u32 size) __asm__("realloc");
void DrawPrim(void *prim);               /* libgpu: DrawPrim, by its use */
int InputPoll(PadHandler *h, void *arg); /* returns a value (the movie loop ignores it) */
void InputInit(int a, int b);            /* libpad */
void InputSetStopAtFirst(int a);         /* libpad */
void InputSetModes(int a);               /* libpad */
void InputQuit(void);                    /* libpad */
int StopCallback(void);                  /* libetc */

#ifdef __cplusplus
}
#endif

#endif
