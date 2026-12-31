#include "common.h"
#include "langimg/archive.h"
#include "langimg/sound.h"
#include "langimg/units.h"
#include "match.h"
#include <libetc.h>
#include <libgte.h>
#include <libspu.h>
#include <stdlib.h>
#include <string.h>

/* The sound engine (docs/source_files.md): GCC 2.91.66,
 * -G1024, split addresses, -fmove-all-movables; the old chunk_00, 00b (the
 * notes) and 00c (the sound slots), whose .sbss words interleave. */

/* Sets the CD audio volume, each side from -128 to 127. */
void SndEngine::SetCdVolume(int unused, s8 left, s8 right) {
  SpuSetCommonCDVolume(left << 8, right << 8);
}

/* Waits, at most 300 frames, until Voice::Status says the voices are
 * quiet, then 30 more. */
void SndEngine::WaitQuiet(void) {
  int unused[6] UNUSED; /* the original's frame has 24 bytes of unused locals */
  int framesLeft = 300;

  /* Jumps into the loop: the first VSync comes before any test */
  goto body;
test:
  if (framesLeft == 0) {
    goto done;
  }
body:
  VSync(0);
  framesLeft--;
  if (Voice::Status()) {
    goto test;
  }
done:
  VSync(30);
}

/* The sample rate of the note's tone in the VAB: its program's tones, then
 * the tone (two steps, as the original adds them). */
u16 SndNote::Rate() {
  VabTone *programTones = SndEngine::s_vab->tones[prog];

  programTones += tone;
  return programTones->rate;
}

/* Clears the voices' bookkeeping, reserved voices left out of use. The
 * voice is a pointer stepped before the index (SoundSlot::Collect): started is
 * then reached through flags' pointer. */
void Voice::Reset(int reserved) {
  int i;
  Voice *v;

  SndEngine::s_keyOff = 0;
  SndEngine::s_voicesOn = 0;
  s_count = SND_VOICES - reserved;
  v = SndEngine::s_voices;
  for (i = 0; i < SND_VOICES; v++, i++) {
    v->note = 0;
    v->started = 0;
    v->flags = 0;
    v->owner = 0;
  }
}

/* Marks a voice to be keyed off; -1 is no voice. */
int Voice::KeyOff(int voice) {
  int marked = 0;

  if (voice != -1) {
    SndEngine::s_keyOff |= 1 << voice;
    s_keyOn &= ~(1 << voice);
    marked = 1;
  }
  return marked;
}

/* Stops every voice not reserved and forgets which sounds had them. */
int Voice::StopAll(void) {
  int mask = 0;
  int i;

  for (i = s_count; i < SND_VOICES; i++) {
    int bit = 1 << i;
    s8 none = -1; /* set in the loop, so GCC hoists it before the addresses */

    At(i)->note = 0;
    mask |= bit;
    if (At(i)->owner) {
      At(i)->owner->voice = none;
      At(i)->owner = 0;
    }
    if (At(i)->flags & FLAG_LFO) {
      At(i)->flags &= ~FLAG_LFO;
      SpuSetPitchLFOVoice(SpuOff, bit);
    }
  }
  SpuSetKey(SpuOff, mask);
  SpuSetReverbVoice(SpuOff, mask);
  SndEngine::s_keyOff = 0;
  SndEngine::s_voicesOn = 0;
  s_keyUnused = 0;
  s_keyOn = 0;
  return 1;
}

/* Once a frame: frees the voices that stopped by themselves, then keys
 * off the ones marked. */
void Voice::UpdateAll(void) {
  int i;

  for (i = s_count; i < SND_VOICES; i++) {
    s8 none = -1; /* set in the loop, so GCC hoists it before the addresses */
    int bit = 1;  /* likewise */

    if (!((SndEngine::s_voicesOn >> i) & 1) && !((s_keyOn >> i) & 1) &&
        At(i)->note) {
      At(i)->note = 0;
      if (At(i)->owner) {
        At(i)->owner->voice = none;
        At(i)->owner = 0;
      }
      if (At(i)->flags & FLAG_LFO) {
        At(i)->flags &= ~FLAG_LFO;
        SpuSetPitchLFOVoice(SpuOff, bit << i);
      }
    }
  }
  Collect(SndEngine::s_voicesOn);
  Status();
  if (SndEngine::s_keyOff) {
    SpuSetKey(SpuOff, SndEngine::s_keyOff);
    SpuSetReverbVoice(SpuOff, SndEngine::s_keyOff);
    SndEngine::s_keyOff = 0;
  }
}

/* Reads every voice's key status: returns the voices playing (a bit
 * each), and marks the ones that have just been released to be keyed
 * off. */
