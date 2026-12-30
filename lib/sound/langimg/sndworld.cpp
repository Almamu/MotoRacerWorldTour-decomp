#include "common.h"
#include "sound.h"
#include <libetc.h>

/* Four colours that start the data of several files (a header's static table,
 * unused; docs/decomp.md, "Data"): this file's .data starts with them
 * (0x800C48D0) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};

/* An emitter's frame: (re)starts its sound, places it, and returns 1
 * once it's done. The note's address for clearing its 0xC00 flags is an
 * integer sum, the index first: as a pointer sum the base comes first
 * and the result takes the base's register. */
int SndEmitter::Frame(int dt) {
  int done = 0;
  u32 flags = this->flags;
  int unkA = unk28;

  if ((flags & 0x1040) == 0x40) {
    unk0 = SndStart(unkE);
  }
  if ((flags & 0x400004) == 0x400004) {
    u32 h = unk0;

    if (!(flags & 2)) {
      if (!SndSlotOf(h)) {
        h = (u32)-1;
      }
      if (h == (u32)-1) {
        h = SndStart(unkE);
        if (h == (u32)-1) {
          goto store;
        }
      }
      flags |= 0x100;
      unkA = gSndNotes[unkE].loop;
    store:
      unk0 = h;
    }
  }
  if (!(flags & 0x40) && (flags & 0x104) != 0x104) {
    goto tail;
  }
  if (flags & 0x10000) {
    gSndNotes[unkE].flags |= 0x400;
  }
  if (flags & 0x20000) {
    gSndNotes[unkE].flags |= 0x800;
    SndSetFixedVoice(link->unk0);
  }
  gSndReverbAll = (flags >> 19) & 1;
  gSndReverb = (flags >> 20) & 1;
  if (flags & 8) {
    if (!(flags & 0x1000)) {
      Vector3 pos;
      Vector3 dir;
      int pitch = unk24;
      int flag;
      int pan;

      Place(&pos, &dir, dt);
      flag = 0;
      pitch = FacingVolume(&pos, &dir) * pitch >> 12;
      pan = unk16;
      gSndPanFixed = pan != 0x40;
      gSndPan = pan;
      if (flags & 0x8000) {
        int near = unk34;
        int far = unk38;

        gSndNearDist = near;
        gSndFarDist = far;
      }
      if (flags & 0x200000) {
        flag = 0x200;
      }
      SndPlay3D(unk0, unk1A, pitch, &listener->pos, &pos, listener->angle, unkA,
                flag);
      flags &= ~0x40;
      gSndNearDist = gSndBaseNearDist;
      gSndFarDist = gSndBaseFarDist;
      unk28 = -1;
      if (!(flags & 0x800)) {
        flags &= ~0x100;
      }
    }
    if (flags & 0x800) {
      unk44.Set(*unk3C);
    }
  } else {
    SndPlay(unk0, unk1A, unk16, unk24, unkA);
    flags &= ~0x140;
    unk28 = -1;
  }
  flags |= 4;
  if (flags & 0x30000) {
    // The note's flags by its offset added to the base (index first, as the
    // original adds them)
    u16 *nf = (u16 *)(unkE * sizeof(SndNote) + (int)gSndNotes + 4);
    u16 f = *nf;

    gSndFixedVoice = -1;
    *nf = f & ~0xC00;
  }
  unk1A += (unk14 - unk1A) / 2;
tail:
  if (SndIsPlaying(unk0) || (flags & 0x1000)) {
    flags |= 2;
  } else {
    flags &= ~2;
  }
  if (flags & 0x80) {
    flags |= 0x2000;
    SndStop(unk0);
    flags &= ~0x400080;
  }
  if (!(flags & 0x400002)) {
    flags &= ~0x2184;
    unk0 = -1;
    done = 1;
  }
  flags &= ~0x1000;
  this->flags = flags;
  return done;
}

void SndEmitter::SetVolume(int v) {
  if (flags & 0x4000) {
    v = v * unk1C >> 12;
  }
  unk14 = v;
  unk1A = v;
}

