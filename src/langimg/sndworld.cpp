#include "common.h"
#include "langimg/sound.h"
#include <libetc.h>

/* Four colours that start the data of several files (a header's static table,
 * unused; docs/decomp.md, "Data"): this file's .data starts with them
 * (0x800C48D0) */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};

/* An emitter's frame: (re)starts its sound, places it, and returns 1
 * once it's done. The note's address for clearing its LFO and fixed voice
 * flags is an integer sum, the index first: as a pointer sum the base comes
 * first and the result takes the base's register. */
int SndEmitter::Frame(int dt) {
  int done = 0;
  u32 flags = this->flags;
  int start = loopStart;

  if ((flags & (FLAG_WAIT | FLAG_START)) == FLAG_START) {
    sound = SndEngine::Start(note);
  }
  if ((flags & (FLAG_LOOP | FLAG_STARTED)) == (FLAG_LOOP | FLAG_STARTED)) {
    u32 handle = sound;

    if (!(flags & FLAG_PLAYING)) {
      if (!SoundSlot::Of(handle)) {
        handle = (u32)-1;
      }
      if (handle == (u32)-1) {
        handle = SndEngine::Start(note);
        if (handle == (u32)-1) {
          goto store;
        }
      }
      flags |= FLAG_CHANGED;
      start = SndEngine::s_notes[note].loop;
    store:
      sound = handle;
    }
  }
  if (!(flags & FLAG_START) && (flags & (FLAG_CHANGED | FLAG_STARTED)) !=
                                   (FLAG_CHANGED | FLAG_STARTED)) {
    goto tail;
  }
  if (flags & FLAG_LFO) {
    SndEngine::s_notes[note].flags |= SndNote::FLAG_LFO;
  }
  if (flags & FLAG_FIXED_VOICE) {
    SndEngine::s_notes[note].flags |= SndNote::FLAG_FIXED_VOICE;
    SndEngine::SetFixedVoice(link->sound);
  }
  SndEngine::s_reverbAll = (flags >> 19) & 1; /* FLAG_REVERB_ALL */
  SndEngine::s_reverb = (flags >> 20) & 1;    /* FLAG_REVERB */
  if (flags & FLAG_3D) {
    if (!(flags & FLAG_WAIT)) {
      Vector3 at;
      Vector3 heading;
      int heardPitch = pitch;
      int noteFlags;
      int ownPan;

      Place(&at, &heading, dt);
      noteFlags = 0;
      heardPitch = FacingVolume(&at, &heading) * heardPitch >> 12;
      ownPan = pan;
      SndEngine::s_panFixed = ownPan != SND_PAN_MIDDLE;
      SndEngine::s_pan = ownPan;
      if (flags & FLAG_OWN_DISTANCES) {
        int near = nearDist;
        int far = farDist;

        SndEngine::s_nearDist = near;
        SndEngine::s_farDist = far;
      }
      if (flags & FLAG_NOT_PANNED) {
        noteFlags = SndNote::FLAG_NOT_PANNED;
      }
      SndEngine::Play3D(sound, volume, heardPitch, &listener->pos, &at,
                        listener->angle, start, noteFlags);
      flags &= ~FLAG_START;
      SndEngine::s_nearDist = SndEngine::s_baseNearDist;
      SndEngine::s_farDist = SndEngine::s_baseFarDist;
      loopStart = -1;
      if (!(flags & FLAG_TRACKED)) {
        flags &= ~FLAG_CHANGED;
      }
    }
    if (flags & FLAG_TRACKED) {
      lastPos.Set(*posRef);
    }
  } else {
    SndEngine::Play(sound, volume, pan, pitch, start);
    flags &= ~(FLAG_CHANGED | FLAG_START);
    loopStart = -1;
  }
  flags |= FLAG_STARTED;
  if (flags & (FLAG_LFO | FLAG_FIXED_VOICE)) {
    // The note's flags by its offset added to the base (index first, as the
    // original adds them)
    u16 *noteFlagsAt =
        (u16 *)(note * sizeof(SndNote) + (int)SndEngine::s_notes + 4);
    u16 old = *noteFlagsAt;

    Voice::s_fixed = -1;
    *noteFlagsAt = old & ~(SndNote::FLAG_LFO | SndNote::FLAG_FIXED_VOICE);
  }
  volume += (targetVolume - volume) / 2;
tail:
  if (SndEngine::IsPlaying(sound) || (flags & FLAG_WAIT)) {
    flags |= FLAG_PLAYING;
  } else {
    flags &= ~FLAG_PLAYING;
  }
  if (flags & FLAG_STOP) {
    flags |= FLAG_STOPPED;
    SndEngine::Stop(sound);
    flags &= ~(FLAG_LOOP | FLAG_STOP);
  }
  if (!(flags & (FLAG_LOOP | FLAG_PLAYING))) {
    flags &= ~(FLAG_STOPPED | FLAG_CHANGED | FLAG_STOP | FLAG_STARTED);
    sound = -1;
    done = 1;
  }
  flags &= ~FLAG_WAIT;
  this->flags = flags;
  return done;
}

