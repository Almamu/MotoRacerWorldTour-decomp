/* libgpu: the GPU's display and drawing environments, its packets and the
 * ordering tables they're drawn from, and VRAM's images. */
#ifndef _LIBGPU_H_
#define _LIBGPU_H_

#include <sys/types.h>

typedef struct {
  short x, y; /* top left */
  short w, h; /* size */
} RECT;

/* A primitive's tag: the next one's address and the words that follow */
typedef struct {
  unsigned addr : 24;
  unsigned len : 8;
  u_char r0, g0, b0, code;
} P_TAG;

/* A texture page's packet (an 0xE1 draw mode word) */
typedef struct {
  u_long tag;
  u_long code[1];
} DR_TPAGE;

/* A drawing offset's packet */
typedef struct {
  u_long tag;
  u_long code[2];
} DR_OFFSET;

/* A flat-shaded quadrangle */
typedef struct {
  u_long tag;
  u_char r0, g0, b0, code;
  short x0, y0;
  short x1, y1;
  short x2, y2;
  short x3, y3;
} POLY_F4;

/* A Gouraud-shaded quadrangle */
typedef struct {
  u_long tag;
  u_char r0, g0, b0, code;
  short x0, y0;
  u_char r1, g1, b1, pad1;
  short x1, y1;
  u_char r2, g2, b2, pad2;
  short x2, y2;
  u_char r3, g3, b3, pad3;
  short x3, y3;
} POLY_G4;

/* A sprite */
typedef struct {
  u_long tag;
  u_char r0, g0, b0, code;
  short x0, y0;
  u_char u0, v0;
  u_short clut;
  short w, h;
} SPRT;

typedef struct {
  RECT disp;
  RECT screen;
  u_char isinter, isrgb24, pad0, pad1;
} DISPENV; /* 0x14 bytes */

typedef struct {
  RECT clip;
  short ofs[2];
  RECT tw;
  u_short tpage;
  u_char dtd, dfe, isbg, r0, g0, b0;
  u_long dr_env[16];
} DRAWENV; /* 0x5C bytes */

// The GPU's packet codes (a primitive's first colour word's top byte) and the
// draw mode word's bits, as the game's packets write them (the SDK's libgpu
// sets them through its setPoly*/setSprt* macros, which this build doesn't
// have).
#define GPU_TAG_ADDR_MASK 0xFFFFFF /* a tag's next primitive's address */
#define GPU_SEMI_TRANS 0x02        /* a code's bit: semi-transparent */
#define GPU_RAW_TEXTURE 0x01       /* a code's bit: the texture not shaded */

#define GPU_POLY_F3 0x20
#define GPU_POLY_FT3 0x24
#define GPU_POLY_F4 0x28
#define GPU_POLY_FT4 0x2C
#define GPU_POLY_G3 0x30
#define GPU_POLY_GT3 0x34
#define GPU_POLY_G4 0x38
#define GPU_POLY_GT4 0x3C
#define GPU_LINE_F2 0x40 /* a flat line, two points */
/* flat polylines, three and four points ended by GPU_POLYLINE_END */
#define GPU_LINE_F3 0x48
#define GPU_LINE_F4 0x4C
#define GPU_TILE 0x60
#define GPU_SPRT 0x64

#define GPU_DRAW_MODE 0xE1              /* the texture page, rate, dithering */
#define GPU_DRAW_AREA_TOP_LEFT 0xE3     /* the drawing area's top left corner */
#define GPU_DRAW_AREA_BOTTOM_RIGHT 0xE4 /* and its bottom right */
#define GPU_DRAW_RATE 0x60    /* the draw mode's semi-transparency rate bits */
#define GPU_DRAW_RATE_SHIFT 5 /* and their place */
#define GPU_DRAW_DITHER 0x200 /* the draw mode's dithering */
/* the draw mode's drawing to the shown area */
#define GPU_DRAW_TO_DISPLAY 0x400
#define GPU_CODE_SHIFT 24         /* a code's place in its word */
#define GPU_TAG_LEN_SHIFT 24      /* a tag's word count's place (P_TAG's len) */
#define GPU_TPAGE_MASK 0x1FF      /* the draw mode word's texture page bits */
#define GPU_AREA_COORD_MASK 0x3FF /* a drawing area corner's x and y */
#define GPU_AREA_Y_SHIFT 10       /* and the y's place */

/* the word after a polyline's last point */
#define GPU_POLYLINE_END 0x55555555

#define GPU_QUAD 0x08 // a polygon code's bit: four points, not three

#ifdef __cplusplus
extern "C" {
#endif

void ResetGraph(int mode);
void SetGraphDebug(int level);
DISPENV *PutDispEnv(DISPENV *env);
DRAWENV *PutDrawEnv(DRAWENV *env);
int DrawSync(int mode);
void DrawOTag(u_long *p);
void ClearOTagR(u_long *ot, int n);
int DrawSyncCallback(void (*f)(void));
int ClearImage(RECT *rect, u_char r, u_char g, u_char b);
int MoveImage(RECT *rect, int x, int y);
int LoadImage(RECT *rect, u_long *p);
int StoreImage(RECT *rect, u_long *p);
DRAWENV *SetDefDrawEnv(DRAWENV *env, int x, int y, int w, int h);
DISPENV *SetDefDispEnv(DISPENV *env, int x, int y, int w, int h);
void SetDrawOffset(DR_OFFSET *p, u_short *ofs);
void SetDispMask(int mask);
void DrawPrim(void *p);

#ifdef __cplusplus
}
#endif

#endif
