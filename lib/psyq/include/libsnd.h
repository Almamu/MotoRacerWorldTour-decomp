/* libsnd: the sound sequencer, its voice banks (VABs) and the reverb. (libsnd's
 * modules in lib/psyq/src/libsnd/ have a libsnd.h of their own.) */
#ifndef _LIBSND_H_
#define _LIBSND_H_

#include <sys/types.h>

/* SsSetTickMode's ticks: the sequencer's calls a second */
#define SS_NOTICK 0x1000
#define SS_NOTICK0 0
#define SS_TICK60 1
#define SS_TICK240 2
#define SS_TICK120 3
#define SS_TICK50 4
#define SS_TICKVSYNC 5

/* SsVabTransCompleted's flag: whether it waits for the transfer */
#define SS_IMMEDIATE 0
#define SS_WAIT_COMPLETED 1

/* SsUtSetReverbType's types */
#define SS_REV_TYPE_OFF 0
#define SS_REV_TYPE_ROOM 1
#define SS_REV_TYPE_STUDIO_A 2
#define SS_REV_TYPE_STUDIO_B 3
#define SS_REV_TYPE_STUDIO_C 4
#define SS_REV_TYPE_HALL 5
#define SS_REV_TYPE_SPACE 6
#define SS_REV_TYPE_ECHO 7
#define SS_REV_TYPE_DELAY 8
#define SS_REV_TYPE_PIPE 9

/* SsSetSerialAttr's input (A: the CD, B: the external one), attribute and
 * mode */
#define SS_SERIAL_A 0
#define SS_SERIAL_B 1
#define SS_MIX 0
#define SS_REV 1
#define SS_SOFF 0
#define SS_SON 1

#ifdef __cplusplus
extern "C" {
#endif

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

#ifdef __cplusplus
}
#endif

#endif