int Voice::Status(void) {
  s8 status[SND_VOICES];
  int mask;
  int count;
  int i;

  SpuGetAllKeysStatus((char *)status);
  mask = 0;
  count = 0;
  for (i = 0; i < SND_VOICES; i++) {
    int keyStatus = status[i];
    int fresh = 0;

    if (keyStatus == SPU_ON_ENV_OFF) {
      fresh = SndEngine::s_keyStatus[i] == SPU_OFF;
    }
    /* SPU_ON or SPU_OFF_ENV_ON */
    if ((u32)(keyStatus - SPU_ON) < 2 || fresh) {
      mask |= 1 << i;
      count++;
      if (fresh) {
        continue;
      }
    }
    if (keyStatus == SPU_ON_ENV_OFF) {
      SndEngine::s_keyOff |= 1 << i;
    }
    SndEngine::s_keyStatus[i] = keyStatus;
  }
  SndEngine::s_voicesOn = mask;
  SndEngine::s_voicesPlaying = count;
  return mask;
}

/* Sets the SPU up: reverb off, full master and CD volume, the volume curve
 * (full up to nearDist, none from farDist) and the voices to leave alone. */
int SndEngine::Init(int nearDist, int farDist, int reserved) {
  SpuInit();
  SpuSetReverb(SpuOff);
  SpuClearReverbWorkArea(SPU_REV_MODE_ECHO);
  SpuSetCommonMasterVolume(0x3FFF, 0x3FFF);
  SpuSetCommonCDMix(SpuOn);
  SpuSetCommonCDVolume(0x7FFF, 0x7FFF);
  s_reverb = 0;
  s_reverbAll = 0;
  s_reverbUnused = 0;
  s_voicesReserved = reserved;
  s_spuState = 1;
  SetOutput(1);
  s_nearDist = nearDist;
  s_farDist = farDist;
  s_baseNearDist = nearDist;
  s_baseFarDist = farDist;
  s_panFixed = 0;
  s_pan = SND_PAN_MIDDLE;
  FreeAll();
  return 1;
}

/* Frees every sound slot and voice. */
void SndEngine::FreeAll(void) {
  int i;

  for (i = 0; i < SND_SLOTS; i++) {
    s_slots[i].flags = 0;
    s_slots[i].Free();
  }
  Voice::Reset(s_voicesReserved);
  s_voicesOn = 0;
  memset(s_keyStatus, 0, sizeof(s_keyStatus));
}

/* Turns the reverb on: type, and depth from -128 to 127. */
void SndEngine::SetReverb(int type, int depth) {
  SpuClearReverbWorkArea(type);
  SpuSetReverbModeType(type);
  SpuSetReverbModeDepth(depth << 8, depth << 8);
  SpuSetReverb(SpuOn);
  s_reverb = 0;
  s_reverbAll = 0;
  s_reverbUnused = 0;
}

/* Shuts the SPU down. */
int SndEngine::Quit(void) {
  FreeBank();
  WaitQuiet();
  SpuSetReverb(SpuOff);
  SpuQuit();
  s_spuState = 0;
  return 1;
}

/* Loads the sound bank: relocates its directory, numbers the VAB's
 * samples in SPU memory, sends them there and frees them. */
int SndEngine::LoadBank(const char *name) {
  Dir *dir = (Dir *)Archive::LoadFile(name, 0, 0);
  VabHead *vab;
  u16 *sample;
  int samplesLeft;
  int spuAddr;
  int size;
  int sizesAt;

  s_spuState |= (dir->flags & 0x80) ? 4 : 2;
  dir->notes = (SndNote *)((u8 *)dir->notes + (u32)dir);
  dir->entries = (DirEntry *)((u8 *)dir->entries + (u32)dir);
  dir->names = (DirName *)((u8 *)dir->names + (u32)dir);
  dir->vab = (VabHead *)((u8 *)dir->vab + (u32)dir);
  dir->samples += (u32)dir;
  s_vab = vab = dir->vab;
  samplesLeft = vab->header.vs;
  /* the samples' sizes, after the programs' tones */
  sizesAt = vab->header.ps * sizeof(vab->tones[0]) + sizeof(VabHdr) +
            sizeof(vab->programs);
  size = vab->header.fsize - sizesAt - SND_VAB_VAGS * sizeof(u16);
  sample = (u16 *)(vab->header.reserved1 = (u32)((u8 *)vab + sizesAt));
  /* in SPU memory, in 8-byte units */
  spuAddr = SND_SPU_SAMPLES >> 3;
  do {
    int len = *sample;

    *sample++ = spuAddr;
    spuAddr += len;
  } while (samplesLeft-- != 0);
  SpuSetTransferMode(SpuTransferByDMA);
  SpuSetTransferStartAddr(SND_SPU_SAMPLES);
  SpuWrite(dir->samples, size);
  SpuIsTransferCompleted(SPU_TRANSFER_WAIT);
  dir = (Dir *)realloc(dir, dir->samples - (u8 *)dir);
  s_bank = dir;
  s_notes = dir->notes;
  s_notesCopy = dir->notes;
  Dir::s_dir = dir;
  return 1;
}

