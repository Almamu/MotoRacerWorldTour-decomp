#ifndef LANGIMG_SOUND_H
#define LANGIMG_SOUND_H

#include "common.h"
#include "langimg/vector.h"
#include "sndworld.h"
#include <libetc.h>
#include <libspu.h>
#include <string.h>

/* The game's sound code (sndengine.cpp): the SPU's 24 voices, the 30 sound
 * slots that hold them, the bank (its directory, the VAB and its notes,
 * SndNote) and the notes played, panned or placed in 3D; and its world
 * (sndworld.cpp): the note map, the 64 emitters (handles), the sounds played
 * on them and the bank loaded, heard by the listener (sndlistener.cpp).
 * The engine's functions (Snd...) are plain functions; the world's,
 * its emitters' and listeners' are their methods (sndworld.h). Some keep
 * placeholders. */

/* A voice a sound plays on */
typedef struct {
  s8 voice; /* -1: none */
  u8 unk1;
} SlotVoice;

/* One of the 24 voices' bookkeeping (gSndVoices) */
typedef struct {
  int unk0;
  int unk4;
  u16 unk8;         /* priority: the level it was started at */
  u16 unkA;         /* bit 0: pitch LFO on */
  SlotVoice *owner; /* the sound's entry for it */
} Voice;

/* A tone of a VAB (Sony's VagAtr, 32 bytes): the tones follow the VAB's
 * header and its 128 programs, 16 to a program */
typedef struct {
  u8 prior;
  u8 mode; /* 4: reverb */
  u8 vol;
  u8 pan;
  u8 center;
  u8 shift; /* fine tune */
  u8 min;
  u8 max;
  u8 vibW;
  u8 vibT;
  u8 porW;
  u8 porT;
  u16 unkC; /* the sample rate, in Sony's pbmin and pbmax */
  u8 unkE[2];
  u16 adsr1;
  u16 adsr2;
  short prog;
  short vag;
  short reserved[4];
} VagAtr;

/* A playing sound (gSndSlots, 30 of them, 20 bytes each). A handle is
 * the slot number in its low 5 bits, the sound in the next 10 and a
 * serial number in the high 16. */
typedef struct {
  short unk0; /* the sound; -1: free */
  u16 unk2;   /* the serial number */
  short unk4; /* voices */
  u16 unk6;   /* bit 0: keep the slot when its voices stop */
  SlotVoice voices[6];
} SoundSlot;

/* Clears bits of a slot's flags; through an inline the original's ~bits
 * stays in a register (decomp-permuter's idea for SndSlotsFree). */
static inline void ClearFlags(u16 *flags, int bits) { *flags &= ~bits; }

/* Frees a sound slot: no voices, no sound, not kept (SndFreeAll,
 * SndSlotsFree, SndSlotsCollect). */
static inline void FreeSlot(SoundSlot *s) {
  s->unk4 = 0;
  s->unk0 = -1;
  ClearFlags(&s->unk6, 1);
}

/* The sound bank's directory (gSndDir) */
typedef struct {
  char name[0x20];
  int value;
} DirEntry;

typedef struct {
  int name; /* 4 letters, upper case */
  u8 unk4[0x1C];
} DirName;

typedef struct {
  u8 unk0;
  s8 unk1;
  u8 unk2[0xE];
} DirRecord;

/* A note of the bank (44 bytes, gSndNotes): a tone of the VAB, and the
 * next note of its sound */
typedef struct {
  u8 prog; /* its VAB program */
  u8 unk1;
  u8 tone;    /* and the tone in it */
  u8 next;    /* the sound's next note, in notes from this one; 0xFF ends it */
  u16 flags;  /* 1 keyed off with the one before, 0x10 looped, 0x100 stereo,
                 0x200 not panned (in 3D) */
  u16 loop;   /* where the loop starts, in 16-byte blocks */
  u16 length; /* SndNoteChainLength: its length, by its tone's rate */
  short
      start; /* where it starts, in 16-byte blocks; -1 at the sample's start */
  char name[0x20];
} SndNote;