void SndEmitter::SetVolume(int volume) {
  if (flags & FLAG_SCALED) {
    volume = volume * volumeScale >> 12;
  }
  targetVolume = volume;
  this->volume = volume;
}

void SndEmitter::SetParams(SndParams *params) {
  int mask = params->mask;
  int flags = this->flags;

  if (mask & SndParams::SET_VOLUME) {
    SetVolume(params->volume);
  }
  if (mask & SndParams::SET_PAN) {
    pan = params->pan;
  }
  if (mask & SndParams::SET_PITCH) {
    pitch = params->pitch;
  }
  if (mask & SndParams::SET_LOOP_START) {
    loopStart = params->loopStart;
  }
  if (mask & SndParams::SET_POS) {
    flags |= FLAG_3D;
    pos.Set(params->pos);
  }
  if (mask & SndParams::SET_DIR) {
    flags |= FLAG_3D;
    dir.Set(params->dir);
  }
  if (mask & SndParams::SET_DISTANCES) {
    nearDist = params->nearDist;
    farDist = params->farDist;
    flags |= FLAG_OWN_DISTANCES | FLAG_3D;
  }
  this->flags = flags | FLAG_CHANGED;
}

void SndWorld::Init() {
  int i;

  PreInit();
  on = 0;
  inUse = 0;
  nListeners = 0;
  unused2 = 0;
  serial = 0;
  emitterPan = SND_PAN_MIDDLE;
  emitterFlags = 0;
  for (i = 0; i < SND_LISTENERS; i++) {
    listeners[i].Init();
  }
  for (i = 0; i < SND_EMITTERS; i++) {
    emitters[i].flags = 0;
  }
  nFree = SND_EMITTERS;
  for (i = 0; i < SND_EMITTERS; i++) {
    free[i] = SND_EMITTERS - 1 - i;
  }
}

/* Clears the note map. */
void SndWorld::ClearNotes() {
  u32 i;

  for (i = 0; i < SND_MAP_NOTES; i++) {
    notes[i] = -1;
  }
}

/* Puts count notes in the map by name; returns how many were found. */
int SndWorld::AddNotes(int count, NoteDef *defs) {
  int i;
  int found = 0;

  for (i = 0; i < count; i++) {
    if (AddNote(&defs[i])) {
      found++;
    }
  }
  return found;
}

/* A note's place in the map by name, adding it in the last free place if
 * it isn't there; -1 if it's in no bank either. */
int SndWorld::FindNote(const char *name) {
  int place = -1;
  int i;

  for (i = 0; (u32)i < SND_MAP_NOTES; i++) {
    if (!stricmp(name, NoteName(i))) {
      place = i;
      break;
    }
  }
  if (place == -1) {
    int number = NoteNumber(name);

    if (number != place) {
      for (i = SND_MAP_NOTES - 1; i >= 0; i--) {
        if (notes[i] == -1) {
          notes[i] = number;
          place = i;
          break;
        }
      }
    }
  }
  return place;
}

/* Once a frame: updates the listeners and the emitters in use (those
 * with FLAG_LFO first), and frees those that are done. One call for both
 * passes and the emitter's address taken once: the loop is then short
 * enough for done's address to be hoisted into a register, as the
 * original has it. */
