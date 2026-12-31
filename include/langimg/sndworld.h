#ifndef LANGIMG_SNDWORLD_H
#define LANGIMG_SNDWORLD_H

#include "common.h"
#include "langimg/vector.h"

/* The sound engine's world (sndworld.cpp, sndlistener.cpp): the note map,
 * the 64 emitters (handles), the sounds played on them and the bank loaded,
 * heard by the listeners. The game's gSndWorld is one (sfx.h); this is what
 * the game includes of the engine (sound.h has the rest). */

#define SND_EMITTERS 64     /* the emitters (SndWorld::emitters) */
#define SND_LISTENERS 2     /* the listeners, one for each player */
#define SND_MAP_NOTES 256   /* the note map's places (SndWorld::notes) */
#define SND_VOLUME_MAX 0x7F /* a sound's full volume */
#define SND_PAN_MIDDLE 0x40 /* a pan's middle (0 left, 0x7F right) */

/* An emitter's handle: its index in the low 6 bits, its note's place in the
 * map in the next 8 and its serial number in the high 18 */
#define SND_HANDLE_INDEX_MASK 0x3F
#define SND_HANDLE_MAP_SHIFT 6
#define SND_HANDLE_SERIAL_SHIFT 14
#define SND_SERIAL_MASK 0x3FFFF

/* Where sounds are heard from (SndListener::Place) */
struct SndListener {
  u8 unused0[8]; /* nothing reads or writes it */
  Vector3 pos;
  Vector3 dir;   /* its velocity */
  Vector3 front; /* the facing direction */
  Vector3 up;
  int angle; /* of front on the ground, 0x1000 a turn, 0 along z */

  SndListener() {}
  void Init(); /* empty in the shipped game */
  void Place(Vector3 *pos, Vector3 *dir, Vector3 *front, Vector3 *up);
  void Frame(); /* empty too */
};

struct SndParams;

/* Something that makes sounds in the world (SndEmitter::FacingVolume,
 * SndEmitter::Place) */
struct SndEmitter {
  enum {
    FLAG_USED = 0x1,             /* taken (SndWorld::TakeEmitter) */
    FLAG_PLAYING = 0x2,          /* its sound is playing */
    FLAG_STARTED = 0x4,          /* its sound has started */
    FLAG_3D = 0x8,               /* placed in the world, heard by listener */
    FLAG_START = 0x40,           /* to (re)start (SndWorld::Restart) */
    FLAG_STOP = 0x80,            /* to stop (SndWorld::Stop) */
    FLAG_CHANGED = 0x100,        /* to update (SndWorld::Changed) */
    FLAG_MOVING = 0x200,         /* at posRef, moving from lastPos */
    FLAG_ATTACHED = 0x400,       /* at posRef, facing dirRef */
    FLAG_TRACKED = 0x800,        /* updated every frame, lastPos kept */
    FLAG_WAIT = 0x1000,          /* not played this frame (taken as playing) */
    FLAG_STOPPED = 0x2000,       /* stopped by FLAG_STOP */
    FLAG_SCALED = 0x4000,        /* its volumes scaled by volumeScale */
    FLAG_OWN_DISTANCES = 0x8000, /* nearDist and farDist its own */
    FLAG_LFO = 0x10000,          /* its note with the pitch LFO; first */
    FLAG_FIXED_VOICE = 0x20000,  /* its note on the fixed voice (link's) */
    FLAG_REVERB_ALL = 0x80000,   /* SndEngine::s_reverbAll while it plays */
    FLAG_REVERB = 0x100000,      /* SndEngine::s_reverb while it plays */
    FLAG_NOT_PANNED = 0x200000,  /* its note not panned (in 3D) */
    FLAG_LOOP = 0x400000         /* its note loops: restarted when it ends */
  };

