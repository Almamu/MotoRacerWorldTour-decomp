/* libsnd: the sound sequencer, its voice banks (VABs) and the reverb. (libsnd's
 * modules in lib/psyq/src/libsnd/ have a libsnd.h of their own.) */
#ifndef _LIBSND_H_
#define _LIBSND_H_

#include <sys/types.h>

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