int SndEngine::FreeBank(void) {
  SoundSlot::FreeAll();
  s_spuState &= ~6; /* the bank's bits */
  if (s_bank) {
    free(s_bank);
    s_bank = 0;
  }
  return 1;
}

/* A loop of gotos, which stmt.c doesn't roll: both bytes' tests at its
 * bottom and before it, as in the original. Each byte is loaded into a
 * variable of its own and copied to nameByte or entryByte, as the original's
 * (nameChar is tested after the loop): nameByte is a u8, so its copy is a zero
 * extension GCSE's copy propagation leaves alone (combine makes it a plain
 * move afterwards); as an int the copies are propagated away. The top's load
 * and copy chained, the bottom's as two statements (chained there too, 14
 * aligned off). */
/* Compares a name with a directory entry's, ignoring case: 0 if equal.
 * The byte is range-checked unsigned, then compared sign-extended. */
// A macro, not an inline function: through one the comparison's registers
// come out otherwise (39 of 45 instructions)
#define LOWER(c) ((u32)((c) - 'A') < 26 ? (s8)(c) + 0x20 : (s8)(c))
int Dir::Compare(const char *name, DirEntry *entry) {
  const u8 *nameAt = (const u8 *)name;
  const s8 *entryAt = (const s8 *)entry->name;
  int differs = 1;
  int nameChar;
  u8 nameByte;
  int entryByte;
  int entryChar;

  nameChar = nameByte = *nameAt;
  if (nameChar == 0) {
    goto done;
  }
  entryByte = *(const u8 *)entryAt;
  if (*entryAt == 0) {
    goto done;
  }
loop:
  // GCSE's PRE would compute entryByte's sign extension once, before
  // nameByte's range test (in nameByte's dead $a3; the original computes it in
  // each arm of entryByte's, into $v0): the asm makes entryByte a new value
  // here, so it isn't anticipated there
  OPAQUE(entryByte);
  if (LOWER(nameByte) == LOWER(entryByte)) {
    nameAt++;
    entryAt++;
    nameChar = *nameAt;
    nameByte = nameChar;
    if (nameChar != 0) {
      entryChar = *(const u8 *)entryAt;
      entryByte = entryChar;
      if (entryChar != 0) {
        goto loop;
      }
    }
  }
done:
  if (nameChar == 0 && *entryAt == 0) {
    differs = 0;
  }
  return differs;
}

/* The value of the directory entry called name, or -1. */
int Dir::Find(const char *name) {
  u32 i;

  for (i = 0; i < s_dir->count; i++) {
    if (Compare(name, &s_dir->entries[i]) == 0) {
      return s_dir->entries[i].value;
    }
  }
  return -1;
}

/* Sets the volume of every VAB program whose 4-letter group name is name's
 * (upper-cased). */
void Dir::SetGroupVolume(const char *name, int volume) {
  char key[5];
  DirName *names = s_dir->names;
  int count = s_dir->nNames;
  ProgAtr *program = s_dir->vab->programs;
  int i;
  int group;

  key[4] = 0;
  strncpy(key, name, 4);
  strlwr(key);
  group = *(int *)key;
  for (i = 0; i < count; i++) {
    if (group == names->name) {
      program->mvol = volume;
    }
    names++;
    program++;
  }
}

void SndEngine::SetOutput(int mode) {
  s_output = mode;
  if (mode == OUTPUT_MONO) {
    s_panVolume = s_panMono;
  } else {
    s_panVolume = s_panStereo;
  }
}

/* The old chunk_00b: the notes */

/* A voice's priority that nothing outranks: a voice with the LFO or the
 * fixed one */
#define SND_PRIORITY_TOP 0x40000000

/* Finds a voice (two neighbouring ones for a pitch-modulated note,
 * FLAG_LFO: the first modulates the second) for the note: a free one,
 * else the one with the lowest priority below level, taken from its sound.
 * Returns it (the higher of the two), or -1. */
