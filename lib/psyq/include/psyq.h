#ifndef PSYQ_H
#define PSYQ_H

/* Declarations of the PsyQ library functions and types the game code
 * uses, written from their use and Sony's documented interfaces (the SDK's
 * own headers aren't part of this repository). Add what you need. */

#include "common.h"

typedef unsigned char u_char;
typedef unsigned short u_short;
typedef unsigned int u_int;
typedef unsigned long u_long;

typedef struct {
  short x, y; /* top left */
  short w, h; /* size */
} RECT;

typedef struct {
  u_char minute, second, sector, track;
} CdlLOC;

/* libgte's */
typedef struct {
  short vx, vy, vz, pad;
} SVECTOR;

typedef struct {
  short vx, vy;
} DVECTOR;

typedef struct {
  short m[3][3]; /* 3x3 rotation, 1.0 = 0x1000 */
  long t[3];     /* translation */
} MATRIX;

typedef struct {
  u_char val0, val1, val2, val3; /* CD L to SPU L, L to R, R to R, R to L */
} CdlATV;

typedef struct {
  u_char file, chan;
  u_short pad;
} CdlFILTER;

typedef struct {
  CdlLOC pos;
  u_long size;
  char name[16];
} CdlFILE;

/* libgpu display and drawing environments */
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

#ifdef __cplusplus
extern "C" {
#endif

int printf(const char *fmt, ...);
/* Declared returning int in what the game was built against: with void the
 * registers after the call come out differently. */
int free(void *p);
void *malloc(unsigned int n);
char *strcpy(char *dst, const char *src);
char *strcat(char *dst, const char *src);
int sprintf(char *buf, const char *fmt, ...);
int bcmp(const void *a, const void *b, int n);
/* The heap's (lib/psyq/src/heap: HEAP_LARGEST, HEAP_REALLOC): the largest free
 * block's size, and a block resized (shrunk in place, or moved) */
unsigned int HeapLargestFree(void);
void *realloc(void *p, unsigned int n);

/* libapi */
int EnterCriticalSection(void);
void ExitCriticalSection(void);
void *InterruptCallback(int irq, void (*f)());
/* The callback as the game's handlers are declared (void, no arguments) */
long OpenEvent(unsigned long desc, long spec, long mode, void (*func)(void));
long EnableEvent(long event);
long SetSp(long sp); /* the stack pointer set, the old one returned */

/* libetc */
int VSync(int mode);
int VSyncCallback(void (*f)(void));
void ResetCallback(void);
void ResetGraph(int mode);
void SetGraphDebug(int level);
int SetVideoMode(long mode);

/* libcd */
int CdInit(void);
int CdControlF(u_char com, u_char *param);
int CdMix(CdlATV *vol);
int CdGetToc(CdlLOC *loc);
int CdControl(u_char com, u_char *param, u_char *result);
int CdControlB(u_char com, u_char *param, u_char *result);
int CdReady(int mode, u_char *result);
int CdGetSector(void *madr, int size);
int CdRead(int sectors, u_long *buf, int mode);
int CdReadSync(int mode, u_char *result);
int CdRead2(long mode);
void (*CdDataCallback(void (*func)()))();
int CdReadyCallback(void (*func)(int status, u_char *result));
CdlFILE *CdSearchFile(CdlFILE *fp, char *name);
int CdPosToInt(CdlLOC *p);
CdlLOC *CdIntToPos(int i, CdlLOC *p);
void StCdInterrupt(void);
int StGetNext(u_long **addr, u_long **header);

/* libcd streaming */
void StSetRing(u_long *ring_addr, u_long ring_size);
void StSetStream(u_long mode, u_long start_frame, u_long end_frame,
                 void (*func1)(), void (*func2)());
void StFreeRing(u_long *base);

/* libgpu */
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

/* libgte */
void InitGeom(void);
void SetGeomScreen(long h);
long ratan2(long y, long x);

/* libsnd */
void SsInit(void);
void SsSetTableSize(char *table, short s_max, short t_max);
void SsSetTickMode(long tick_mode);
void SsStart(void);
short SsVabOpenHead(u_char *addr, short vabid);
short SsUtKeyOn(short vabId, short prog, short tone, short note, short fine,
                short voll, short volr);
void SsSetMVol(short voll, short volr);
void SsVabClose(short vab_id);
void SsEnd(void);
void SsQuit(void);
void SsSetSerialVol(short s_num, short voll, short volr);
void SsSetSerialAttr(char s_num, char attr, char mode);
void SsUtReverbOn(void);
void SsUtReverbOff(void);
void SsUtSetReverbType(short type);
void SsUtSetReverbDepth(short ldepth, short rdepth);
short SsVabTransBody(u_char *addr, short vabid);
short SsVabTransCompleted(short immediateFlag);

/* libspu */
long SpuClearReverbWorkArea(long rev_mode);

/* libpress */
int DecDCToutCallback(void (*func)(void));
void DecDCTout(u_long *buf, int size);
void DecDCTReset(int mode);
int DecDCTBufSize(u_long *bs);
void DecDCTin(u_long *buf, int mode);
int DecDCToutSync(int mode);

#ifdef __cplusplus
}
#endif

#endif