  int sound;      /* the engine's handle (SndEngine::Start), -1: none */
  int serial;     /* serial number (a handle's high bits) */
  u8 unused8[4];  /* nothing reads or writes it */
  short mapIndex; /* its note's place in the map (a handle's bits 6-13) */
  short note;     /* and its number in the bank */
  /* FLAG_*; 0x40000 is cleared every frame (SndWorld::Frame) but nothing
   * sets or reads it */
  int flags;
  short targetVolume; /* the volume it eases to */
  short pan;          /* 64: the middle */
  u8 unused18[2];     /* nothing reads or writes it */
  short volume;
  short volumeScale; /* scales the volumes when FLAG_SCALED (1.0 = 0x1000) */
  short group;       /* the group it's in (SndWorld::SetupGroup), -1: none */
  SndEmitter *link;  /* its pair (SndWorld::PlayPaired) */
  int pitch;         /* 0x1000: the note's own */
  int loopStart;    /* where its loop starts (SndWorld::SetLoop; a restart takes
                       the note's), -1 once played */
  int facingVolume; /* by where the listener faces */
  SndListener *listener;
  int nearDist;    /* FLAG_OWN_DISTANCES: where the volume starts to fall */
  int farDist;     /* and where it reaches 0 */
  Vector3 *posRef; /* where it is (FLAG_ATTACHED, FLAG_MOVING) */
  Vector3 *dirRef; /* its direction (FLAG_ATTACHED) */
  Vector3 lastPos; /* its place a frame ago (FLAG_TRACKED) */
  Vector3 pos;     /* its own place, without FLAG_ATTACHED or FLAG_MOVING */
  Vector3 dir;     /* and direction */

  SndEmitter() {}
  /* Its frame: (re)starts its sound, places it; 1 once it's done */
  int Frame(int dt);
  void SetVolume(int volume);
  void SetParams(SndParams *params);
  /* Its volume by where the listener faces and where it points (0x1000
   * straight on), left in $v0: no return statement (sndlistener.cpp) */
  int FacingVolume(Vector3 *at, Vector3 *heading);
  /* Where it is and which way its sound goes */
  void Place(Vector3 *outPos, Vector3 *outDir, int dt);
  /* Bits of its flags cleared (sndworld.cpp's inline) */
  inline void ClearFlags(int bits);
};

/* A note name to put in the note map (SndWorld::notes) */
struct NoteDef {
  const char *name;
  short index;
  short unk6; /* 1 for the race's "finish" (Sfx::s_raceNames), else 0; never
                 read */
};

/* What SndEmitter::SetParams sets on an emitter, each field when its bit is
 * in mask */
struct SndParams {
  enum {
    SET_VOLUME = 0x1,
    SET_PAN = 0x2,
    SET_LOOP_START = 0x4,
    SET_PITCH = 0x8,
    SET_POS = 0x20,
    SET_DIR = 0x40,
    SET_DISTANCES = 0x80 /* nearDist and farDist */
  };

  short mask; /* SET_* */
  short volume;
  u16 pan;
  int loopStart;
  int pitch;
  u8 unused10[4]; /* nothing reads it */
  int nearDist;
  int farDist;
  Vector3 pos;
  Vector3 dir;
};

/* The 3D sounds: emitters and listeners (SndWorld::Init) */
struct SndWorld {
  /* What SetupEmitter (Play's setup, emitterFlags) gives an emitter */
  enum {
    SETUP_DEFAULTS = 0x1,      /* volume 0x7F, its note's pitch, the middle */
    SETUP_PAN = 0x2,           /* emitterPan */
    SETUP_LISTENER = 0x4,      /* heard by the listener in use, in 3D */
    SETUP_PLACE = 0x8,         /* at placePos, facing placeDir (SetPlace) */
    SETUP_AT_EAR = 0x10,       /* at earPos, moving, from the next frame */
    SETUP_ON_EAR = 0x20,       /* at earPos, facing earDir */
    SETUP_TRACKED = 0x40,      /* SndEmitter::FLAG_TRACKED */
    SETUP_SCALED = 0x80,       /* emitterScale */
    SETUP_LFO = 0x100,         /* SndEmitter::FLAG_LFO, no pair */
    SETUP_FIXED_VOICE = 0x200, /* SndEmitter::FLAG_FIXED_VOICE, no pair */
    SETUP_REVERB_ALL = 0x400,  /* SndEmitter::FLAG_REVERB_ALL */
    SETUP_NOT_PANNED = 0x800,  /* SndEmitter::FLAG_NOT_PANNED */
    SETUP_NEW = 0x1000,        /* no sound yet (Play) */
    SETUP_GROUP = 0x2000       /* in group, else in none */
  };