void SndEmitter::SetParams(SndParams *p) {
  int mask = p->mask;
  int flags = this->flags;

  if (mask & 1) {
    SetVolume(p->volume);
  }
  if (mask & 2) {
    unk16 = p->unk4;
  }
  if (mask & 8) {
    unk24 = p->pitch;
  }
  if (mask & 4) {
    unk28 = p->unk8;
  }
  if (mask & 0x20) {
    flags |= 8;
    unk50.Set(p->unk1C);
  }
  if (mask & 0x40) {
    flags |= 8;
    unk5C.Set(p->unk28);
  }
  if (mask & 0x80) {
    unk34 = p->unk14;
    unk38 = p->unk18;
    flags |= 0x8008;
  }
  this->flags = flags | 0x100;
}

void SndWorld::Init() {
  int i;

  PreInit();
  on = 0;
  unk1C84 = 0;
  nListeners = 0;
  unk2 = 0;
  unk1CC8 = 0;
  emitterPan = 64;
  emitterFlags = 0;
  for (i = 0; i < 2; i++) {
    listeners[i].Init();
  }
  for (i = 0; i < 64; i++) {
    emitters[i].flags = 0;
  }
  nFree = 64;
  for (i = 0; i < 64; i++) {
    free[i] = 63 - i;
  }
}

/* Clears the note map. */
void SndWorld::ClearNotes() {
  u32 i;

  for (i = 0; i < 256; i++) {
    notes[i] = -1;
  }
}

/* Puts n notes in the map by name; returns how many were found. */
int SndWorld::AddNotes(int n, NoteDef *defs) {
  int i;
  int found = 0;

  for (i = 0; i < n; i++) {
    if (AddNote(&defs[i])) {
      found++;
    }
  }
  return found;
}

/* A note's index in the map by name, adding it in the last free place if
 * it isn't there; -1 if it's in no bank either. */
int SndWorld::FindNote(const char *name) {
  int r = -1;
  int i;

  for (i = 0; (u32)i < 256; i++) {
    if (!stricmp(name, NoteName(i))) {
      r = i;
      break;
    }
  }
  if (r == -1) {
    int n = NoteNumber(name);

    if (n != r) {
      for (i = 255; i >= 0; i--) {
        if (notes[i] == -1) {
          notes[i] = n;
          r = i;
          break;
        }
      }
    }
  }
  return r;
}

/* Once a frame: updates the listeners and the emitters in use (those
 * with 0x10000 first), and frees those that are done. One call for both
 * passes and the emitter's address taken once: the loop is then short
 * enough for done's address to be hoisted into a register, as the
 * original has it. */
void SndWorld::Frame(int dt) {
  s8 done[64];
  int n;
  int i;
  int pass;
  int inUse = nListeners;

  for (i = 0; i < inUse; i++) {
    listeners[i].Frame();
  }
  for (i = 0; i < 64; i++) {
    (&emitters[i])->flags &= ~0x40000;
  }
  n = 0;
  for (pass = 0; pass < 2; pass++) {
    for (i = 0; i < 64; i++) {
      SndEmitter *e = &emitters[i];
      int flags = e->flags;

      if (flags & 1) {
        int r = 0;

        if (!pass ? flags & 0x10000 : !(flags & 0x10000)) {
          r = e->Frame(dt);
        }
        if (r) {
          done[n++] = i;
        }
      }
    }
  }
  for (i = 0; i < n; i++) {
    GiveEmitter(done[i]);
  }
  SndVoicesUpdate();
  gSndReverb = 0;
}

/* Takes a free emitter; -1 when none is. */
int SndWorld::TakeEmitter() {
  int i = -1;

  if (nFree) {
    i = free[--nFree];
    (&emitters[i])->flags = 1;
    unk1C84++;
  }
  return i;
}

/* Takes the emitter's address, then its field's through it (0x20C, then
 * 0x10). */
static inline void ClearEmitterFlags(SndEmitter *e, int bits) {
  e->flags &= ~bits;
}

/* Gives an emitter back. */
void SndWorld::GiveEmitter(int i) {
  ClearEmitterFlags(&emitters[i], 1);
  free[nFree] = i;
  nFree++;
  unk1C84--;
}

/* Takes an emitter for the note at i of the map; returns its handle, or
 * -1. The serial number is stepped and masked in place (one register for
 * both; `serial = (serial + 1) & 0x3FFFF` is 20 off). */