void SndWorld::Frame(int dt) {
  s8 done[SND_EMITTERS];
  int doneCount;
  int i;
  int pass;
  int listening = nListeners;

  for (i = 0; i < listening; i++) {
    listeners[i].Frame();
  }
  for (i = 0; i < SND_EMITTERS; i++) {
    (&emitters[i])->flags &= ~0x40000; /* never set nor read */
  }
  doneCount = 0;
  for (pass = 0; pass < 2; pass++) {
    for (i = 0; i < SND_EMITTERS; i++) {
      SndEmitter *e = &emitters[i];
      int flags = e->flags;

      if (flags & SndEmitter::FLAG_USED) {
        int finished = 0;

        if (!pass ? flags & SndEmitter::FLAG_LFO
                  : !(flags & SndEmitter::FLAG_LFO)) {
          finished = e->Frame(dt);
        }
        if (finished) {
          done[doneCount++] = i;
        }
      }
    }
  }
  for (i = 0; i < doneCount; i++) {
    GiveEmitter(done[i]);
  }
  Voice::UpdateAll();
  SndEngine::s_reverb = 0;
}

/* Takes a free emitter; -1 when none is. */
int SndWorld::TakeEmitter() {
  int i = -1;

  if (nFree) {
    i = free[--nFree];
    (&emitters[i])->flags = SndEmitter::FLAG_USED;
    inUse++;
  }
  return i;
}

/* Takes the emitter's address, then its field's through it (0x20C, then
 * 0x10). */
inline void SndEmitter::ClearFlags(int bits) { flags &= ~bits; }

/* Gives an emitter back. */
void SndWorld::GiveEmitter(int i) {
  emitters[i].ClearFlags(SndEmitter::FLAG_USED);
  free[nFree] = i;
  nFree++;
  inUse--;
}

/* Takes an emitter for the note at place of the map; returns its handle, or
 * -1. The serial number is stepped and masked in place (one register for
 * both; `serial = (serial + 1) & SND_SERIAL_MASK` is 20 off). */
u32 SndWorld::NewEmitter(int place) {
  u32 handle = (u32)-1;

  if (place != -1) {
    int index = TakeEmitter();

    if (index != -1) {
      SndEmitter *e = &emitters[index];
      int next = serial;
      int note = notes[place];
      int old;
      int flags;

      e->loopStart = 0;
      e->mapIndex = place;
      e->serial = next;
      e->note = note;
      old = e->flags;
      if (SndEngine::s_notes[note].flags & SndNote::FLAG_LOOP) {
        flags = old | SndEmitter::FLAG_LOOP;
      } else {
        flags = old;
      }
      handle = index | (place << SND_HANDLE_MAP_SHIFT) |
               (next << SND_HANDLE_SERIAL_SHIFT);
      next++;
      next &= SND_SERIAL_MASK;
      e->flags = flags;
      serial = next;
    }
  }
  return handle;
}

/* The emitter a handle names (its index, its note's place in the map and its
 * serial number); 0 if it's gone. */
SndEmitter *SndWorld::Emitter(u32 handle) {
  SndEmitter *found = 0;

  if (handle != (u32)-1) {
    int i = handle & SND_HANDLE_INDEX_MASK;
    u8 place = handle >> SND_HANDLE_MAP_SHIFT;
    SndEmitter *e = &emitters[i];
    u32 handleSerial = handle >> SND_HANDLE_SERIAL_SHIFT;

    if (place == e->mapIndex && handleSerial == (u32)e->serial) {
      found = e;
    }
  }
  return found;
}

/* Marks an emitter as changed (bits: FLAG_CHANGED and more), with
 * FLAG_REVERB as the world's reverb says. */
inline void SndWorld::Changed(SndEmitter *e, int bits) {
  int flags = e->flags;

  if (reverb) {
    flags |= SndEmitter::FLAG_REVERB;
  } else {
    flags &= ~SndEmitter::FLAG_REVERB;
  }
  e->flags = flags | bits;
}

/* Sets an emitter's volume and pitch. */
void SndWorld::SetVolumePitch(u32 handle, int volume, int pitch) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->SetVolume(volume);
    e->pitch = pitch;
    Changed(e, SndEmitter::FLAG_CHANGED);
  }
}