int SndNote::FindVoice(int level) {
  int voice = -1;
  u16 noteFlags = flags;
  int count;
  int lfo;
  int modulated;
  int i;
  int first;
  u32 mask;
  int found;
  int best;
  int bestPriority;
  Voice *v;

  if (noteFlags & FLAG_FIXED_VOICE) {
    voice = Voice::s_fixed;
    if (voice != -1) {
      Voice::At(voice)->note = this;
      Voice::At(voice)->started = Voice::s_started++;
      Voice::At(voice)->flags |= Voice::FLAG_FIXED;
    }
    goto end;
  }
  count = 1;
  first = Voice::s_count;
  lfo = 0;
  modulated = (u16)(noteFlags & FLAG_LFO);
  mask = 1 << first;
  if (modulated) {
    count = 2;
    lfo = Voice::FLAG_LFO;
    mask = 3 << first;
    first++;
  }
  found = -1;
  best = -1;
  bestPriority = SND_PRIORITY_TOP;
  v = &SndEngine::s_voices[first];
  for (i = first; i < SND_VOICES; v++, i++) {
    int free = v->note == 0;
    u16 voiceFlags = v->flags;
    int priority = 0;

    if (!free) {
      priority = (voiceFlags & (Voice::FLAG_LFO | Voice::FLAG_FIXED))
                     ? SND_PRIORITY_TOP
                     : v->priority;
    }
    if (modulated) {
      int prevFree = v[-1].note == 0;
      u16 prevFlags = v[-1].flags;
      int prevPriority;

      free = free && prevFree;
      prevPriority = 0;
      if (!prevFree) {
        prevPriority = (prevFlags & (Voice::FLAG_LFO | Voice::FLAG_FIXED))
                           ? SND_PRIORITY_TOP
                           : v[-1].priority;
      }
      if (priority < prevPriority) {
        priority = prevPriority;
      }
    }
    if (free && !(SndEngine::s_voicesOn & mask) && !(Voice::s_keyOn & mask)) {
      found = i;
      break;
    }
    if (priority < bestPriority) {
      bestPriority = priority;
      best = i;
    }
    mask <<= 1;
  }
  if (found == -1) {
    if (bestPriority < level) {
      v = &SndEngine::s_voices[best];
      if (v->note) {
        v->note = 0;
        if (v->owner) {
          v->owner->voice = found;
          v->owner = 0;
        }
        if (v->flags & Voice::FLAG_LFO) {
          v->flags &= ~Voice::FLAG_LFO;
          SpuSetPitchLFOVoice(SpuOff, 1 << best);
        }
      }
      if (modulated && v[-1].note) {
        int prev = best - 1;

        Voice::At(prev)->note = 0;
        if (Voice::At(prev)->owner) {
          Voice::At(prev)->owner->voice = -1;
          Voice::At(prev)->owner = 0;
        }
        if (Voice::At(prev)->flags & Voice::FLAG_LFO) {
          Voice::At(prev)->flags &= ~Voice::FLAG_LFO;
          SpuSetPitchLFOVoice(SpuOff, 1 << prev);
        }
      }
      found = best;
    }
    if (found == -1) {
      goto end;
    }
  }
  voice = found;
  SndEngine::s_voicesOn |= mask;
  v = &SndEngine::s_voices[found];
  v->flags |= lfo;
  do {
    v->note = this;
    v->started = Voice::s_started++;
    v--;
  } while (--count);
end:
  return voice;
}

/* Starts a voice for a note of the bank (voice gets it, -1 when none was
 * free): its volume, pitch, reverb, sample and envelope. Returns 1 when it
 * started one. The voice's entry through a pointer (entry) and this[1]
 * through one (pair), and started = 1 set after the key-on: started then
 * outranks note for $fp (note is spilled, as the original's), and the owner
 * array's address (SndEngine::s_voices + 12) and the voice's stay in registers.
 */
s8 SlotVoice::Start(SndNote *note, int pitch, int left, int right) {
  VabHead *vab = SndEngine::s_vab;
  ProgAtr *program = &vab->programs[note->prog];
  VabTone *tone = &vab->tones[note->prog][note->tone];
  int level = tone->vol * program->mvol >> 7;
  SpuVoiceAttr attr;
  int started;
  int voiceAt;
  int again;
  u16 flags;
  u32 addr;

  int leftVolume = left * level >> 14;
  started = 0;
  voiceAt = voice;
  int rightVolume = right * level >> 14;
  /* the sample's place in SPU memory, from 8-byte units */
  addr = ((u16 *)vab->header.reserved1)[tone->vag] << 3;
  attr.volume.left = leftVolume;
  attr.volume.right = rightVolume;
  level = (SndEngine::Abs(leftVolume) + SndEngine::Abs(rightVolume)) >> 1;
  again = restarted;
  flags = note->flags;
  if (!again) {
    voiceAt = note->FindVoice(level);
  }
  voice = voiceAt;
  if (voiceAt == -1) {
    if (flags & SndNote::FLAG_LFO) {
      this[1].voice = voiceAt;
    }
  } else {
    int bit;
    int spuPitch;
    int voiceFlags;
    int reverbOn;
    int fineTune;
    u32 mask;
    Voice *entry;

    SndEngine::s_voices[voiceAt].owner = this;
    entry = &SndEngine::s_voices[voiceAt];
    entry->priority = level;
    fineTune = tone->shift;
    if (pitch < 0) {
      spuPitch = -pitch;
    } else {
      spuPitch = pitch * tone->rate / SND_SPU_RATE;
    }
    if (fineTune) {
      spuPitch = (fineTune + 30) * spuPitch >> 6;
    }
    attr.pitch = spuPitch;
    voiceFlags = entry->flags;
    reverbOn = SpuOff;
    bit = 1 << voiceAt;
    if ((tone->mode & SND_TONE_REVERB) ||
        (SndEngine::s_reverb &&
         ((flags & SndNote::FLAG_REVERB) || SndEngine::s_reverbAll))) {
      reverbOn = SpuOn;
      voiceFlags |= Voice::FLAG_REVERB;
    } else {
      voiceFlags &= ~Voice::FLAG_REVERB;
    }
    entry->flags = voiceFlags;
    SpuSetReverbVoice(reverbOn, bit);
    mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH;
    if (!again) {
      u16 start = (u16)note->start;

      if (start != 0xFFFF) {
        if (flags & SndNote::FLAG_LOOP) {
          mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH |
                 SPU_VOICE_LSAX;
          attr.loop_addr = (addr + note->loop) << 4;
        }
        addr += start << 4;
      }
      attr.addr = addr;
      mask |= SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 | SPU_VOICE_ADSR_ADSR2;
      attr.adsr1 = tone->adsr1;
      attr.adsr2 = tone->adsr2;
      if (flags & SndNote::FLAG_LFO) {
        SpuSetPitchLFOVoice(SpuOn, bit);
        SlotVoice *pair = &this[1];

        pair->voice = voiceAt - 1;
        SndEngine::s_voices[voiceAt - 1].owner = pair;
      }
    }
    attr.mask = mask;
    attr.voice = bit;
    SpuNSetVoiceAttr(voiceAt, &attr);
    if (!again) {
      SpuSetKey(SpuOn, bit);
    }
    started = 1;
    SndEngine::s_keyOff &= ~bit;
  }
  return started;
}

