#ifndef SCES_MOVIE_H
#define SCES_MOVIE_H

#include "sces/boot.h"
#include <libcd.h>
#include <libgpu.h>

/* The movie player (CINE\*.DPS, docs/formats/dps.md). It's Sony's
 * cd/MOVIE sample adapted: the functions keep the sample's names, and its
 * decoding environment has one image buffer instead of two. */

#define ST_HEADER_TYPE_MDEC 0x8001 /* StHEADER::type: a frame's MDEC data */

/* Sector header of a movie frame (Sony's StHEADER) */
typedef struct {
  u_short id;
  u_short type; /* ST_HEADER_TYPE_MDEC */
  u_short secCount;
  u_short nSectors;
  u_long frameCount;
  u_long frameSize;
  u_short width;
  u_short height;
  u_long headm; /* the frame data's first two words */
  u_long headv;
  u_long dummy;
} StHEADER;

#define DPS_HEADER_ID 0x5044 /* DPSHEADER::id: "DP" */
#define DPS_HEADER_TYPE 0x53 /* DPSHEADER::type: "S" */
/* the movie's last sector (its audio's end) reads "END" where the first has
 * width and height */
#define DPS_HEADER_END_WIDTH 0x4E45 /* "EN" */
#define DPS_HEADER_END_HEIGHT 0x44  /* "D" */

/* A .DPS file's first sector (docs/formats/dps.md) */
typedef struct {
  u_short id;   /* DPS_HEADER_ID */
  u_short type; /* DPS_HEADER_TYPE */
  u_char unk4[0xC];
  u_short width;
  u_short height;
  u_char unk14[8];
  u_short frames; /* the low half of a u32 */
} DPSHEADER;

/* An entry of the movie table Movie::s_table (24 bytes) */
typedef struct {
  char name[0x10]; /* in CINE\, without ";1" */
  int unk10;       /* 1: no CD audio fade at the end */
  int unk14;       /* 1: the pad only skips after the first 60 frames */
} MovieEntry;

typedef struct {
  u_long *vlcbuf[2]; /* VLC buffers (double buffered) */
  int vlcid;         /* the one being decoded */
  u_short *imgbuf;   /* decoded slice buffer */
  RECT rect[2];      /* where the frame goes in VRAM (double buffered) */
  int rectid;        /* the one being filled */
  RECT slice;        /* the strip one DecDCTout() fills */
  int isdone;        /* the whole frame is decoded */
} DECENV;

extern int
    StCdIntrFlag; /* libcd: StCdInterrupt is due (StCdIntrFlag in the sample) */

extern MovieEntry gMovies[]; /* the movies, the intro first */

/* The movie player's own side (movie.cpp): a movie of a table played, its
 * screen, the pads that cut it short, and the player's state, which the
 * sample's functions (str*) work on too */
#define MOVIE_RING_SECTORS 32      /* the streaming ring buffer's */
#define MOVIE_SKIP_AFTER_FRAMES 60 /* MovieEntry::unk14's frames */
#define MOVIE_COUNT 5              /* gMovies' entries (Movie::MOVIE_*) */

class Movie {
public:
  /* gMovies' entries */
  enum {
    MOVIE_INTRO,
    MOVIE_PODIUM,
    MOVIE_FINAL,
    MOVIE_LOGO_DSI,
    MOVIE_LOGO_EA
  };

  static u_long *s_vlcBuf0; /* VLC buffer 0 */
  static u_long *s_vlcBuf1; /* VLC buffer 1 */
  static u_long *s_ring;    /* streaming ring buffer */
  static int s_ending;
  static DISPENV s_disp[2];
  static DRAWENV s_draw[2];
  static DECENV s_dec;       /* the decoding environment */
  static u_long s_maxFrame;  /* the furthest frame */
  static u_long s_frame;     /* the current frame */
  static int s_width;        /* the movie's width */
  static int s_height;       /* and height */
  static int s_volume;       /* the CD audio volume, 16.16 */
  static u_long s_lastFrame; /* the movie's last frame */
  static MovieEntry *s_table;
  static int s_id; /* the movie being played */
  static int s_stopped;
  static int s_shown; /* the buffer being shown during a movie */
  static int s_skipped;
  static int s_framesShown;      /* frames shown */
  static CdlLOC s_loc;           /* where the movie's frames start */
  static InputHandler s_pads[2]; /* the pads' during a movie */

  /* Plays movie id of the table movies (unused: a value never read; unless
   * keepScreen, the movie screen set up first) */
  static int Play(int id, MovieEntry *movies, int unused, int keepScreen);
  static void ScreenInit(int w, int h);
  static void ShowBuffer(int id);
  static void KeySkip(Ev *event);
  static void KeyStop(Ev *event);

private:
  static void StopCallbacks(void);
  static void FadeOut(void);
};
#ifdef __cplusplus
extern "C" {
#endif
int InputBothButtons(
    void); /* returns the pad bits (the movie loop ignores them) */
#ifdef __cplusplus
}
#endif

void strKickCD(CdlLOC *loc, int mode);
void strSync(DECENV *dec, int mode);
/* strNextVlc's results; Play also tests STR_SKIP and STR_STOP, which it
 * never returns in this build */
enum { STR_OK, STR_NO_FRAME = -1, STR_SKIP = -2, STR_STOP = -3 };
int strNextVlc(DECENV *dec);
/* The decoder callback; one type for the declaration and the definition
 * (a function pointer type spelled inside extern "C" is a different type). */
typedef void (*StrCallback)(void);

void strInit(CdlLOC *loc, int unused, StrCallback callback, int mode);
void strSetDefDecEnv(DECENV *dec, int x0, int y0, int x1, int y1, int width,
                     int height);
u_long *strNext(DECENV *dec);
void strCallback(void);
#ifdef __cplusplus
extern "C" {
#endif
void VlcDecode(u_long *in, u_long *out);
void VlcInit(void);
#ifdef __cplusplus
}
#endif

#endif
