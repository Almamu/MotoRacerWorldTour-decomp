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

/* The drive's commands (CdControl's com), the modes CdlSetmode sets and
 * CdRead/CdRead2 read in, and what CdReady and CdSync return */
#define CdlNop 0x01
#define CdlPlay 0x03
#define CdlReadN 0x06
#define CdlPause 0x09
#define CdlSetfilter 0x0D
#define CdlSetmode 0x0E
#define CdlSeekL 0x15

#define CdlModeDA 0x01    /* CD-DA played */
#define CdlModeAP 0x02    /* paused at the track's end */
#define CdlModeSF 0x08    /* the ADPCM's subheader filter on */
#define CdlModeSize1 0x20 /* 2340-byte sectors */
#define CdlModeRT 0x40    /* ADPCM played */
#define CdlModeSpeed 0x80 /* double speed */
#define CdlModeStream 0x100

#define CdlNoIntr 0x00
#define CdlDataReady 0x01
#define CdlComplete 0x02
#define CdlAcknowledge 0x03
#define CdlDataEnd 0x04
#define CdlDiskError 0x05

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

/* libcd's own wait for a command (CdSync's): mode 0 waits, 1 only asks */
int CD_sync(int mode, u_char *result);

#ifdef __cplusplus
}
#endif

#endif