/* Where a sound at `at` is heard from a listener at `from` facing angle:
 * place[1] the distance, place[0] the angle to it on the ground (0 when it's
 * nearly overhead). */
void SndEngine::PlaceFrom(Vector3 *from, Vector3 *at, int angle, int *place) {
  Vector3 offset;
  Vector3 *toSound = &offset; /* the original keeps &offset in a register */
  int dx, dz;
  int len;

  toSound->vx = dx = at->vx - from->vx;
  toSound->vy = at->vy - from->vy;
  toSound->vz = dz = at->vz - from->vz;
  place[1] = toSound->Length();
  offset.vy = 0;
  len = toSound->Length();
  if (len >= 0x334) {
    int x;

    len >>= 4;
    /* x first, then z; the angle's offset subtracted after the call */
    x = (dx << 8) / len;
    place[0] = -(angle + DEGREES(90)) + ratan2((dz << 8) / len, x);
  } else {
    place[0] = 0;
  }
}

/* The table's address formed whole (la) and v added: split addresses. */
/* The volume at a distance: full up to s_nearDist, none from s_farDist. */
u8 SndEngine::VolumeAt(int dist) {
  int range = s_farDist - s_nearDist;
  int fall = 0;

  if (range) {
    if (dist > s_nearDist) {
      fall = (dist - s_nearDist) * SND_VOLUME_MAX / range;
    }
    if (fall < 0) {
      fall = 0;
    }
    if (fall > SND_VOLUME_MAX) {
      fall = SND_VOLUME_MAX;
    }
  }
  fall = SND_VOLUME_MAX - fall;
  return s_distVolume[fall];
}

/* Plays the note on two voices, panned left and right, the second a little
 * higher; returns the voices started. Only in stereo. */
int SndNote::PlayStereo(int volume, int pitch, SlotVoice *voices) {
  int started = 0;

  if (SndEngine::s_stereo == 1) {
    u8 *pans = SndEngine::s_panVolume;
    int scaled =
        volume * SndEngine::s_masterVolume * SndEngine::s_stereoVolume >> 7;

    /* the first at pan 87 of 127, the second at 17 and 5% higher */
    started = voices->Start(this, pitch, scaled * pans[SND_VOLUME_MAX - 87],
                            scaled * pans[87]);
    started += (voices[1].voice = voices[1].Start(
                    this, pitch * 1050 / 1000,
                    scaled * pans[SND_VOLUME_MAX - 17], scaled * pans[17]));
  }
  return started;
}

/* Plays with a volume and a pan (0 left, 127 right). */
int SndNote::PlayPanned(int volume, int pan, int pitch, SlotVoice *voices) {
  int scaled = volume * SndEngine::s_masterVolume;

  return voices->Start(this, pitch,
                       scaled * SndEngine::s_panVolume[SND_VOLUME_MAX - pan],
                       scaled * SndEngine::s_panVolume[pan]);
}

/* Plays the note placed in 3D (place: PlaceFrom's angle and distance): the
 * volume falls with the distance, the pan follows the angle. The scaled
 * volume goes back into volume, and the master volume is read after right's
 * first product (else the scheduler interleaves the two). */
