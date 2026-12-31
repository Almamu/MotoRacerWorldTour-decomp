#ifndef LANGIMG_SNDWORLD_H
#define LANGIMG_SNDWORLD_H

#include "common.h"
#include "langimg/vector.h"

/* The sound engine's world (sndworld.cpp, sndlistener.cpp): the note map,
 * the 64 emitters (handles), the sounds played on them and the bank loaded,
 * heard by the listeners. The game's gSndWorld is one (sfx.h); this is what
 * the game includes of the engine (sound.h has the rest). Some fields keep
 * placeholders. */

/* Where sounds are heard from (SndListener::Place) */
struct SndListener {
  u8 unk0[8];
  Vector3 pos;
  Vector3 dir;
  Vector3 unk20; /* the facing direction */
  Vector3 unk2C;
  int angle; /* of unk20, 0x1000 a turn, 0 along z */

  SndListener() {}
  void Init(); /* empty in the shipped game */
  void Place(Vector3 *pos, Vector3 *dir, Vector3 *front, Vector3 *up);
  void Frame(); /* empty too */
};

struct SndParams;

/* Something that makes sounds in the world (SndEmitter::FacingVolume,
 * SndEmitter::Place) */
struct SndEmitter {
  int unk0;
  int unk4; /* serial number (a handle's high bits) */
  int unk8;
  short unkC; /* (a handle's bits 6-13) */
  short unkE;
  int flags; /* 1: in use; 0x400: follows unk3C/unk40; 0x200: moves (unk44 its
                last place) */
  short unk14;
  short unk16;
  short unk18;
  short unk1A;
  short unk1C; /* scales unk14 when flags & 0x4000 (1.0 = 0x1000) */
  short unk1E;
  SndEmitter *link; /* its pair (SndWorld::PlayPaired) */
  int unk24;
  int unk28;  /* where its loop starts (SndWorld::SetLoop; a restart takes the
                 note's) */
  int volume; /* by where the listener faces */
  SndListener *listener;
  int unk34;
  int unk38;
  Vector3 *unk3C; /* where it is */
  Vector3 *unk40; /* its direction */
  Vector3 unk44;
  Vector3 unk50;
  Vector3 unk5C;

  SndEmitter() {}
  /* Its frame: (re)starts its sound, places it; 1 once it's done */
  int Frame(int dt);
  void SetVolume(int v);
  void SetParams(SndParams *p);
  /* Its volume by where the listener faces and where it points (0x1000
   * straight on), left in $v0: no return statement (sndlistener.cpp) */
  int FacingVolume(Vector3 *pos, Vector3 *dir);
  /* Where it is and which way its sound goes */
  void Place(Vector3 *pos, Vector3 *dir, int dt);
  /* Bits of its flags cleared (sndworld.cpp's inline) */
  inline void ClearFlags(int bits);
};

/* A note name to put in the note map (SndWorld::notes) */
struct NoteDef {
  const char *name;
  short index;
  short unk6; /* 1 for the race's "finish" (Sfx::s_raceNames), else 0 */
};

/* What SndEmitter::SetParams sets on an emitter, each field when its bit is
 * in mask */
struct SndParams {
  short mask;
  short volume; /* 1 */
  u16 unk4;     /* 2 */
  u8 unk6[2];
  int unk8;  /* 4 */
  int pitch; /* 8 */
  u8 unk10[4];
  int unk14; /* 0x80, with unk18 */
  int unk18;
  Vector3 unk1C; /* 0x20 */
  Vector3 unk28; /* 0x40 */
};

/* The 3D sounds: emitters and listeners (SndWorld::Init) */
struct SndWorld {
  u8 unk0;
  s8 on; /* the SPU is set up (InitSpu) */
  u8 unk2;
  s8 unk3; /* emitters changed now get flag 0x100000 */
  u8 unk4[2];
  short notes[256]; /* note numbers by index; -1: none (ClearNotes) */
  int nListeners;   /* listeners in use */
  SndEmitter emitters[64];
  SndListener listeners[2];
  short unk1C84;
  short nFree;
  s8 free[64]; /* the free emitters, a stack */
  int unk1CC8; /* the next emitter's serial number */
  /* What SetupEmitter gives new emitters */
  int unk1CCC;
  SndListener *listener; /* the one in use */
  Vector3 *earPos;       /* where sounds are heard from */
  Vector3 *earDir;       /* and the direction faced */
  Vector3 unk1CDC;
  Vector3 unk1CE8;
  short emitterPan;   /* their pan (unk16; 64: the middle) */
  short emitterScale; /* their unk1C */
  int emitterFlags;   /* flags added to every SetupEmitter */
  union {
    short unk1CFC;   /* an emitter's unk1E (SetupEmitter) */
    int unk1CFCWord; /* the same, as the game sets it (a word) */
  };

  SndWorld() { Init(); }
  ~SndWorld() { Quit(); }
  void Init();    /* its constructor's body */
  void PreInit(); /* empty in the shipped game: Init calls it first */
  /* Sounds heard from p, facing nowhere (scenesound.cpp's inline) */
  inline void ListenFrom(Vector3 *p);
  void ClearNotes();
  int AddNotes(int n, NoteDef *defs); /* how many were found */
  int FindNote(const char *name);
  int TakeEmitter();
  void GiveEmitter(int i);
  /* An emitter marked as changed (sndworld.cpp's inline) */
  inline void Changed(SndEmitter *e, int bits);
  SndEmitter *Emitter(u32 handle);
  short NoteNumber(const char *name);
  int AddNote(NoteDef *def);
  const char *NoteName(int i);
  u16 NoteLoop(int i);
  void Frame(int dt); /* each frame */
  void SetPlace(Vector3 *a, Vector3 *b);
  int IsPlaying(u32 handle);
  int FreeAll();
  void Wait();
  void InitSpu();
  int LoadBank(const char *name); /* a bank loaded */
  void FreeBank();                /* and freed */
  void Quit();
  void Stop(u32 handle); /* a sound stopped */
  void SetVolumePitch(u32 handle, int vol, int x);
  void SetVolume(u32 handle, int vol);
  void SetPitch(u32 handle, int x);
  void SetLoop(u32 handle, int x);
  void SetParams(u32 handle, SndParams *p);
  u32 PlayPaired(int a, int b, u32 other);
  u32 Play(int id, int flags); /* a sound's handle */
  u32 NewEmitter(int i);
  void SetupNote(int id, int flags);
  void SetupEmitter(SndEmitter *e, int flags);
  void Restart(u32 handle); /* started */
  u32 NoteLength(int i);
};

#endif
