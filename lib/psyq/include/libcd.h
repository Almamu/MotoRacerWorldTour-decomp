/* libcd: the CD-ROM drive, its files and its streaming. (libcd's modules in
 * lib/psyq/src/libcd/ have a libcd.h of their own.) */
#ifndef _LIBCD_H_
#define _LIBCD_H_

#include <sys/types.h>

typedef struct {
  u_char minute, second, sector, track;
} CdlLOC;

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

#ifdef __cplusplus
extern "C" {
#endif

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
void CdSetDebug(int level);

/* streaming */
void StCdInterrupt(void);
int StGetNext(u_long **addr, u_long **header);
void StSetRing(u_long *ring_addr, u_long ring_size);
void StSetStream(u_long mode, u_long start_frame, u_long end_frame,
                 void (*func1)(), void (*func2)());
void StFreeRing(u_long *base);

#ifdef __cplusplus
}
#endif

#endif
