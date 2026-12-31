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
enum {
  GPU_TAG_ADDR_MASK = 0xFFFFFF, // a tag's next primitive's address
  GPU_SEMI_TRANS = 0x02,        // a code's bit: semi-transparent
  GPU_RAW_TEXTURE = 0x01,       // a code's bit: the texture not shaded

  GPU_POLY_F3 = 0x20,
  GPU_POLY_FT3 = 0x24,
  GPU_POLY_F4 = 0x28,
  GPU_POLY_FT4 = 0x2C,
  GPU_POLY_G3 = 0x30,
  GPU_POLY_GT3 = 0x34,
  GPU_POLY_G4 = 0x38,
  GPU_POLY_GT4 = 0x3C,
  GPU_LINE_F2 = 0x40, // a flat line, two points
  GPU_LINE_F3 = 0x48, // a flat polyline, three points ended by 0x55555555
  GPU_LINE_F4 = 0x4C, // a flat polyline, four points ended by 0x55555555
  GPU_TILE = 0x60,
  GPU_SPRT = 0x64,

  GPU_DRAW_MODE = 0xE1,              // the texture page, rate, dithering
  GPU_DRAW_AREA_TOP_LEFT = 0xE3,     // the drawing area's top left corner
  GPU_DRAW_AREA_BOTTOM_RIGHT = 0xE4, // and its bottom right
  GPU_DRAW_RATE = 0x60,        // the draw mode's semi-transparency rate bits
  GPU_DRAW_RATE_SHIFT = 5,     // and their place
  GPU_DRAW_DITHER = 0x200,     // the draw mode's dithering
  GPU_DRAW_TO_DISPLAY = 0x400, // the draw mode's drawing to the shown area
  GPU_CODE_SHIFT = 24,         // a code's place in its word
  GPU_TAG_LEN_SHIFT = 24,      // a tag's word count's place (P_TAG's len)
  GPU_TPAGE_MASK = 0x1FF,      // the draw mode word's texture page bits
  GPU_AREA_COORD_MASK = 0x3FF, // a drawing area corner's x and y
  GPU_AREA_Y_SHIFT = 10,       // and the y's place

  GPU_POLYLINE_END = 0x55555555 // the word after a polyline's last point
};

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