u32 SndWorld::NewEmitter(int i) {
  u32 h = (u32)-1;

  if (i != -1) {
    int k = TakeEmitter();

    if (k != -1) {
      SndEmitter *e = &emitters[k];
      int serial = unk1CC8;
      int note = notes[i];
      int old;
      int flags;

      e->unk28 = 0;
      e->unkC = i;
      e->unk4 = serial;
      e->unkE = note;
      old = e->flags;
      if (gSndNotes[note].flags & 0x10) {
        flags = old | 0x400000;
      } else {
        flags = old;
      }
      h = k | (i << 6) | (serial << 14);
      serial++;
      serial &= 0x3FFFF;
      e->flags = flags;
      unk1CC8 = serial;
    }
  }
  return h;
}

/* The emitter a handle names (its index in the low 6 bits, then unkC and
 * the serial number); 0 if it's gone. */
SndEmitter *SndWorld::Emitter(u32 handle) {
  SndEmitter *r = 0;

  if (handle != (u32)-1) {
    int i = handle & 0x3F;
    u8 id = handle >> 6;
    SndEmitter *e = &emitters[i];
    u32 serial = handle >> 14;

    if (id == e->unkC && serial == (u32)e->unk4) {
      r = e;
    }
  }
  return r;
}

/* Marks an emitter as changed (bits; 0x100 and more), and 0x100000 as
 * the world's unk3 says. */
static inline void Changed(SndWorld *w, SndEmitter *e, int bits) {
  int flags = e->flags;

  if (w->unk3) {
    flags |= 0x100000;
  } else {
    flags &= ~0x100000;
  }
  e->flags = flags | bits;
}

/* Sets an emitter's volume and unk24. */
void SndWorld::SetVolumePitch(u32 handle, int vol, int x) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->SetVolume(vol);
    e->unk24 = x;
    Changed(this, e, 0x100);
  }
}

/* Sets an emitter's volume. */
void SndWorld::SetVolume(u32 handle, int vol) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->SetVolume(vol);
    Changed(this, e, 0x100);
  }
}

void SndWorld::SetPitch(u32 handle, int x) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->unk24 = x;
    Changed(this, e, 0x100);
  }
}

/* Sets where an emitter's loop starts (as SndWorld::NoteLoop gives). */
void SndWorld::SetLoop(u32 handle, int x) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->unk28 = x;
    Changed(this, e, 0x100);
  }
}

/* Sets an emitter's parameters (SndEmitter::SetParams). */
void SndWorld::SetParams(u32 handle, SndParams *p) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->SetParams(p);
    Changed(this, e, 0x100);
  }
}

/* Sets the place (a position and a direction, 0x1CDC and 0x1CE8) that
 * SndWorld::SetupEmitter's flag 8 gives an emitter. */
void SndWorld::SetPlace(Vector3 *a, Vector3 *b) {
  unk1CDC.Set(*a);
  unk1CE8.Set(*b);
}

/* Whether an emitter is playing: its flag 4, set once its sound has
 * started and cleared when the sound ends. */
int SndWorld::IsPlaying(u32 handle) {
  int r = 0;
  SndEmitter *e = Emitter(handle);

  if (e) {
    r = e->flags & 4;
  }
  return r;
}

/* Frees the emitters in use, except those marked to stay (2), which are
 * marked 0x80; returns how many were in use. */
int SndWorld::FreeAll() {
  int n = 0;
  int i;

  for (i = 0; i < 64; i++) {
    int flags = emitters[i].flags;

    if (flags & 1) {
      if (flags & 2) {
        emitters[i].flags = flags | 0x80;
      } else {
        GiveEmitter(i);
      }
      n++;
    }
  }
  return n;
}

/* Waits for the sounds to finish, updating them every frame. */
void SndWorld::Wait() {
  while (FreeAll()) {
    VSync(0);
    Frame(20);
  }
}

/* Starts an emitter (SndWorld::Play) and pairs it with another. */
u32 SndWorld::PlayPaired(int a, int b, u32 other) {
  u32 handle = Play(a, b);
  SndEmitter *e = Emitter(handle);

  if (e) {
    SndEmitter *o = Emitter(other);

    e->link = o;
    o->link = e;
  }
  return handle;
}

/* Sets up the SPU. */
void SndWorld::InitSpu() { on = SndInit(0x1000, 0x12C000, 24); }

/* Loads a sound bank, with a clear note map. */
int SndWorld::LoadBank(const char *name) {
  int r = 0;

  ClearNotes();
  if (on) {
    r = SndLoadBank(name);
  }
  return r;
}