int SndNote::Play3D(int volume, int pitch, int *place, SlotVoice *voices) {
  u8 *pans = SndEngine::s_panVolume;
  int pan;

  volume = (u32)(volume * SndEngine::VolumeAt(place[1])) >> 7;
  if (flags & FLAG_NOT_PANNED) {
    pan = SND_PAN_MIDDLE;
  } else {
    /* the angle's low 12 bits, a turn, from -DEGREES(180) */
    pan = place[0] << 20 >> 20;
    if (pan > DEGREES(90)) {
      pan = DEGREES(180) - 1 - pan;
    } else if (pan < -DEGREES(90)) {
      pan = -DEGREES(180) - pan;
    }
    pan = SND_PAN_MIDDLE - (pan >> 5);
  }
  if (SndEngine::s_panFixed) {
    pan = SndEngine::s_pan;
  }
  {
    int right = pans[SND_VOLUME_MAX - pan] * volume;
    int master = SndEngine::s_masterVolume;
    int left;

    right *= master;
    left = pans[pan] * volume * master;
    return voices->Start(this, pitch, left, right);
  }
}

/* Plays a sound's notes, placed at `at` as heard from `from`; returns
 * whether any voice started. */
int SndEngine::Play3D(u32 handle, int volume, int pitch, Vector3 *from,
                      Vector3 *at, int angle, int start, int noteFlags) {
  int started = 0;
  SoundSlot *slot = SoundSlot::Of(handle);

  if (slot) {
    int place[2];
    SndNote *note = s_notes;
    int next = slot->sound;
    int again = slot->voiceCount != 0;

    PlaceFrom(from, at, angle, place);
    do {
      SlotVoice *voices;

      note += next;
      voices = &slot->voices[started];
      voices[0].restarted = again;
      voices[1].restarted = again;
      note->start = start;
      note->flags |= noteFlags;
      started += note->Play3D(volume, pitch, place, voices);
      note->flags &= ~noteFlags;
      next = note->next;
    } while (next != SND_NOTE_END);
    slot->voiceCount = started;
  }
  return started != 0;
}

/* Plays a sound's notes: in stereo on two voices each where the note
 * asks for it, else panned; returns whether any voice started. */
int SndEngine::Play(u32 handle, int volume, int pan, int pitch, int start) {
  int started = 0;
  SoundSlot *slot = SoundSlot::Of(handle);

  if (slot) {
    SndNote *note = s_notes;
    int again = slot->voiceCount != 0;
    int next = slot->sound;

    do {
      u8 end = SND_NOTE_END; /* in the loop: kept in a register */
      SlotVoice *voices;

      note += next;
      voices = &slot->voices[started];
      voices[0].restarted = again;
      voices[1].restarted = again;
      note->start = start;
      if (note->flags & SndNote::FLAG_STEREO) {
        if (!again) {
          started += note->PlayStereo(volume, pitch, voices);
        }
      } else {
        started += note->PlayPanned(volume, pan, pitch, voices);
      }
      next = note->next;
      if (next == end) {
        break;
      }
    } while (1);
    slot->voiceCount = started;
  }
  return started != 0;
}

/* Keys off the sound's voices, and those of the notes chained after it
 * while they're marked to follow. */
void SoundSlot::KeyOff() {
  SndNote *note = SndEngine::s_notes + sound;
  int i;

  while (1) {
    u8 end = SND_NOTE_END; /* in the loop: kept in a register */

    for (i = 0; i < voiceCount; i++) {
      Voice::KeyOff(voices[i].voice);
    }
    if (!(note->flags & SndNote::FLAG_KEY_OFF_WITH_PREVIOUS)) {
      break;
    }
    if (note->next == end) {
      break;
    }
    note += note->next;
  }
}

/* The old chunk_00c: the sound slots */

int SndEngine::Stop(u32 handle) {
  int stopped = 0;
  SoundSlot *slot = SoundSlot::Of(handle);

  if (slot) {
    slot->KeyOff();
    stopped = 1;
  }
  return stopped;
}

/* Frees every sound slot. Each field's address is loaded on its own: the
 * library's arrays are small data to cc1 (-G1024, docs/libraries.md). */
int SoundSlot::FreeAll(void) {
  int i;

  Voice::StopAll();
  for (i = 0; i < SND_SLOTS; i++) {
    SndEngine::s_slots[i].Free();
  }
  return 1;
}

/* The longest of a chain of notes: each record gives the next one's
 * distance in records, SND_NOTE_END ends it; a note's length in samples at
 * its rate, in ms (28 samples a 16-byte block). */
u32 SndNote::ChainLength(int first) {
  SndNote *note = SndEngine::s_notes;
  u32 longest = 0;
  u32 len;
  int next = first;

  do {
    note += next;
    len = (u32)(note->length * 28000) / note->Rate();
    if (longest < len) {
      longest = len;
    }
    next = note->next;
  } while (next != SND_NOTE_END);
  return longest;
}

void SndEngine::SetFixedVoice(u32 handle) {
  SoundSlot *slot = SoundSlot::Of(handle);

  if (slot) {
    Voice::s_fixed = slot->voices[1].voice;
  }
}

/* Whether a sound's slot still has voices; an emitter keeps its
 * SndEmitter::FLAG_PLAYING while it does (SndEmitter::Frame). */