/* Sets an emitter's volume. */
void SndWorld::SetVolume(u32 handle, int volume) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->SetVolume(volume);
    Changed(e, SndEmitter::FLAG_CHANGED);
  }
}

void SndWorld::SetPitch(u32 handle, int pitch) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->pitch = pitch;
    Changed(e, SndEmitter::FLAG_CHANGED);
  }
}

/* Sets where an emitter's loop starts (as SndWorld::NoteLoop gives). */
void SndWorld::SetLoop(u32 handle, int loopStart) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->loopStart = loopStart;
    Changed(e, SndEmitter::FLAG_CHANGED);
  }
}

/* Sets an emitter's parameters (SndEmitter::SetParams). */
void SndWorld::SetParams(u32 handle, SndParams *params) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->SetParams(params);
    Changed(e, SndEmitter::FLAG_CHANGED);
  }
}

/* Sets the place (a position and a direction) that SndWorld::SetupEmitter's
 * SETUP_PLACE gives an emitter. */
void SndWorld::SetPlace(Vector3 *pos, Vector3 *dir) {
  placePos.Set(*pos);
  placeDir.Set(*dir);
}

/* Whether an emitter is playing: its FLAG_STARTED, set once its sound has
 * started and cleared when the sound ends. */
int SndWorld::IsPlaying(u32 handle) {
  int playing = 0;
  SndEmitter *e = Emitter(handle);

  if (e) {
    playing = e->flags & SndEmitter::FLAG_STARTED;
  }
  return playing;
}

/* Frees the emitters in use, except those still playing, which are told to
 * stop; returns how many were in use. */
int SndWorld::FreeAll() {
  int used = 0;
  int i;

  for (i = 0; i < SND_EMITTERS; i++) {
    int flags = emitters[i].flags;

    if (flags & SndEmitter::FLAG_USED) {
      if (flags & SndEmitter::FLAG_PLAYING) {
        emitters[i].flags = flags | SndEmitter::FLAG_STOP;
      } else {
        GiveEmitter(i);
      }
      used++;
    }
  }
  return used;
}

/* Waits for the sounds to finish, updating them every frame. */
void SndWorld::Wait() {
  while (FreeAll()) {
    VSync(0);
    Frame(20); /* not in gTimer.m_frameRate's scale (4.12) */
  }
}

/* Starts an emitter (SndWorld::Play) and pairs it with another. */
u32 SndWorld::PlayPaired(int place, int flags, u32 other) {
  u32 handle = Play(place, flags);
  SndEmitter *e = Emitter(handle);

  if (e) {
    SndEmitter *pair = Emitter(other);

    e->link = pair;
    pair->link = e;
  }
  return handle;
}

/* Sets up the SPU. */
void SndWorld::InitSpu() { on = SndEngine::Init(0x1000, 0x12C000, SND_VOICES); }

/* Loads a sound bank, with a clear note map. */
int SndWorld::LoadBank(const char *name) {
  int loaded = 0;

  ClearNotes();
  if (on) {
    loaded = SndEngine::LoadBank(name);
  }
  return loaded;
}

void SndWorld::FreeBank() {
  if (on) {
    Wait();
    SndEngine::FreeBank();
  }
}

/* A note's number by name. */
short SndWorld::NoteNumber(const char *name) { return Dir::Find(name); }

/* Puts a note in the map by name. It has no return statement (the file is
 * built with -Wno-return-type): callers use what SndWorld::NoteNumber left in
 * $v0 (the note, or 0); returning the note changes the code. */
int SndWorld::AddNote(NoteDef *def) {
  notes[def->index] = NoteNumber(def->name);
}

void SndWorld::Quit() {
  if (on) {
    SndEngine::FreeBank();
    SndEngine::Quit();
  }
}

/* SndWorld::SetupEmitter on every emitter in use in a group. */
void SndWorld::SetupGroup(int group, int flags) {
  SndEmitter *e = emitters;
  int i;

  for (i = SND_EMITTERS; i != 0; i--) {
    if ((e->flags & SndEmitter::FLAG_USED) && e->group == group) {

      SetupEmitter(e, flags);
    }
    e++;
  }
}

