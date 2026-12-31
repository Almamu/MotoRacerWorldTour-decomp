#ifndef LANGIMG_SOUND_H
#define LANGIMG_SOUND_H

#include "common.h"
#include "langimg/sndworld.h"
#include "langimg/strutil.h"
#include "langimg/vecmath.h"
#include "langimg/vector.h"
#include <libsnd.h>
#include <libspu.h>

/* The game's sound code (sndengine.cpp): the SPU's 24 voices (Voice), the 30
 * sound slots that hold them (SoundSlot), the bank (its directory, Dir, the
 * VAB and its notes, SndNote) and the notes played, panned or placed in 3D
 * (SndEngine); and its world (sndworld.cpp): the note map, the 64 emitters
 * (handles), the sounds played on them and the bank loaded, heard by the
 * listener (sndlistener.cpp; sndworld.h). The engine's globals are its
 * classes' static members. */

#define SND_VOICES 24     /* the SPU's voices */
#define SND_SLOTS 30      /* the sounds playing at once (SndEngine::s_slots) */
#define SND_SLOT_VOICES 6 /* a sound's voices */
#define SND_NOTE_END 0xFF /* SndNote::next: the sound's last note */
#define SND_SLOT_KEEP 0x1 /* SoundSlot::flags: kept when its voices stop */

/* A sound's handle: its slot in the low 5 bits, the sound in the next 10 and
 * the slot's serial number in the high 16 */
#define SND_SOUND_SLOT_MASK 0x1F
#define SND_SOUND_ID_SHIFT 5
#define SND_SOUND_ID_MASK 0x3FF
#define SND_SOUND_SERIAL_SHIFT 16

/* A VAB as the bank holds it: the header, 128 programs of 16 tones */
#define SND_VAB_PROGRAMS 128
#define SND_VAB_TONES 16
#define SND_VAB_VAGS 256 /* the samples' sizes after the tones */

/* Where the bank's samples go in SPU memory (after the reverb's area) */
#define SND_SPU_SAMPLES 0x1010

/* The SPU's sample rate: a voice's pitch 0x1000 plays a sample at it */
#define SND_SPU_RATE 44100

struct SndNote;

/* A voice a sound plays on */
struct SlotVoice {
  s8 voice; /* -1: none */
  u8 restarted;

  /* Starts a voice for a note; its number goes in voice */
  s8 Start(SndNote *note, int pitch, int left, int right);
};

/* One of the SND_VOICES voices' bookkeeping (SndEngine::s_voices); the class's
 * statics are the voices' */
struct Voice {
  enum {
    FLAG_LFO = 0x1,   /* its pitch LFO on */
    FLAG_FIXED = 0x2, /* the fixed voice (SndNote::FLAG_FIXED_VOICE) */
    FLAG_REVERB = 0x4 /* with reverb */
  };

  SndNote *note;    /* the note playing on it, 0 when free */
  int started;      /* when (s_started's count) */
  u16 priority;     /* the level it was started at */
  u16 flags;        /* FLAG_* */
  SlotVoice *owner; /* the sound's entry for it */

  /* A voice's bookkeeping. The loops over the voices only compile like the
   * original's through a pointer to the entry,
   * (&SndEngine::s_voices[i])->field; with SndEngine::s_voices[i].field GCC
   * keeps one address and doesn't strength-reduce them (UpdateAll). */
  static inline Voice *At(int i);
  static void Reset(int reserved);
  static int KeyOff(int voice);
  static int StopAll(void);
  static void UpdateAll(void);
  static int Status(void);
  static void Collect(int playing);

  /* In the engine's .data, in its order with SndEngine's (the voices' .sbss
   * globals are SndEngine's) */
  static int s_count;    /* SND_VOICES minus the voices reserved */
  static int s_keyOn;    /* voices to key on (a bit each) */
  static s8 s_keyUnused; /* only cleared (with the keys) */
  static int s_fixed;    /* the voice for SndNote::FLAG_FIXED_VOICE's notes */
  static int s_started;  /* counts the notes started */
};

#define SND_TONE_REVERB 0x4 /* VabTone::mode: with reverb */

/* A tone of a VAB as the engine reads it (32 bytes): libsnd's VagAtr, but
 * for the two bytes of its pbmin and pbmax, which the game's banks use for
 * one 16-bit word, the tone's sample rate (SndNote::Rate, the pitch's scale).
 */