int SndEngine::IsPlaying(u32 handle) {
  int playing = 0;
  SoundSlot *slot = SoundSlot::Of(handle);

  if (slot) {
    playing = slot->voiceCount != 0;
  }
  return playing;
}

/* Frees the slots whose voices have all stopped (unless kept) and returns
 * the first free one, or -1. The slot is a pointer of its own, stepped
 * before the index: its fields' pointers are then stepped in the
 * original's order. */
int SoundSlot::Collect(int unused) {
  int freeSlot = -1;
  int i;
  int j;
  int all;
  SoundSlot *slot;

  slot = SndEngine::s_slots;
  for (i = 0; i < SND_SLOTS; slot++, i++) {
    if (!(slot->flags & SND_SLOT_KEEP)) {
      SlotVoice *v = slot->voices;

      all = -1;
      for (j = 0; j < slot->voiceCount; j++, v++) {
        all &= v->voice;
      }
      if (all == -1) {
        slot->Free();
      }
      if (slot->sound == -1) {
        freeSlot = i;
        break;
      }
    }
  }
  return freeSlot;
}

/* Frees the voices that stopped (not in playing), and the sounds left
 * with none. As SoundSlot::Collect, the slot is stepped before the index. */
void Voice::Collect(int playing) {
  int i;
  SoundSlot *slot = SndEngine::s_slots;

  for (i = 0; i < SND_SLOTS; slot++, i++) {
    SlotVoice *sv = slot->voices;
    int all = -1;

    if (slot->voiceCount != 0) {
      int j;

      for (j = 0; j < slot->voiceCount; sv++, j++) {
        int voice = sv->voice;

        if (voice != -1 && !((playing >> voice) & 1)) {
          At(voice)->note = 0;
          if (At(voice)->owner) {
            At(voice)->owner->voice = -1;
            At(voice)->owner = 0;
          }
          if (At(voice)->flags & FLAG_LFO) {
            At(voice)->flags &= ~FLAG_LFO;
            SpuSetPitchLFOVoice(SpuOff, 1 << voice);
          }
        }
        all &= sv->voice;
      }
    }
    if (all == -1) {
      slot->Free();
    }
  }
}

/* The slot of a sound handle, or 0 if the sound is gone. */
SoundSlot *SoundSlot::Of(u32 handle) {
  SoundSlot *found = 0;
  SoundSlot *slot;

  if (handle != (u32)-1) {
    slot = &SndEngine::s_slots[handle & SND_SOUND_SLOT_MASK];
    if (slot->serial == handle >> SND_SOUND_SERIAL_SHIFT && slot->sound != -1) {
      found = slot;
    }
  }
  return found;
}

/* Starts a sound in a free slot; returns its handle, or -1. sound is passed
 * on: the original leaves $a0 as it is. */
int SndEngine::Start(int sound) {
  int handle = -1;
  SoundSlot *slot;

  if (sound != -1) {
    handle = SoundSlot::Collect(sound);
    if (handle != -1) {
      slot = &s_slots[handle];
      // A workaround: the slot's address through an asm, so alias.c doesn't
      // trace it to s_slots in sched1 (its stores then conflict with no
      // load and go first, group D40)
      OPAQUE(slot);
      handle &= SND_SOUND_SLOT_MASK;
      handle |= (sound & SND_SOUND_ID_MASK) << SND_SOUND_ID_SHIFT;
      // Workarounds: the serial number's and the flags' loads pinned to the
      // original's $a2 and $v0; pinned sets aren't raised in sched1 and float
      // up to the first loop note's barrier, after the handle's low bits and
      // before the slot's stores; the second keeps those two stores before the
      // rest (group D40). Without the pins and the empty loops the closest
      // form (the serial and the flags read into plain locals first, the
      // stores in this order) is 13 of 40 instructions off: the flags' load
      // sinks below the stores and the serial takes $a0 (2026-12-31).
      do {
      } while (0);
      {
        register int serial asm("$6") = s_slotSerial;
        register int flags asm("$2") = slot->flags;

        slot->sound = sound;
        slot->voiceCount = 0;
        do {
        } while (0);
        handle |= serial << SND_SOUND_SERIAL_SHIFT;
        slot->serial = serial;
        serial = (serial + 1) & 0xFFFF;
        slot->flags = flags | SND_SLOT_KEEP;
        s_slotSerial = serial;
      }
    }
  }
  return handle;
}

/* The sound engine's .sbss (0x800C9F48): the old chunk_00's, 00b's and 00c's
 * words interleave, so they are one file's, defined here after its code (the
 * listener after it reads none of them), in sound.h's order (docs/data_map.md,
 * ".bss"; cc1 writes them in the reverse of their declarations' order). The
 * voices and the slots are on 8: the word after s_voicesPlaying is the slots'
 * alignment. */
int SndEngine::s_voicesOn, SndEngine::s_slotSerial, SndEngine::s_voicesReserved,
    SndEngine::s_keyOff;