/* Sets an emitter up from the world's defaults, a part for each SETUP_*. */
void SndWorld::SetupEmitter(SndEmitter *e, int setup) {
  if (e) {
    int flags;

    setup |= emitterFlags;
    flags = e->flags;
    if (setup & SETUP_NEW) {
      e->sound = -1;
    }
    if (setup & SETUP_LFO) {
      flags |= SndEmitter::FLAG_LFO;
      e->link = 0;
    }
    if (setup & SETUP_FIXED_VOICE) {
      flags |= SndEmitter::FLAG_FIXED_VOICE;
      e->link = 0;
    }
    if (setup & SETUP_LISTENER) {
      e->listener = listener;
      flags |= SndEmitter::FLAG_3D;
    }
    if (setup & SETUP_PLACE) {
      flags |= SndEmitter::FLAG_3D;
      e->pos.Set(placePos);
      e->dir.Set(placeDir);
    }
    if (setup & SETUP_ON_EAR) {
      e->posRef = earPos;
      e->dirRef = earDir;
      flags |= SndEmitter::FLAG_ATTACHED | SndEmitter::FLAG_3D;
    }
    if (setup & SETUP_AT_EAR) {
      flags |=
          SndEmitter::FLAG_WAIT | SndEmitter::FLAG_MOVING | SndEmitter::FLAG_3D;
      e->posRef = earPos;
    }
    if (setup & SETUP_TRACKED) {
      flags |= SndEmitter::FLAG_TRACKED;
    }
    if (setup & SETUP_SCALED) {
      flags |= SndEmitter::FLAG_SCALED;
      e->volumeScale = emitterScale;
    }
    if (setup & SETUP_REVERB_ALL) {
      flags |= SndEmitter::FLAG_REVERB_ALL;
    }
    if (setup & SETUP_NOT_PANNED) {
      flags |= SndEmitter::FLAG_NOT_PANNED;
    }
    e->flags = flags;
    if (setup & SETUP_DEFAULTS) {
      e->SetVolume(SND_VOLUME_MAX);
      e->pitch = ONE;
      e->pan = SND_PAN_MIDDLE;
    }
    if (setup & SETUP_PAN) {
      e->pan = emitterPan;
    }
    if (setup & SETUP_GROUP) {
      e->group = group;
    } else {
      e->group = -1;
    }
  }
}

/* Plays the note at place of the map; returns the emitter's handle. */
u32 SndWorld::Play(int place, int setup) {
  u32 handle = (u32)-1;

  if (place != -1 && notes[place] != -1) {
    setup |= SETUP_NEW | SETUP_DEFAULTS;
    handle = NewEmitter(place);
    SetupEmitter(Emitter(handle), setup);
  }
  return handle;
}

void SndWorld::Restart(u32 handle) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    Changed(e, SndEmitter::FLAG_CHANGED | SndEmitter::FLAG_START);
  }
}

/* Tells an emitter to stop (SndEmitter::FLAG_STOP). */
void SndWorld::Stop(u32 handle) {
  SndEmitter *e = Emitter(handle);

  if (e) {
    e->flags |= SndEmitter::FLAG_STOP;
  }
}

/* The name of the note at place of the map. */
const char *SndWorld::NoteName(int place) {
  const char *name = 0;

  if (place != -1) {
    int number = notes[place];

    if (number != -1) {
      name = SndEngine::s_notes[number].name;
    }
    name = name ? name : "Unknow Id";
  }
  return name ? name : "Null Id";
}

/* A note's loop start, through a table of note numbers; 0 for none. */
u16 SndWorld::NoteLoop(int place) {
  u16 loop = 0;

  if (place != -1) {
    int number = notes[place];

    if (number != -1) {
      loop = SndEngine::s_notes[number].loop;
    }
  }
  return loop;
}

/* The length of the note at place of the map (SndNote::ChainLength), 0 for
 * none. */
u32 SndWorld::NoteLength(int place) {
  u32 length = 0;

  if (place != -1) {
    int number = notes[place];

    if (number != -1) {
      length = SndNote::ChainLength(number);
    }
  }
  return length;
}

/* A string nothing reads, the last of the file's data (0x800C48F4) */
char SndWorld::s_nullHandleMessage[] = "Null handle";
