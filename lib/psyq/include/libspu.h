/* libspu: the sound processor. (libspu's modules in lib/psyq/src/libspu/ have
 * a libspu.h of their own.) */
#ifndef _LIBSPU_H_
#define _LIBSPU_H_

/* An on_off argument (SpuSetKey, SpuSetReverb, SpuSetReverbVoice, ...) */
#define SpuOff 0
#define SpuOn 1

/* SpuGetKeyStatus's and SpuGetAllKeysStatus's states: the key, and its
 * envelope */
#define SPU_OFF 0
#define SPU_ON 1
#define SPU_OFF_ENV_ON 2
#define SPU_ON_ENV_OFF 3

/* SpuSetTransferMode's modes */
#define SpuTransferByDMA 0
#define SpuTransferByIO 1

/* SpuIsTransferCompleted's flag: whether it waits */
#define SPU_TRANSFER_PEEK 0
#define SPU_TRANSFER_WAIT 1

typedef struct {
  short left;
  short right;
} SpuVolume;

/* A voice's attributes, those mask's bits name set by SpuNSetVoiceAttr */
typedef struct {
  unsigned long voice;
  unsigned long mask;
  SpuVolume volume;
  SpuVolume volmode;
  SpuVolume volumex;
  unsigned short pitch;
  unsigned short note;
  unsigned short sample_note;
  short envx;
  unsigned long addr;
  unsigned long loop_addr;
  long a_mode;
  long s_mode;
  long r_mode;
  unsigned short ar;
  unsigned short dr;
  unsigned short sr;
  unsigned short rr;
  unsigned short sl;
  unsigned short adsr1;
  unsigned short adsr2;
} SpuVoiceAttr;

/* SpuVoiceAttr's mask */
#define SPU_VOICE_VOLL (1 << 0)
#define SPU_VOICE_VOLR (1 << 1)
#define SPU_VOICE_PITCH (1 << 4)
#define SPU_VOICE_WDSA (1 << 7)
#define SPU_VOICE_LSAX (1 << 16)
#define SPU_VOICE_ADSR_ADSR1 (1 << 17)
#define SPU_VOICE_ADSR_ADSR2 (1 << 18)

/* SpuSetReverbModeType's modes */
#define SPU_REV_MODE_OFF 0
#define SPU_REV_MODE_ROOM 1
#define SPU_REV_MODE_STUDIO_A 2
#define SPU_REV_MODE_STUDIO_B 3
#define SPU_REV_MODE_STUDIO_C 4
#define SPU_REV_MODE_HALL 5
#define SPU_REV_MODE_SPACE 6
#define SPU_REV_MODE_ECHO 7
#define SPU_REV_MODE_DELAY 8
#define SPU_REV_MODE_PIPE 9

#ifdef __cplusplus
extern "C" {
#endif

void SpuInit(void);
void SpuQuit(void);
void SpuSetCommonMasterVolume(short left, short right);
void SpuSetCommonCDVolume(short left, short right);
void SpuSetCommonCDMix(long cd_mix);
long SpuSetReverb(long on_off);
long SpuSetReverbModeType(long mode);
void SpuSetReverbModeDepth(short depth_left, short depth_right);
long SpuClearReverbWorkArea(long rev_mode);
unsigned long SpuSetReverbVoice(long on_off, unsigned long voice_bit);
unsigned long SpuSetPitchLFOVoice(long on_off, unsigned long voice_bit);
void SpuGetAllKeysStatus(char *status);
void SpuNSetVoiceAttr(int vNum, SpuVoiceAttr *arg);
void SpuSetKey(long on_off, unsigned long voice_bit);
long SpuSetTransferMode(long mode);
unsigned long SpuSetTransferStartAddr(unsigned long addr);
unsigned long SpuWrite(unsigned char *addr, unsigned long size);
long SpuIsTransferCompleted(long flag);

#ifdef __cplusplus
}
#endif

#endif