s8 SndEngine::s_keyStatus[SND_VOICES];
Voice SndEngine::s_voices[SND_VOICES];
int SndEngine::s_voicesPlaying;
SoundSlot SndEngine::s_slots[SND_SLOTS];

/* The engine's globals, this file's .data (0x800C46F0, where $gp points): at
 * the end, after the functions that read them through sound.h's declarations.
 * SndEngine::s_unused isn't read. */
Dir *SndEngine::s_bank = 0;
u8 *SndEngine::s_panVolume = 0;
int SndEngine::s_output = 1;
int SndEngine::s_spuState = 0;
int SndEngine::s_stereo = 1;
int SndEngine::s_stereoVolume = SND_VOLUME_MAX;
int SndEngine::s_masterVolume = SND_VOLUME_MAX;
int SndEngine::s_nearDist = 1;
int SndEngine::s_farDist = 1;
int SndEngine::s_baseNearDist = 1;
int SndEngine::s_baseFarDist = 1;
int SndEngine::s_panFixed = 0;
int SndEngine::s_pan = SND_PAN_MIDDLE;
int Voice::s_fixed = -1;
SndNote *SndEngine::s_notesCopy = 0;
Dir *Dir::s_dir = 0;
int SndEngine::s_unused = 0;
VabHead *SndEngine::s_vab = 0;
int Voice::s_keyOn = 0;
s8 Voice::s_keyUnused = 0;
s8 SndEngine::s_reverb = 0;
s8 SndEngine::s_reverbAll = 0;
int SndEngine::s_reverbUnused = 0;
SndNote *SndEngine::s_notes = 0;
int Voice::s_count = SND_VOICES;
int Voice::s_started = 0;
u8 SndEngine::s_panMono[0x80] = {
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
    0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F,
};
u8 SndEngine::s_panStereo[0x80] = {
    0x80, 0x7F, 0x7E, 0x7D, 0x7D, 0x7C, 0x7B, 0x7B, 0x7A, 0x79, 0x79, 0x78,
    0x77, 0x77, 0x76, 0x76, 0x75, 0x74, 0x74, 0x73, 0x72, 0x72, 0x71, 0x71,
    0x70, 0x6F, 0x6F, 0x6E, 0x6E, 0x6D, 0x6C, 0x6C, 0x6B, 0x6B, 0x6A, 0x69,
    0x69, 0x68, 0x68, 0x67, 0x67, 0x66, 0x66, 0x65, 0x64, 0x64, 0x63, 0x63,
    0x62, 0x62, 0x61, 0x61, 0x60, 0x60, 0x5F, 0x5F, 0x5E, 0x5E, 0x5D, 0x5D,
    0x5C, 0x5C, 0x5B, 0x5B, 0x5A, 0x57, 0x54, 0x50, 0x4D, 0x4B, 0x48, 0x45,
    0x42, 0x40, 0x3E, 0x3B, 0x39, 0x37, 0x35, 0x33, 0x31, 0x2F, 0x2D, 0x2C,
    0x2A, 0x28, 0x27, 0x26, 0x24, 0x23, 0x21, 0x20, 0x1F, 0x1E, 0x1D, 0x1C,
    0x1B, 0x1A, 0x19, 0x18, 0x17, 0x16, 0x15, 0x14, 0x13, 0x13, 0x12, 0x11,
    0x11, 0x10, 0x0F, 0x0F, 0x0E, 0x0E, 0x0D, 0x0D, 0x0C, 0x0C, 0x0B, 0x0B,
    0x0A, 0x0A, 0x0A, 0x09, 0x09, 0x09, 0x08, 0x00,
};
u8 SndEngine::s_distVolume[0x80] = {
    0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
    0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x02, 0x03,
    0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x04, 0x04, 0x04, 0x04, 0x04,
    0x04, 0x05, 0x05, 0x05, 0x05, 0x05, 0x06, 0x06, 0x06, 0x06, 0x06, 0x07,
    0x07, 0x07, 0x08, 0x08, 0x08, 0x08, 0x09, 0x09, 0x09, 0x0A, 0x0A, 0x0B,
    0x0B, 0x0B, 0x0C, 0x0C, 0x0D, 0x0D, 0x0E, 0x0E, 0x0F, 0x0F, 0x10, 0x11,
    0x11, 0x12, 0x13, 0x13, 0x14, 0x15, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A,
    0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x23, 0x24, 0x25, 0x27, 0x28,
    0x29, 0x2B, 0x2D, 0x2E, 0x30, 0x32, 0x34, 0x35, 0x37, 0x3A, 0x3C, 0x3E,
    0x40, 0x42, 0x45, 0x47, 0x4A, 0x4D, 0x50, 0x53, 0x56, 0x59, 0x5C, 0x5F,
    0x63, 0x67, 0x6A, 0x6E, 0x72, 0x77, 0x7B, 0x7F,
};