  u8 unused0; /* nothing reads or writes it */
  s8 on;      /* the SPU is set up (InitSpu) */
  u8 unused2; /* only cleared (Init) */
  s8 reverb;  /* emitters changed now get SndEmitter::FLAG_REVERB */
  u8 unused4[2];
  short notes[SND_MAP_NOTES]; /* note numbers by place; -1: none */
  int nListeners;             /* listeners in use */
  SndEmitter emitters[SND_EMITTERS];
  SndListener listeners[SND_LISTENERS];
  short inUse; /* emitters taken */
  short nFree;
  s8 free[SND_EMITTERS]; /* the free emitters, a stack */
  int serial;            /* the next emitter's serial number */
  u8 unused1CCC[4];      /* nothing reads or writes it */
  /* What SetupEmitter gives new emitters */
  SndListener *listener; /* the one in use */
  Vector3 *earPos;       /* where sounds are heard from */
  Vector3 *earDir;       /* and the direction faced */
  Vector3 placePos;
  Vector3 placeDir;
  short emitterPan;   /* their pan (64: the middle) */
  short emitterScale; /* their volumeScale */
  int emitterFlags;   /* SETUP_* added to every SetupEmitter */
  union {
    short group;   /* an emitter's group (SetupEmitter) */
    int groupWord; /* the same, as the game sets it (a word) */
  };

  SndWorld() { Init(); }
  ~SndWorld() { Quit(); }
  void Init();    /* its constructor's body */
  void PreInit(); /* empty in the shipped game: Init calls it first */
  /* Sounds heard from p, facing nowhere (scenesound.cpp's inline) */
  inline void ListenFrom(Vector3 *p);
  void ClearNotes();
  int AddNotes(int count, NoteDef *defs); /* how many were found */
  int FindNote(const char *name);
  int TakeEmitter();
  void GiveEmitter(int i);
  /* An emitter marked as changed (sndworld.cpp's inline) */
  inline void Changed(SndEmitter *e, int bits);
  SndEmitter *Emitter(u32 handle);
  short NoteNumber(const char *name);
  int AddNote(NoteDef *def);
  const char *NoteName(int place);
  u16 NoteLoop(int place);
  void Frame(int dt); /* each frame */
  void SetPlace(Vector3 *pos, Vector3 *dir);
  int IsPlaying(u32 handle);
  int FreeAll();
  void Wait();
  void InitSpu();
  int LoadBank(const char *name); /* a bank loaded */
  void FreeBank();                /* and freed */
  void Quit();
  void Stop(u32 handle); /* a sound stopped */
  void SetVolumePitch(u32 handle, int volume, int pitch);
  void SetVolume(u32 handle, int volume);
  void SetPitch(u32 handle, int pitch);
  void SetLoop(u32 handle, int loopStart);
  void SetParams(u32 handle, SndParams *params);
  u32 PlayPaired(int place, int setup, u32 other);
  u32 Play(int place, int setup); /* a sound's handle */
  u32 NewEmitter(int place);
  void SetupGroup(int group, int setup);
  void SetupEmitter(SndEmitter *e, int setup);
  void Restart(u32 handle); /* started */
  u32 NoteLength(int place);

  static char s_nullHandleMessage[]; /* nothing reads it */
};

#endif
