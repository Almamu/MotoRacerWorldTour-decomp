#ifndef LANGIMG_SOUND_H
#define LANGIMG_SOUND_H

#include "common.h"
#include "langimg/sndworld.h"
#include "langimg/vector.h"
#include <libspu.h>

/* The game's sound code (sndengine.cpp): the SPU's 24 voices, the 30 sound
 * slots that hold them, the bank (its directory, the VAB and its notes,
 * SndNote) and the notes played, panned or placed in 3D; and its world
 * (sndworld.cpp): the note map, the 64 emitters (handles), the sounds played
 * on them and the bank loaded, heard by the listener (sndlistener.cpp).
 * The engine's functions (Snd...) are plain functions; the world's,
 * its emitters' and listeners' are their methods (sndworld.h). Some keep
 * placeholders. */

#define SND_VOICES 24     /* the SPU's voices */
#define SND_SLOTS 30      /* the sounds playing at once (gSndSlots) */
#define SND_SLOT_VOICES 6 /* a sound's voices */
#define SND_NOTE_END 0xFF /* SndNote::next: the sound's last note */
#define SND_SLOT_KEEP 0x1 /* SoundSlot::flags: kept when its voices stop */

struct SndNote;

/* A voice a sound plays on */
struct SlotVoice {
  s8 voice; /* -1: none */
  u8 restarted;
};

/* One of the SND_VOICES voices' bookkeeping (gSndVoices) */
struct Voice {
  enum {
    FLAG_LFO = 0x1,  /* its pitch LFO on */
    FLAG_FIXED = 0x2 /* the fixed voice (SndNote::FLAG_FIXED_VOICE) */
  };

  SndNote *note;    /* the note playing on it, 0 when free */
  int started;      /* when (gSndNotesStarted's count) */
  u16 priority;     /* the level it was started at */
  u16 flags;        /* FLAG_* */
  SlotVoice *owner; /* the sound's entry for it */
};

/* A tone of a VAB as the engine reads it (32 bytes): libsnd's VagAtr, but
 * for the two bytes of its pbmin and pbmax, which the game's banks use for
 * one 16-bit word, the tone's sample rate (SndNoteRate, the pitch's scale). The
 * tones follow the VAB's header and its 128 programs, 16 to a program */
struct VabTone {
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
  u16 rate; /* the sample rate (VagAtr's pbmin and pbmax) */
  u8 reserved1[2];
  u16 adsr1;
  u16 adsr2;
  short prog;
  short vag;
  short reserved[4];
};

/* A playing sound (gSndSlots, 30 of them, 20 bytes each). A handle is
 * the slot number in its low 5 bits, the sound in the next 10 and a
 * serial number in the high 16. */
struct SoundSlot {
  short sound;      /* the sound; -1: free */
  u16 serial;       /* the serial number */
  short voiceCount; /* voices */
  u16 flags;        /* SND_SLOT_KEEP */
  SlotVoice voices[SND_SLOT_VOICES];

  /* Clears bits of its flags; through an inline the original's ~bits stays
   * in a register (decomp-permuter's idea for SndSlotsFree). */
  void ClearFlags(int bits) { flags &= ~bits; }

  /* Freed: no voices, no sound, not kept (SndFreeAll, SndSlotsFree,
   * SndSlotsCollect). */
  void Free() {
    voiceCount = 0;
    sound = -1;
    ClearFlags(SND_SLOT_KEEP);
  }
};

/* The sound bank's directory (gSndDir) */
struct DirEntry {
  char name[0x20];
  int value;
};

struct DirName {
  int name; /* 4 letters, upper case */
  u8 unk4[0x1C];
};

struct DirRecord {
  u8 unk0;
  s8 unk1;
  u8 unk2[0xE];
};

/* A note of the bank (44 bytes, gSndNotes): a tone of the VAB, and the
 * next note of its sound */
struct SndNote {
  u8 prog; /* its VAB program */
  u8 unk1;
  u8 tone; /* and the tone in it */
  u8 next; /* the sound's next note, in notes from this one; 0xFF ends it */
  enum {
    FLAG_KEY_OFF_WITH_PREVIOUS = 0x0001, /* keyed off with the one before */
    FLAG_REVERB = 0x0004,                /* with reverb (gSndReverb) */
    FLAG_LOOP = 0x0010,                  /* looped */
    FLAG_STEREO = 0x0100,                /* on two voices */
    FLAG_NOT_PANNED = 0x0200,            /* not panned (in 3D) */
    FLAG_LFO = 0x0400,                   /* with the pitch LFO */
    FLAG_FIXED_VOICE = 0x0800 /* on the fixed voice (gSndFixedVoice) */
  };
  u16 flags;  /* FLAG_* */
  u16 loop;   /* where the loop starts, in 16-byte blocks */
  u16 length; /* SndNoteChainLength: its length, by its tone's rate */
  short
      start; /* where it starts, in 16-byte blocks; -1 at the sample's start */
  char name[0x20];
};

/* The bank file starts with it; its pointers are offsets in the file
 * until SndLoadBank relocates them. */
struct Dir {
  u8 flags; /* 0x80: (gSndSpuState 4, else 2) */
  u8 unk1[3];
  u32 count; /* entries */
  int nNames;
  SndNote *notes; /* gSndNotes */
  DirEntry *entries;
  DirName *names;
  u8 *records; /* a VAB header, then a DirRecord per name */
  u8 *samples; /* the VAB's samples, freed once in SPU memory */
};

int MathSqrt(int x); /* a square root */

/* The engine's uninitialized globals, in the order of its .sbss
 * (0x800C9F48-0x800CA350, defined by chunk_00c: docs/data_map.md, ".bss") */
extern int gSndVoicesOn;             /* the voices keyed on (a bit each) */
extern int gSndSerial;               /* the next sound's serial number */
extern int gSndVoicesReserved;       /* voices reserved (SndVoicesReset) */
extern int gSndKeyOff;               /* voices to key off (a bit each) */
extern s8 gSndKeyStatus[SND_VOICES]; /* each voice's last key status */
extern Voice gSndVoices[SND_VOICES];
extern int gSndVoicesPlaying; /* voices playing */
extern SoundSlot gSndSlots[SND_SLOTS];

extern u8 *gSndVab;        /* the VAB header in memory */
extern int gSndVoiceCount; /* 24 minus the voices reserved */
extern int gSndKeyOn;      /* voices to key on (a bit each) */
extern s8 D_800C473C;      /* only cleared (with the keys) */
extern int gSndSpuState;   /* the SPU is set up */
extern int
    gSndOutput; /* SndSetOutput's mode: 0 mono, else stereo (its pan table) */
extern u8 *gSndPanVolume;      /* volume by pan (128) */
extern u8 gSndPanMono[0x80];   /* volume by pan in mono (all 0x7F) */
extern u8 gSndPanStereo[0x80]; /* and in stereo */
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
 * original's through a pointer to the entry, (&gSndVoices[i])->field; with
 * gSndVoices[i].field GCC keeps one address and doesn't strength-reduce
 * them (SndVoicesUpdate). */
inline Voice *SndVoice(int i) { return &gSndVoices[i]; }

/* |x| without a branch, as the sound engine computes it (not the game's
 * common.h ABS, which langimg/vector.h brings) */
inline int SndAbs(int x) { return (x ^ (x >> 31)) - (x >> 31); }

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
              int angle, int start, int flag);
int SndNotePlayPanned(SndNote *note, int vol, int pan, int c, SlotVoice *d);
int SndPlay(u32 handle, int vol, int pan, int pitch, int start);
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
