#ifndef SCES_MOVIE_H
#define SCES_MOVIE_H

#include "sces/boot.h"
#include <libcd.h>
#include <libgpu.h>
#include <libpress.h>

/* The movie player (CINE\*.DPS, docs/formats/dps.md). It's Sony's
 * cd/MOVIE sample adapted: the functions keep the sample's names, and its
 * decoding environment has one image buffer instead of two. */

/* Sector header of a movie frame (Sony's StHEADER) */
typedef struct {
  enum { TYPE_MDEC = 0x8001 }; /* type: a frame's MDEC data */

  u_short id;
  u_short type; /* TYPE_MDEC */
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

/* A .DPS file's first sector (docs/formats/dps.md) */
typedef struct {
  enum {
    ID_DPS = 0x5044, /* id: "DP" */
    TYPE_DPS = 0x53, /* type: "S" */
    /* the movie's last sector (its audio's end) reads "END" where the first
     * has width and height */
    END_WIDTH = 0x4E45, /* "EN" */
    END_HEIGHT = 0x44   /* "D" */
  };

  u_short id;   /* ID_DPS */
  u_short type; /* TYPE_DPS */
  u_char unk4[0xC];
  u_short width;
  u_short height;
  u_char unk14[8];
  u_short frames; /* the low half of a u32 */
} DPSHEADER;

/* An entry of the movie table gMovieTable (24 bytes) */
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

extern u_long *gMovieVlcBuf0; /* VLC buffer 0 */
extern u_long *gMovieVlcBuf1; /* VLC buffer 1 */
extern u_long *gMovieRing;    /* streaming ring buffer */
extern int gMovieEnding;
extern u_short gSliceBuf[]; /* decoded slice buffer */
extern DISPENV gMovieDisp[2];
extern DRAWENV gMovieDraw[2];
extern DECENV gMovieDec; /* the decoding environment */
extern int
    StCdIntrFlag; /* libcd: StCdInterrupt is due (StCdIntrFlag in the sample) */
extern u_long gMovieMaxFrame;  /* the furthest frame */
extern u_long gMovieFrame;     /* the current frame */
extern int gMovieWidth;        /* the movie's width */
extern int gMovieHeight;       /* and height */
extern int gMovieVolume;       /* the CD audio volume, 16.16 */
extern u_long gMovieLastFrame; /* the movie's last frame */
extern MovieEntry *gMovieTable;
extern int gMovieId;         /* the movie being played */
extern MovieEntry gMovies[]; /* the movies, the intro first */
extern int gMovieStopped;
extern int gMovieShown; /* the buffer being shown during a movie */
extern int gMovieSkipped;
extern int gMovieFramesShown;    /* frames shown */
extern CdlLOC gMovieLoc;         /* where the movie's frames start */
extern PadHandler gMoviePads[2]; /* the pads' during a movie */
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
int strNextVlc(DECENV *dec);
/* The decoder callback; one type for the declaration and the definition
 * (a function pointer type spelled inside extern "C" is a different type). */
typedef void (*StrCallback)(void);

/* Plays movie id of the table movies (unused: a value never read; unless
 * keepScreen, the movie screen set up first) */
int MoviePlay(int id, MovieEntry *movies, int unused, int keepScreen);
void strInit(CdlLOC *loc, int unused, StrCallback callback, int mode);
void strSetDefDecEnv(DECENV *dec, int x0, int y0, int x1, int y1, int w, int h);
void MovieShowBuffer(int id);
u_long *strNext(DECENV *dec);
void strCallback(void);
void MovieKeySkip(int *key);
void MovieScreenInit(int w, int h);
void Rgb24To15(CPair *buf, u_long *p, int w,
               int h); /* 24-bit MDEC output to 15-bit, dithered */
void MovieKeyStop(int *key);
#ifdef __cplusplus
extern "C" {
#endif
void VlcDecode(u_long *in, u_long *out);
void VlcInit(void);
#ifdef __cplusplus
}
#endif

#endif