struct VabTone {
  u8 prior;
  u8 mode; /* SND_TONE_REVERB */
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

/* The VAB's head in memory (Dir::vab): its header, its programs, then
 * each program's tones (header.ps programs'), then the samples' sizes
 * (SND_VAB_VAGS u16s), which SndEngine::LoadBank turns into their places in
 * SPU memory and points header.reserved1 at. */
struct VabHead {
  VabHdr header;
  ProgAtr programs[SND_VAB_PROGRAMS];
  VabTone tones[1][SND_VAB_TONES]; /* header.ps of them */
};

/* A playing sound (SndEngine::s_slots, 30 of them, 20 bytes each). A handle
 * is the slot number in its low 5 bits, the sound in the next 10 and a
 * serial number in the high 16. */
struct SoundSlot {
  short sound;      /* the sound; -1: free */
  u16 serial;       /* the serial number */
  short voiceCount; /* voices */
  u16 flags;        /* SND_SLOT_KEEP */
  SlotVoice voices[SND_SLOT_VOICES];

  /* Clears bits of its flags; through an inline the original's ~bits stays
   * in a register (decomp-permuter's idea for FreeAll). */
  void ClearFlags(int bits) { flags &= ~bits; }

  /* Freed: no voices, no sound, not kept (SndEngine::FreeAll, FreeAll,
   * Collect). */
  void Free() {
    voiceCount = 0;
    sound = -1;
    ClearFlags(SND_SLOT_KEEP);
  }

  void KeyOff();
  static SoundSlot *Of(u32 handle);
  static int FreeAll(void);
  static int Collect(int unused);
};

/* The sound bank's directory (Dir::s_dir) */
struct DirEntry {
  char name[0x20];
  int value;
};

/* A VAB program's name (Dir::names, one for each program): its group
 * (Dir::SetGroupVolume) */
struct DirName {
  int name; /* 4 letters, upper case */
  u8 unused4[0x1C];
};

/* A note of the bank (44 bytes, SndEngine::s_notes): a tone of the VAB, and
 * the next note of its sound */
struct SndNote {
  u8 prog; /* its VAB program */
  u8 unused1;
  u8 tone; /* and the tone in it */
  u8 next; /* the sound's next note, in notes from this one; 0xFF ends it */
  enum {
    FLAG_KEY_OFF_WITH_PREVIOUS = 0x0001, /* keyed off with the one before */
    FLAG_REVERB = 0x0004,                /* with reverb (SndEngine::s_reverb) */
    FLAG_LOOP = 0x0010,                  /* looped */
    FLAG_STEREO = 0x0100,                /* on two voices */
    FLAG_NOT_PANNED = 0x0200,            /* not panned (in 3D) */
    FLAG_LFO = 0x0400,                   /* with the pitch LFO */
    FLAG_FIXED_VOICE = 0x0800 /* on the fixed voice (Voice::s_fixed) */
  };
  u16 flags;  /* FLAG_* */
  u16 loop;   /* where the loop starts, in 16-byte blocks */
  u16 length; /* ChainLength: its length, by its tone's rate */
  short
      start; /* where it starts, in 16-byte blocks; -1 at the sample's start */
  char name[0x20];

  u16 Rate();
  int FindVoice(int level);
  int PlayStereo(int volume, int pitch, SlotVoice *voices);
  int Play3D(int volume, int pitch, int *place, SlotVoice *voices);
  int PlayPanned(int volume, int pan, int pitch, SlotVoice *voices);
  static u32 ChainLength(int first);
};

/* The bank file starts with it; its pointers are offsets in the file
 * until SndEngine::LoadBank relocates them. */
struct Dir {
  u8 flags;  /* 0x80: (SndEngine::s_spuState 4, else 2) */
  u32 count; /* entries */
  int nNames;
  SndNote *notes; /* SndEngine::s_notes */
  DirEntry *entries;
  DirName *names;
  VabHead *vab; /* the VAB's head */
  u8 *samples;  /* the VAB's samples, freed once in SPU memory */

  static int Compare(const char *name, DirEntry *entry);
  static int Find(const char *name);
  static void SetGroupVolume(const char *name, int value);