/* The bank file starts with it; its pointers are offsets in the file
 * until SndLoadBank relocates them. */
typedef struct {
  u8 flags; /* 0x80: (gSndSpuState 4, else 2) */
  u8 unk1[3];
  u32 count; /* entries */
  int nNames;
  SndNote *notes; /* gSndNotes */
  DirEntry *entries;
  DirName *names;
  u8 *records; /* a VAB header, then a DirRecord per name */
  u8 *samples; /* the VAB's samples, freed once in SPU memory */
} Dir;

/* libspu's */
typedef struct {
  short left;
  short right;
} SpuVolume;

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
#ifdef __cplusplus
extern "C" {
#endif

#define SPU_VOICE_VOLL (1 << 0)
#define SPU_VOICE_VOLR (1 << 1)
#define SPU_VOICE_PITCH (1 << 4)
#define SPU_VOICE_WDSA (1 << 7)
#define SPU_VOICE_LSAX (1 << 16)
#define SPU_VOICE_ADSR_ADSR1 (1 << 17)
#define SPU_VOICE_ADSR_ADSR2 (1 << 18)

/* libspu, libetc, libc */
void SpuSetCommonCDVolume(short left, short right);
long SpuSetReverb(long on_off);
long SpuSetReverbModeType(long mode);
void SpuSetReverbModeDepth(short depth_left, short depth_right);
long SpuClearReverbWorkArea(long mode);
void SpuGetAllKeysStatus(char *status);
void SpuQuit(void);
void SpuNSetVoiceAttr(int vNum, SpuVoiceAttr *arg);
long SpuSetTransferMode(long mode);
unsigned long SpuSetTransferStartAddr(unsigned long addr);
unsigned long SpuWrite(unsigned char *addr, unsigned long size);
long SpuIsTransferCompleted(long flag);
void SpuSetKey(long on_off, unsigned long voice_bit);
unsigned long SpuSetPitchLFOVoice(long on_off, unsigned long voice_bit);
unsigned long SpuSetReverbVoice(long on_off, unsigned long voice_bit);
void SpuInit(void);
void SpuSetCommonMasterVolume(short left, short right);
void SpuSetCommonCDMix(long cd_mix);
void *memset(void *p, int c, size_t n);
char *strncpy(char *dst, const char *src, size_t n);
int VSync(int mode);
#ifdef __cplusplus
}
#endif
int MathSqrt(int x); /* a square root */
/* The game's (archive.h): a file of MR3.DAT read and unpacked, into buf or
 * a new allocation */
void *LoadFile(char *name, void *buf, int *size);

/* The engine's uninitialized globals, in the order of its .sbss
 * (0x800C9F48-0x800CA350, defined by chunk_00c: docs/data_map.md, ".bss") */
extern int gSndVoicesOn;       /* the voices keyed on (a bit each) */
extern int gSndSerial;         /* the next sound's serial number */
extern int gSndVoicesReserved; /* voices reserved (SndVoicesReset) */
extern int gSndKeyOff;         /* voices to key off (a bit each) */
extern s8 gSndKeyStatus[24];   /* each voice's last key status */
extern Voice gSndVoices[24];
extern int gSndVoicesPlaying; /* voices playing */
extern SoundSlot gSndSlots[30];

extern u8 *gSndVab;        /* the VAB header in memory */
extern int gSndVoiceCount; /* 24 minus the voices reserved */
extern int gSndKeyOn;      /* voices to key on (a bit each) */
extern s8 D_800C473C;      /* only cleared (with the keys) */
extern int gSndSpuState;   /* the SPU is set up */
extern int
    gSndOutput; /* SndSetOutput's mode: 0 mono, else stereo (its pan table) */
extern u8 *gSndPanVolume;  /* volume by pan (128) */
extern u8 gSndPanMono[];   /* volume by pan in mono (all 0x7F) */
extern u8 gSndPanStereo[]; /* and in stereo */
extern int
    gSndFixedVoice; /* the voice for notes that take a fixed one (0x800) */
