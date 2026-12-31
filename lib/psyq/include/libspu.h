/* libspu: the sound processor. (libspu's modules in lib/psyq/src/libspu/ have
 * a libspu.h of their own.) */
#ifndef _LIBSPU_H_
#define _LIBSPU_H_

/* An on_off argument (SpuSetKey, SpuSetReverb, SpuSetReverbVoice, ...) */
#define SpuOff 0
#define SpuOn 1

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
enum {
  SPU_VOICE_VOLL = 1 << 0,
  SPU_VOICE_VOLR = 1 << 1,
  SPU_VOICE_PITCH = 1 << 4,
  SPU_VOICE_WDSA = 1 << 7,
  SPU_VOICE_LSAX = 1 << 16,
  SPU_VOICE_ADSR_ADSR1 = 1 << 17,
  SPU_VOICE_ADSR_ADSR2 = 1 << 18
};

/* SpuSetReverbModeType's modes */
enum {
  SPU_REV_MODE_OFF,
  SPU_REV_MODE_ROOM,
  SPU_REV_MODE_STUDIO_A,
  SPU_REV_MODE_STUDIO_B,
  SPU_REV_MODE_STUDIO_C,
  SPU_REV_MODE_HALL,
  SPU_REV_MODE_SPACE,
  SPU_REV_MODE_ECHO,
  SPU_REV_MODE_DELAY,
  SPU_REV_MODE_PIPE
};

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