void SndWorld::FreeBank() {
  if (on) {
    Wait();
    SndFreeBank();
  }
}

/* A note's number by name. */
short SndWorld::NoteNumber(const char *name) { return SndDirFind(name); }

/* Puts a note in the map by name. It has no return statement (the file is
 * built with -Wno-return-type): callers use what SndWorld::NoteNumber left in
 * $v0 (the note, or 0); returning the note changes the code. */
int SndWorld::AddNote(NoteDef *def) {
  notes[def->index] = NoteNumber(def->name);
}

void SndWorld::Quit() {
  if (on) {
    SndFreeBank();
    SndQuit();
  }
}

/* SndWorld::SetupEmitter on every emitter in use playing note id. */
void SndWorld::SetupNote(int id, int flags) {
  SndEmitter *e = emitters;
  int i;

  for (i = 64; i != 0; i--) {
    if ((e->flags & 1) && e->unk1E == id) {
      SetupEmitter(e, flags);
    }
    e++;
  }
}

/* Sets an emitter up from the world's defaults, a part for each flag. */
void SndWorld::SetupEmitter(SndEmitter *e, int flags) {
  if (e) {
    int f;

    flags |= emitterFlags;
    f = e->flags;
    if (flags & 0x1000) {
      e->unk0 = -1;
    }
    if (flags & 0x100) {
      f |= 0x10000;
      e->link = 0;
    }
    if (flags & 0x200) {
      f |= 0x20000;
      e->link = 0;
    }
    if (flags & 4) {
      e->listener = listener;
      f |= 8;
    }
    if (flags & 8) {
      f |= 8;
      e->unk50.Set(unk1CDC);
      e->unk5C.Set(unk1CE8);
    }
    if (flags & 0x20) {
      e->unk3C = earPos;
      e->unk40 = earDir;
      f |= 0x408;
    }
    if (flags & 0x10) {
      f |= 0x1208;
      e->unk3C = earPos;
    }
    if (flags & 0x40) {
      f |= 0x800;
    }
    if (flags & 0x80) {
      f |= 0x4000;
      e->unk1C = emitterScale;
    }
    if (flags & 0x400) {
      f |= 0x80000;
    }
    if (flags & 0x800) {
      f |= 0x200000;
    }
    e->flags = f;
    if (flags & 1) {
      e->SetVolume(0x7F);
      e->unk24 = 0x1000;
      e->unk16 = 0x40;
    }
    if (flags & 2) {
      e->unk16 = emitterPan;
    }
    if (flags & 0x2000) {
      e->unk1E = unk1CFC;
    } else {
      e->unk1E = -1;
    }
  }
}

/* Plays the note at i of the map; returns the emitter's handle. */
u32 SndWorld::Play(int i, int flags) {
  u32 h = (u32)-1;

  if (i != -1 && notes[i] != -1) {
    flags |= 0x1001;
    h = NewEmitter(i);
    SetupEmitter(Emitter(h), flags);
  }
  return h;
}

void SndWorld::Restart(u32 handle) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    Changed(this, e, 0x140);
  }
}

/* Sets an emitter's flag 0x80. */
void SndWorld::Stop(u32 handle) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->flags |= 0x80;
  }
}

/* The name of the note in the map at i. */
const char *SndWorld::NoteName(int i) {
  const char *r = 0;

  if (i != -1) {
    int n = notes[i];

    if (n != -1) {
      r = gSndNotes[n].name;
    }
    r = r ? r : "Unknow Id";
  }
  return r ? r : "Null Id";
}

/* A note's loop start, through a table of note numbers; 0 for none. */
u16 SndWorld::NoteLoop(int i) {
  u16 r = 0;

  if (i != -1) {
    int n = notes[i];

    if (n != -1) {
      r = gSndNotes[n].loop;
    }
  }
  return r;
}

/* The length of the note at i of the map (SndNoteChainLength), 0 for none. */
u32 SndWorld::NoteLength(int i) {
  u32 r = 0;

  if (i != -1) {
    int n = notes[i];

    if (n != -1) {
      r = SndNoteChainLength(n);
    }
  }
  return r;
}

/* A string nothing reads, the last of the file's data (0x800C48F4) */
char gSndNullHandleMessage[] = "Null handle";