extern int gSndNotesStarted; /* counts the notes started */
extern Dir *gSndBank;        /* the bank, freed at shutdown */
extern s8 gSndReverb; /* the playing emitter's reverb (its flag 0x100000): notes
                         with flag 4 */
extern s8 gSndReverbAll;     /* (0x80000) and with it, every note */
extern int D_800C4740;       /* only cleared */
extern int gSndNearDist;     /* distance where the volume starts to fall */
extern int gSndFarDist;      /* and where it reaches 0 */
extern u8 gSndDistVolume[];  /* volume by distance (128) */
extern int gSndMasterVolume; /* the master volume */
extern int gSndStereo;       /* 1: stereo */
extern int gSndStereoVolume; /* SndNotePlayStereo's volume (0x7F) */
extern int gSndBaseNearDist; /* gSndNearDist and gSndFarDist as SndInit set
                                them, put back */
extern int gSndBaseFarDist;  /* after an emitter's own (SndEmitter::Frame) */
extern int gSndPanFixed; /* the playing emitter has a pan of its own (not 0x40):
                            gSndPan */
extern int gSndPan;      /* replaces SndNotePlay3D's */
extern Dir *gSndDir;     /* the sound bank's directory */
extern SndNote *gSndNotes;  /* the bank's notes */
extern SndNote *D_800C4728; /* the same, never read */

/* A voice's bookkeeping. The loops over the voices only compile like the
 * original's through this form, (&gSndVoices[i])->field; with
 * gSndVoices[i].field GCC keeps one address and doesn't strength-reduce
 * them (SndVoicesUpdate). */
#define VOICE(i) (&gSndVoices[i])

/* |x| without a branch, as the sound engine computes it (not the game's
 * common.h one, which langimg/vector.h brings) */
#undef ABS
#define ABS(x) (((x) ^ ((x) >> 31)) - ((x) >> 31))

void SndSetCdVolume(int unused, s8 left, s8 right);
void SndWaitQuiet(void);
u16 SndNoteRate(SndNote *note);
void SndVoicesReset(int reserved);
int SndVoiceKeyOff(int voice);
int SndVoicesStatus(void);
int SndQuit(void);
int SndLoadBank(const char *name);
int SndFreeBank(void);
int SndVoicesStop(void);
void SndVoicesUpdate(void);
void SndVoicesCollect(int playing);
void SndSetReverb(int type, int depth);
int SndInit(int nearDist, int farDist, int reserved);
void SndFreeAll(void);
int SndDirCompare(const char *name, DirEntry *entry);
int SndDirFind(const char *name);
void SndSetGroupVolume(const char *name, int value);
int SndNoteFindVoice(SndNote *note, int level);
u32 SndNoteChainLength(int first);
int SndSlotsCollect(int a);
int SndStart(int id);
void strlwr(char *s);
void SndPlaceFrom(Vector3 *a, Vector3 *b, int angle, int *out);
u8 SndVolumeAt(int dist);
/* Starts a voice for a note; its number goes in sv->voice */
s8 SndNoteStartVoice(SlotVoice *sv, SndNote *note, int pitch, int left,
                     int right);
int SndNotePlayStereo(SndNote *note, int vol, int pitch, SlotVoice *sv);
int SndNotePlay3D(SndNote *note, int vol, int pitch, int *place, SlotVoice *sv);
int SndPlay3D(u32 handle, int vol, int pitch, Vector3 *from, Vector3 *at,
              int angle, int unkA, int flag);
int SndNotePlayPanned(SndNote *note, int vol, int pan, int c, SlotVoice *d);
int SndPlay(u32 handle, int vol, int pan, int pitch, int unkA);
int SndSlotsFree(void);
void SndSetOutput(int mode);
void SndSlotKeyOff(SoundSlot *slot);
int SndStop(u32 handle);
void SndSetFixedVoice(u32 handle);
int SndIsPlaying(u32 handle);
SoundSlot *SndSlotOf(u32 handle);

/* sndworld.cpp: the 3D sounds' emitters and listeners */
int stricmp(const char *a, const char *b); /* strcmp */

#endif