  static Dir *s_dir; /* the sound bank's directory */
};

/* The engine: the SPU set up, the bank loaded, the sounds played */
class SndEngine {
public:
  enum { OUTPUT_MONO, OUTPUT_STEREO }; /* SetOutput's modes */

  /* |x| without a branch, as the sound engine computes it (not the game's
   * common.h ABS, which langimg/vector.h brings) */
  static int Abs(int x) { return (x ^ (x >> 31)) - (x >> 31); }

  static void SetCdVolume(int unused, s8 left, s8 right);
  static void WaitQuiet(void);
  static int Init(int nearDist, int farDist, int reserved);
  static void FreeAll(void);
  static void SetReverb(int type, int depth);
  static int Quit(void);
  static int LoadBank(const char *name);
  static int FreeBank(void);
  static void SetOutput(int mode);
  static void PlaceFrom(Vector3 *from, Vector3 *at, int angle, int *place);
  static u8 VolumeAt(int dist);
  static int Play3D(u32 handle, int volume, int pitch, Vector3 *from,
                    Vector3 *at, int angle, int start, int noteFlags);
  static int Play(u32 handle, int volume, int pan, int pitch, int start);
  static int Stop(u32 handle);
  static void SetFixedVoice(u32 handle);
  static int IsPlaying(u32 handle);
  static int Start(int sound);

  /* The engine's .sbss (0x800C9F48-0x800CA350, defined by sndengine.cpp:
   * docs/data_map.md, ".bss"): the voices' and the slots'. cc1 writes
   * uninitialized static members in the reverse of their declarations' order,
   * so they are declared from the last; and they are the engine's, not Voice's
   * and SoundSlot's, as their order mixes the two (and inside its own class a
   * Voice or SoundSlot array has no size yet, so isn't small data for -G). */
  static SoundSlot s_slots[SND_SLOTS];
  static int s_voicesPlaying; /* voices playing */
  static Voice s_voices[SND_VOICES];
  static s8 s_keyStatus[SND_VOICES]; /* each voice's last key status */
  static int s_keyOff;               /* voices to key off (a bit each) */
  static int s_voicesReserved;       /* voices reserved (Voice::Reset) */
  static int s_slotSerial;           /* the next sound's serial number */
  static int s_voicesOn;             /* the voices keyed on (a bit each) */

  /* The engine's .data (0x800C46F0, where $gp points), in its order with
   * Voice's */
  static Dir *s_bank;        /* the bank, freed at shutdown */
  static u8 *s_panVolume;    /* volume by pan (128) */
  static int s_output;       /* SetOutput's mode: 0 mono, else stereo */
  static int s_spuState;     /* the SPU is set up */
  static int s_stereo;       /* 1: stereo */
  static int s_stereoVolume; /* SndNote::PlayStereo's volume (0x7F) */
  static int s_masterVolume; /* the master volume */
  static int s_nearDist;     /* distance where the volume starts to fall */
  static int s_farDist;      /* and where it reaches 0 */
  /* s_nearDist and s_farDist as Init set them, put back after an emitter's
   * own (SndEmitter::Frame) */
  static int s_baseNearDist;
  static int s_baseFarDist;
  /* the playing emitter has a pan of its own (not SND_PAN_MIDDLE): s_pan */
  static int s_panFixed;
  static int s_pan;            /* replaces SndNote::Play3D's */
  static SndNote *s_notesCopy; /* s_notes, never read */
  static int s_unused;         /* nothing reads or writes it */
  static VabHead *s_vab;       /* the VAB's head in memory */
  /* the playing emitter's reverb (SndEmitter::FLAG_REVERB): notes with
   * SndNote::FLAG_REVERB */
  static s8 s_reverb;
  static s8 s_reverbAll;       /* (FLAG_REVERB_ALL) and with it, every note */
  static int s_reverbUnused;   /* only cleared, with s_reverb and s_reverbAll */
  static SndNote *s_notes;     /* the bank's notes */
  static u8 s_panMono[0x80];   /* volume by pan in mono (all 0x7F) */
  static u8 s_panStereo[0x80]; /* and in stereo */
  static u8 s_distVolume[0x80]; /* volume by distance */
};

inline Voice *Voice::At(int i) { return &SndEngine::s_voices[i]; }

#endif
