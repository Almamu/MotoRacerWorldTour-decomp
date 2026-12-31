#include "common.h"
// sfx.h before bikesound.h: GCC writes the file's .sbss in the order its
// globals were first declared, and the original has sfx.h's first
#include "langimg/sfx.h"

#include "langimg/bikesound.h"
#include "langimg/cdaudio.h"
#include "langimg/gamestate.h"
#include "langimg/motobase.h"
#include "langimg/replay.h"
#include "langimg/scenesound.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include <stdlib.h>

/* The sound entries' classes and their manager
 * (docs/matching/issue-47-langimg-chunk46.md) */

// sfx.h's and bikesound.h's: commons (-fconserve-space), the static
// initializer building the objects in this order (the sound world, then the
// bikes' sounds); in .sbss in psylink's order of their names (maspsx_plus.py,
// "Commons"), gSndWorld (over SBSS_MAX bytes) in .bss (0x800D11D0-0x800D2ED0)
int Sfx::s_kind;
int Sfx::s_track;
SndWorld gSndWorld;
BikeSounds gSfxMotoSounds[RACE_MAX_ENTRIES];
int Sfx::s_raceBike;

extern short gBikeSurfaceSoundsSpeed[8], gBikeSurfaceSoundsMotocross[8],
    gBikeSurfaceSounds[12];

BikeSound::BikeSound() { Setup(); }

void BikeSound::Setup() {
  m_voice = -1;
  Reset();
}

void BikeSound::Reset() {
  m_groundTime = 0;
  m_lastSurface = 0;
  m_surface = 0;
  Stop();
}

void BikeSound::Stop() {
  if (m_voice != -1) {
    gSndWorld.Stop(m_voice);
    m_voice = -1;
  }
}

// The voices' bank through a second name for its address (gSndWorldB: with one
// name CSE shares the address with Sfx::StopVoice's inlined gSndWorld and
// keeps the first call's high half in $s1 for the later ones (61 of 121 off),
// which pushes the saved registers one along; the file's -G5956 doesn't make
// the 0x1D00 bytes small, and -G8192 changes Stop's and others' order). The
// entry read once after the three arms (with it read in each arm, the scheduler
// kept that load ahead of the speed's sign, which then took a register the
// original leaves free), the speed's absolute value a variable of its own, and
// the -1 in a local kept in $s0 for the second test.
extern SndWorld gSndWorldB asm("gSndWorld");
/* The rolling sound: by the surface under the rear wheel
 * (MotoBase::RearSurface; the table by the race's kind), its volume from the
 * speed. */
void BikeSound::Update(RaceEntry *entry) {
  MotoBase *bike = entry->m_bike;
  short *sounds;
  int sound;
  int speed;
  int vol;
  int none;
  int absSpeed;
  s8 surface;

  if (bike->m_onGround) {
    m_groundTime = gTimer.m_now.m_t;
  }
  m_lastSurface = m_surface;
  {
    int rearSurface = bike->RearSurface();

    m_surface = rearSurface;
    speed = bike->m_forwardSpeed;
    surface = rearSurface;
    if (Sfx::s_kind != Race::TRACK_SPEED) {
      sounds = gBikeSurfaceSounds;
      if (Sfx::s_kind == Race::TRACK_MOTOCROSS) {
        sounds = gBikeSurfaceSoundsMotocross;
      }
    } else {
      sounds = gBikeSurfaceSoundsSpeed;
    }
    sound = sounds[surface];
  }
  absSpeed = (speed ^ (speed >> 31)) - (speed >> 31);
  if (absSpeed > 0) {
    if (absSpeed > KMH(72) - 1) {
      vol = SFX_VOLUME_MAX;
    } else {
      vol = absSpeed * SFX_VOLUME_MAX / KMH(72);
    }
  } else {
    vol = 0;
  }
  none = -1; // no sound (Sfx::SOUND_NONE), and no voice
  if (vol && sound != none && !entry->m_crashing) {
    if ((s8)m_lastSurface != surface) {
      Sfx::StopVoice(&m_voice);
    }
    if (m_voice == none) {
      int voice = gSndWorldB.Play(sound, 0);

      m_voice = voice;
      gSndWorldB.Restart(voice);
    }
    gSndWorldB.SetVolume(m_voice, vol);
  } else {
    Sfx::StopVoice(&m_voice);
  }
}

void BikeSoundB::Setup() {
  BikeSound::Setup();
  m_voices[0] = -1;
  m_voices[VOICE_ENGINE] = -1;
  m_voices[VOICE_RUMBLE] = -1;
  m_voices[VOICE_SKID] = -1;
  Reset();
}

void BikeSoundB::Reset() {
  BikeSound::Reset();
  m_lastMode = 1;
  m_pitchAdd = 0;
  m_rumbleTime = 0;
  m_rumbleOn = 0;
  Stop();
}

void BikeSoundB::Stop() {
  BikeSound::Stop();
  Sfx::StopVoice(&m_voices[0]);
  Sfx::StopVoice(&m_voices[VOICE_ENGINE]);
  Sfx::StopVoice(&m_voices[VOICE_RUMBLE]);
  Sfx::StopVoice(&m_voices[VOICE_SKID]);
}

// The second kind's sounds by surface
extern short gBikeSoundBSurfaceSounds[16];

// The curves as if/else (each arm's shift straight into the variable, as the
// original's; as a ?: the shift is distributed into a temporary, then copied),
// the game's mode read into a local before the second curve, the shifted slip a
// variable of its own, and the surface's table indexed with the index first.
/* The second kind's sound: the engine's (from the base's), its pitch and volume
 * from the engine's speed against the gear's, a rumble toggled at random, and
 * the skid's by the wheel's slip. */
void BikeSoundB::Update(RaceEntry *entry) {
  MotoBase *bike;
  int revs;
  int speed;
  s8 throttleHeld, throttleOn, braking;
  int wheelSpeed;
  Vector3 pos, velocity;
  int surface;
  int slip, mode, revvingOnBrake, idleRevs, vol, lowPitch, highPitch, pitch,
      loopStart;
  int curveKnee;
  int skid;
  int kind;
  int curvedRevs; // the curved revs again, for the comparisons (the
                  // original's copy in $a2)

  BikeSound::Update(entry);
  bike = entry->m_bike;
  revs = bike->m_revs;
  speed = bike->m_forwardSpeed;
  throttleHeld = bike->m_throttleHeld;
  throttleOn = bike->m_throttleOn;
  braking = bike->m_braking;
  wheelSpeed = bike->m_wheelSpeed;
  pos = bike->m_pos;
  velocity = bike->m_baseVelocity;
  surface = (s8)m_surface;
  if (speed < 0) {
    speed = 0;
  }
  slip = wheelSpeed - speed;
  mode = MODE_SILENT;
  if (slip < 0) {
    slip = 0;
  }
  // the revs curved: scaled down below 0.7, squared above
  curveKnee = REVS(0.7);
  if (revs < curveKnee) {
    revs = revs * curveKnee >> 12;
  } else {
    revs = revs * revs >> 12;
  }
  revvingOnBrake = 0;
  if (speed < 0x28 && braking) { // 0x28: about 0.01 m/s, standing
    revvingOnBrake = throttleOn != 0;
  }
  if (revs < 0) {
    revs = 0;
  }
  if (entry->m_crashing) {
    revs = 0;
    slip = 0;
  }
  kind = Sfx::s_kind;
  idleRevs = bike->m_idleRevs + 0x98;
  if (idleRevs < curveKnee) {
    idleRevs = idleRevs * curveKnee >> 12;
  } else {
    idleRevs = idleRevs * idleRevs >> 12;
  }
  curvedRevs = revs;
  // half the volume at idle, rising to full over 81 above it
  if (idleRevs < curvedRevs) {
    if (curvedRevs < idleRevs + 0x51) {
      vol = ((curvedRevs - idleRevs) << 6) / 81 + SFX_VOLUME_MAX / 2;
    } else {
      vol = SFX_VOLUME_MAX;
    }
  } else {
    vol = SFX_VOLUME_MAX / 2;
  }
  // the engine's pitch range, by the race's kind and bike
  lowPitch = FIXED(0.4);
  if (kind == Race::TRACK_DRAGSTER) {
    highPitch = FIXED(2.6);
  } else {
    lowPitch = FIXED(0.35);
    if (!Sfx::s_raceBike) {
      lowPitch = FIXED(0.4);
      highPitch = FIXED(1.9);
    } else {
      highPitch = FIXED(2);
    }
  }
  if (curvedRevs > 0) {
    if (revs < REVS(1.0)) {
      pitch = lowPitch + (highPitch - lowPitch) * curvedRevs / REVS(1.0);
    } else {
      pitch = highPitch;
    }
  } else {
    pitch = lowPitch;
  }
  if (!vol) {
    Sfx::StopVoice(&m_voices[VOICE_ENGINE]);
    Sfx::StopVoice(&m_voices[VOICE_RUMBLE]);
  } else {
    int now;

    if ((throttleHeld && !braking) || revvingOnBrake) {
      mode = MODE_PULLING;
    } else {
      mode = MODE_COASTING;
    }
    loopStart = gSndWorld.NoteLoop(Sfx::SOUND_ACCEL);
    if (m_voices[VOICE_ENGINE] == -1) {
      // SndWorld::SETUP_LFO (0x100) for the player's bike
      int flags = (bike->m_human != 0) << 8;
      int voice = gSndWorld.Play(Sfx::SOUND_ACCEL, flags);

      m_voices[VOICE_ENGINE] = voice;
      gSndWorld.SetLoop(voice, loopStart);
      gSndWorld.Restart(m_voices[VOICE_ENGINE]);
      if (flags) {
        voice =
            gSndWorld.PlayPaired(Sfx::SOUND_LFO, SndWorld::SETUP_FIXED_VOICE,
                                 m_voices[VOICE_ENGINE]);
        m_voices[VOICE_RUMBLE] = voice;
        gSndWorld.Restart(voice);
      }
    }
    now = gTimer.m_now.m_t;
    if ((u32)m_rumbleTime < (u32)now) {
      // the rumble on for 0.5 to 1 s or off for 4 to 10 s, at random;
      // the range is set in each arm (a variable set twice: its constant stays
      // in a saved register across rand(), as the original's)
      int duration, range;

      if (m_rumbleOn ^= 1) {
        range = SECONDS(0.5);
        duration = rand() % range;
        mode = MODE_PULLING;
        duration += SECONDS(0.5);
      } else {
        range = SECONDS(6);
        duration = rand() % range;
        mode = MODE_PULLING;
        duration += SECONDS(4);
      }
      m_rumbleTime = now + duration;
    }
    // the rumble's pitch: 1.0 when on, 0 off
    gSndWorld.SetPitch(m_voices[VOICE_RUMBLE], m_rumbleOn * FIXED(1));
    gSndWorld.SetVolumePitch(m_voices[VOICE_ENGINE], vol, pitch + m_pitchAdd);
  }
  skid = slip >> 4;
  m_lastMode = mode;
  if (skid > 0) {
    if (skid < FIXED(0.8)) {
      vol = skid * SFX_VOLUME_MAX / FIXED(0.8);
    } else {
      vol = SFX_VOLUME_MAX;
    }
  } else {
    vol = 0;
  }
  // the skid's pitch, from 1.35 down to 1.2
  if (skid > 0) {
    if (skid < FIXED(0.5)) {
      pitch = (FIXED(1.2) - FIXED(1.35)) * skid / FIXED(0.5) + FIXED(1.35);
    } else {
      pitch = FIXED(1.2);
    }
  } else {
    pitch = FIXED(1.35);
  }
  if (vol && !entry->m_crashing) {
    int skidSound = gBikeSoundBSurfaceSounds[surface];

    if ((s8)m_lastSurface != surface) {
      Sfx::StopVoice(&m_voices[VOICE_SKID]);
      if (skidSound == Sfx::SOUND_BRAKE1) {
        int voice = gSndWorld.Play(Sfx::SOUND_CRISS, 0);

        gSndWorld.SetVolume(voice, SFX_VOLUME_MAX);
        gSndWorld.Restart(voice);
      }
    }
    if (m_voices[VOICE_SKID] == -1) {
      int voice = gSndWorld.Play(skidSound, 0);

      m_voices[VOICE_SKID] = voice;
      gSndWorld.Restart(voice);
    }
    gSndWorld.SetVolumePitch(m_voices[VOICE_SKID], vol, pitch);
  } else {
    Sfx::StopVoice(&m_voices[VOICE_SKID]);
  }
}

void BikeSoundA::Setup() {
  BikeSound::Setup();
  m_voices[VOICE_IDLE] = -1;
  m_voices[VOICE_ACCEL] = -1;
  m_voices[VOICE_DECEL] = -1;
  m_voices[VOICE_FREEWHEEL] = -1;
  m_voices[VOICE_UNUSED] = -1;
  m_unused28 = 0;
  m_lastOnGround = MotoBase::GROUND_BOTH;
  m_lastVy = 0;
  m_unused2A = 0;
  m_decelLength = 0;
  m_sampleNext[NEXT_LOW] = 0;
  m_sampleNext[NEXT_SHIFT] = 0;
  m_sampleNext[NEXT_HIGH] = 0;
  m_sampleNext[NEXT_LANDING] = 0;
  m_sampleNext[NEXT_DECEL] = 0;
  m_sampleNext[NEXT_FREEWHEEL] = 0;
}

void BikeSoundA::Reset() {
  BikeSound::Reset();
  Stop();
}

void BikeSoundA::Stop() {
  BikeSound::Stop();
  Sfx::StopVoice(&m_voices[VOICE_IDLE]);
  Sfx::StopVoice(&m_voices[VOICE_ACCEL]);
  Sfx::StopVoice(&m_voices[VOICE_DECEL]);
  Sfx::StopVoice(&m_voices[VOICE_FREEWHEEL]);
  Sfx::StopVoice(&m_voices[VOICE_UNUSED]);
}

// A list of loop starts (with BikeSoundSet, the layout of this file's
// gBikeSoundSets, read only here): each time its sound starts, the next one is
// where it loops from (SndWorld::SetLoop)
struct SampleList {
  int *m_samples;
  int m_count; // how many

  inline int Next(s8 *next);
};
// The first kind's loop starts for a race kind and bike: the accel sound's
// (low revs, high revs, on a shift, landing), the decel's and the free
// wheel's
// gBikeSoundSets' rows (BikeSoundSet::SET_*) and the bikes in each
// (gGameState.m_bike)
#define BIKE_SOUND_SETS 4
#define BIKE_SOUND_BIKES 2

struct BikeSoundSet {
  // The sets' rows (gBikeSoundSets' first index), by the race's kind
  enum { SET_MOTOCROSS, SET_SUPERCROSS, SET_FREESTYLE, SET_OTHER };

  SampleList m_low;       // below REVS(0.3)
  SampleList m_high;      // above
  SampleList m_shift;     // on a shift
  SampleList m_landing;   // landing
  SampleList m_decel;     // the decel sound's (off the throttle)
  SampleList m_freeWheel; // the free wheel's (in the air)
};
// The sets by race kind (motocross, supercross, freestyle, the others; the
// bikes share the last two) and bike (gGameState.m_bike)
extern BikeSoundSet gBikeSoundSets[BIKE_SOUND_SETS][BIKE_SOUND_BIKES];

// A list's next sample (-1 when empty), the index stepped round
inline int SampleList::Next(s8 *next) {
  int sample = -1;

  if (m_count) {
    int i = *next;

    sample = m_samples[i];
    i++;
    if (m_count == i) {
      i = 0;
    }
    *next = i;
  }
  return sample;
}

/* The first kind's sound: the rolling sound (the base's), a landing's, the
 * accel sound's samples by gear and revs, the decel's, the free wheel's and
 * the idle's. */
void BikeSoundA::Update(RaceEntry *entry) {
  MotoBase *bike;
  int onGround, throttleHeld, revs, speed, shift, bikeIndex, accel;
  int idle, decel, freeWheel;
  Vector3 pos, velocity;
  BikeSoundSet *set;
  int setIndex;

  BikeSound::Update(entry);
  bike = entry->m_bike;
  {
    s8 lastGear = bike->m_lastGearShown;
    s8 gear = bike->m_gearShown;

    onGround = bike->m_onGround;

    throttleHeld = bike->m_throttleHeld;
    revs = bike->m_revs;
    speed = bike->m_forwardSpeed;
    pos = bike->m_pos;
    velocity = bike->m_baseVelocity;
    if (speed < 0) {
      speed = 0;
    }
    shift = 0;
    if (lastGear != gear) {
      shift = gear != 0;
    }
  }
  if (!m_lastOnGround && onGround) {
    int fallSpeed = velocity.vy >> 8;
    int vol;
    int voice;

    fallSpeed = (fallSpeed ^ (fallSpeed >> 31)) - (fallSpeed >> 31);
    if (fallSpeed > 0) {
      if (fallSpeed < 0x80) {
        vol = fallSpeed * SFX_VOLUME_MAX / 128;
      } else {
        vol = SFX_VOLUME_MAX;
      }
    } else {
      vol = 0;
    }
    voice = gSndWorld.Play(Sfx::SOUND_LAND1, 0);
    gSndWorld.SetVolume(voice, vol);
    gSndWorld.Restart(voice);
  }
  if (Sfx::s_kind != Race::TRACK_MOTOCROSS) {
    if (Sfx::s_kind != Race::TRACK_SUPERCROSS) {
      setIndex = BikeSoundSet::SET_OTHER;
      if (Sfx::s_kind == Race::TRACK_FREESTYLE) {
        setIndex = BikeSoundSet::SET_FREESTYLE;
      }
    } else {
      setIndex = BikeSoundSet::SET_SUPERCROSS;
    }
  } else {
    setIndex = BikeSoundSet::SET_MOTOCROSS;
  }
  accel = 0;
  bikeIndex = gGameState.m_bike;
  idle = 0;
  decel = 0;
  freeWheel = 0;
  set = &gBikeSoundSets[setIndex][bikeIndex];
  // 0x98: a little above the idle revs
  if ((revs < bike->m_idleRevs + 0x98 && !throttleHeld) || entry->m_crashing) {
    idle = 1;
  } else if ((u32)(gTimer.m_now.m_t - m_gripTime) >= SECONDS(0.051) &&
             !onGround) {
    freeWheel = 1;
  } else if (throttleHeld) {
    accel = 1;
  } else {
    decel = 1;
  }
  if (!accel) {
    Sfx::StopVoice(&m_voices[VOICE_ACCEL]);
  } else {
    int pitch;

    if (shift || !m_lastOnGround) {
      Sfx::StopVoice(&m_voices[VOICE_ACCEL]);
    }
    if (m_voices[VOICE_ACCEL] == -1) {
      int sample;
      int voice;
      SampleList *list;
      s8 *next;

      // A workaround: in a do { } while (0), sample then outranks the sound
      // table's address for $s1
      // (docs/decomp.md, "Steering that stays")
      do {
        sample = -1;
      } while (0);
      if (!m_lastOnGround) {
        list = &set->m_landing;
        next = &m_sampleNext[NEXT_LANDING];
      } else if (shift) {
        list = &set->m_shift;
        next = &m_sampleNext[NEXT_SHIFT];
      } else if (revs < REVS(0.3)) {
        list = &set->m_low;
        next = &m_sampleNext[NEXT_LOW];
      } else {
        list = &set->m_high;
        next = &m_sampleNext[NEXT_HIGH];
      }
      if (list->m_count) {
        int i = *next;

        sample = list->m_samples[i];
        i++;
        if (i == list->m_count) {
          i = 0;
        }
        *next = i;
      }
      voice = gSndWorld.Play(Sfx::SOUND_ACCEL, 0);
      m_voices[VOICE_ACCEL] = voice;
      if (sample != -1) {
        gSndWorld.SetLoop(voice, sample);
      }
      gSndWorld.Restart(m_voices[VOICE_ACCEL]);
    }
    // the pitch by the revs: 0.75 to 1.2 for the first bike, to 1.0 for the
    // second; trial's stays 1.0
    pitch = FIXED(1);
    if (Sfx::s_kind != Race::TRACK_TRIAL) {
      if (revs > 0) {
        if (revs >= REVS(1.0)) {
          if (!bikeIndex) {
            pitch = FIXED(1.2);
          }
        } else if (!bikeIndex) {
          pitch = revs * FIXED(0.45) / REVS(1.0) + FIXED(0.75);
        } else {
          pitch = revs / 4 + FIXED(0.75);
        }
      } else {
        pitch = FIXED(0.75);
      }
    }
    gSndWorld.SetPitch(m_voices[VOICE_ACCEL], pitch);
  }
  if (!freeWheel) {
    Sfx::StopVoice(&m_voices[VOICE_FREEWHEEL]);
  } else if (m_voices[VOICE_FREEWHEEL] == -1) {
    int sample = set->m_freeWheel.Next(&m_sampleNext[NEXT_FREEWHEEL]);
    int voice = gSndWorld.Play(Sfx::SOUND_FREEWHEEL, 0);

    m_voices[VOICE_FREEWHEEL] = voice;
    if (sample != -1) {
      gSndWorld.SetLoop(voice, sample);
    }
    gSndWorld.Restart(m_voices[VOICE_FREEWHEEL]);
  }
  if (!decel) {
    Sfx::StopVoice(&m_voices[VOICE_DECEL]);
  } else {
    if (m_voices[VOICE_DECEL] == -1) {
      int sample = set->m_decel.Next(&m_sampleNext[NEXT_DECEL]);
      int voice;

      m_decelLength = gSndWorld.NoteLength(Sfx::SOUND_DECEL) - SECONDS(1);
      voice = gSndWorld.Play(Sfx::SOUND_DECEL, 0);
      m_voices[VOICE_DECEL] = voice;
      if (sample != -1) {
        gSndWorld.SetLoop(voice, sample);
      }
      gSndWorld.Restart(m_voices[VOICE_DECEL]);
      m_decelStart = gTimer.m_now.m_t;
    }
    if (m_voices[VOICE_DECEL] != -1 &&
        (u32)m_decelLength < (u32)(gTimer.m_now.m_t - m_decelStart)) {
      idle = 1;
    }
  }
  if (!idle) {
    Sfx::StopVoice(&m_voices[VOICE_IDLE]);
  } else if (m_voices[VOICE_IDLE] == -1) {
    int voice = gSndWorld.Play(Sfx::SOUND_IDLE, 0);

    m_voices[VOICE_IDLE] = voice;
    gSndWorld.Restart(voice);
  }
  m_lastOnGround = onGround;
  m_lastVy = velocity.vy;
}

void BikeSounds::Setup() {
  m_a.Setup();
  m_b.Setup();
  m_lastOnGround = 1;
  m_slideVoice = -1;
}

void BikeSounds::Stop() {
  m_a.Stop();
  m_b.Stop();
  if (m_slideVoice != -1) {
    gSndWorld.Stop(m_slideVoice);
    m_slideVoice = -1;
  }
}

void BikeSounds::Reset() {
  m_a.Reset();
  m_b.Reset();
}

/* The file's .data (0x800C7F94): a header's colours nothing reads, then the
 * bikes' loop starts, each list named by its set (race kind and bike, as
 * BikeSoundA::Update picks it) and its sound; then the sets
 * (gBikeSoundSets) and the sounds by the rear wheel's surface. */
static int sColours[4] UNUSED = {0xFF4040, 0x4040FF, 0x40FF40, 0xA0A0A0};
// Two rows of seven, nothing reads them (0x1333 is the first bike's highest
// engine pitch in BikeSoundA::Update, 0x79 and 0x800 are in both)
static int sUnreadEngineParams[2][7] UNUSED = {
    {0x599, 0x14CC, 0x400, 0x1333, 0x79, 0x800, 0x0},
    {0x333, 0x2666, 0x333, 0x1CCC, 0x79, 0x800, 0x0}};
int gMotocrossBike0LowLoops[1] = {0};
int gMotocrossBike0HighLoops[2] = {365, 750};
int gMotocrossBike0ShiftLoops[2] = {748, 1528};
int gMotocrossBike0LandingLoops[2] = {365, 750};
int gMotocrossBike0DecelLoops[5] = {0, 192, 328, 972, 1649};
int gMotocrossBike0FreeWheelLoops[4] = {0, 139, 241, 483};
int gMotocrossBike1LowLoops[1] = {0};
int gMotocrossBike1HighLoops[1] = {0};
int gMotocrossBike1ShiftLoops[2] = {315, 1009};
int gMotocrossBike1LandingLoops[2] = {315, 1009};
int gMotocrossBike1DecelLoops[3] = {0, 157, 386};
int gMotocrossBike1FreeWheelLoops[3] = {0, 88, 194};
int gSupercrossBike0LowLoops[1] = {0};
int gSupercrossBike0HighLoops[4] = {1861, 2293, 2772, 3420};
int gSupercrossBike0ShiftLoops[5] = {477, 780, 1289, 4569, 5331};
int gSupercrossBike0LandingLoops[3] = {3643, 6084, 4078};
int gSupercrossBike0DecelLoops[5] = {0, 192, 328, 972, 1649};
int gSupercrossBike0FreeWheelLoops[5] = {0, 139, 241, 483, 757};
int gSupercrossBike1LowLoops[2] = {0, 3516};
int gSupercrossBike1HighLoops[6] = {3516, 6017, 6829, 6829, 7528, 9011};
int gSupercrossBike1ShiftLoops[5] = {310, 1066, 1603, 2483, 4455};
int gSupercrossBike1LandingLoops[4] = {8410, 10068, 6863, 6017};
int gSupercrossBike1DecelLoops[3] = {0, 157, 386};
int gSupercrossBike1FreeWheelLoops[3] = {0, 88, 194};
int gFreestyleLowLoops[1] = {0};
int gFreestyleHighLoops[2] = {760, 1228};
int gFreestyleShiftLoops[2] = {760, 1228};
int gFreestyleLandingLoops[2] = {760, 1228};
int gFreestyleDecelLoops[3] = {0, 201, 323};
int gFreestyleFreeWheelLoops[2] = {0, 83};
int gDefaultLowLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultHighLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultShiftLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultLandingLoops[6] = {0, 101, 145, 250, 282, 388};
int gDefaultDecelLoops[1] = {0};
int gDefaultFreeWheelLoops[6] = {0, 101, 145, 250, 282, 388};
BikeSoundSet gBikeSoundSets[BIKE_SOUND_SETS][BIKE_SOUND_BIKES] = {
    {{{gMotocrossBike0LowLoops, 1},
      {gMotocrossBike0HighLoops, 2},
      {gMotocrossBike0ShiftLoops, 2},
      {gMotocrossBike0LandingLoops, 2},
      {gMotocrossBike0DecelLoops, 5},
      {gMotocrossBike0FreeWheelLoops, 4}},
     {{gMotocrossBike1LowLoops, 1},
      {gMotocrossBike1HighLoops, 1},
      {gMotocrossBike1ShiftLoops, 2},
      {gMotocrossBike1LandingLoops, 2},
      {gMotocrossBike1DecelLoops, 3},
      {gMotocrossBike1FreeWheelLoops, 3}}},
    {{{gSupercrossBike0LowLoops, 1},
      {gSupercrossBike0HighLoops, 4},
      {gSupercrossBike0ShiftLoops, 5},
      {gSupercrossBike0LandingLoops, 3},
      {gSupercrossBike0DecelLoops, 5},
      {gSupercrossBike0FreeWheelLoops, 5}},
     {{gSupercrossBike1LowLoops, 2},
      {gSupercrossBike1HighLoops, 6},
      {gSupercrossBike1ShiftLoops, 5},
      {gSupercrossBike1LandingLoops, 4},
      {gSupercrossBike1DecelLoops, 3},
      {gSupercrossBike1FreeWheelLoops, 3}}},
    {{{gFreestyleLowLoops, 1},
      {gFreestyleHighLoops, 2},
      {gFreestyleShiftLoops, 2},
      {gFreestyleLandingLoops, 2},
      {gFreestyleDecelLoops, 3},
      {gFreestyleFreeWheelLoops, 2}},
     {{gFreestyleLowLoops, 1},
      {gFreestyleHighLoops, 2},
      {gFreestyleShiftLoops, 2},
      {gFreestyleLandingLoops, 2},
      {gFreestyleDecelLoops, 3},
      {gFreestyleFreeWheelLoops, 2}}},
    {{{gDefaultLowLoops, 6},
      {gDefaultHighLoops, 6},
      {gDefaultShiftLoops, 6},
      {gDefaultLandingLoops, 6},
      {gDefaultDecelLoops, 1},
      {gDefaultFreeWheelLoops, 6}},
     {{gDefaultLowLoops, 6},
      {gDefaultHighLoops, 6},
      {gDefaultShiftLoops, 6},
      {gDefaultLandingLoops, 6},
      {gDefaultDecelLoops, 1},
      {gDefaultFreeWheelLoops, 6}}},
};
// The rolling sounds by the rear wheel's surface (BikeSound::Update): speed's,
// motocross's, the others' (the 0s are the menu's "back", likely unused
// surfaces); then the road bikes' skids (BikeSoundB::Update)
short gBikeSurfaceSoundsSpeed[8] = {
    Sfx::SOUND_NONE,  Sfx::SOUND_TERRE, Sfx::SOUND_TERRE, Sfx::SOUND_TERRE,
    Sfx::SOUND_VIBRE, Sfx::SOUND_NONE,  Sfx::SOUND_NONE,  Sfx::SOUND_NONE};
short gBikeSurfaceSoundsMotocross[8] = {
    Sfx::SOUND_NONE, Sfx::SOUND_NONE, Sfx::SOUND_NONE, Sfx::SOUND_PONT_BOIS,
    Sfx::SOUND_NONE, Sfx::SOUND_NONE, Sfx::SOUND_NONE, Sfx::SOUND_NONE};
short gBikeSurfaceSounds[12] = {Sfx::SOUND_NONE,  Sfx::SOUND_NONE,
                                Sfx::SOUND_NONE,  Sfx::SOUND_NONE,
                                Sfx::SOUND_NONE,  Sfx::SOUND_NONE,
                                Sfx::SOUND_NONE,  Sfx::SOUND_NONE,
                                Sfx::SOUND_ACCEL, 0,
                                Sfx::SOUND_DECEL, 0};
short gBikeSoundBSurfaceSounds[16] = {Sfx::SOUND_BRAKE1,
                                      Sfx::SOUND_BRAKE2,
                                      Sfx::SOUND_BRAKE2,
                                      Sfx::SOUND_BRAKE2,
                                      Sfx::SOUND_BRAKE1,
                                      Sfx::SOUND_BRAKE1,
                                      Sfx::SOUND_BRAKE1,
                                      Sfx::SOUND_BRAKE1,
                                      0,
                                      0,
                                      0,
                                      0,
                                      0,
                                      0,
                                      0,
                                      0};

/* Was chunk_47 (docs/matching/issue-48-langimg-chunk47.md) */

// The sine and cosine tables' lookups (a 12-bit angle)
/* The file's data, after the old chunk_46's: chunk_47's variables, then the
   bike sounds' vtables, last, as GCC writes a file's vtables at its end; their
   functions are chunk_46's above, which is how the two chunks show as one file
   (docs/data_map.md). */
s8 Sfx::s_bikesMuted = 0; // only read (0): nothing sets it
// Each player's pan in a two-player race (BikeSounds::UpdateBike sets the
// engine's pan for new sounds, gSndWorld.emitterPan, from it)
int Sfx::s_twoPlayerPans[2] = {14, 114};
// The volume groups' names (Sfx::SetVolume)
char *Sfx::s_volumeGroups[6] = {
    "MOTO", "AMBIANCE", "EFFECT", "VOICE", "SPECIAL", 0,
};

/* A bike's sounds each frame: the listener, the engine, the bumps, the
 * skids and the wind. */
void BikeSounds::Update(RaceEntry *entry) {
  SndWorld *world = &gSndWorld;
  MotoBase *bike;
  int playerIndex;

  world->emitterFlags = SndWorld::SETUP_PAN | SndWorld::SETUP_LISTENER |
                        SndWorld::SETUP_ON_EAR | SndWorld::SETUP_TRACKED |
                        SndWorld::SETUP_SCALED | SndWorld::SETUP_REVERB_ALL |
                        SndWorld::SETUP_GROUP;
  // m_cockpitView and m_eyeView tested together, as one word
  if (*(u32 *)&entry->m_cockpitView & 0xFF00FF) {
    SndListener *camera = world->listener;

    world->emitterScale = FIXED(1);
    world->earPos = &camera->pos;
    world->earDir = &camera->dir;
  } else {
    MotoBase *viewBike = entry->m_bike;

    world->emitterScale = FIXED(0.8);
    world->earPos = &viewBike->m_pos;
    world->earDir = &viewBike->m_moveVel;
  }
  playerIndex = entry->m_playerIndex;
  gSndWorld.groupWord = playerIndex;
  gSndWorld.SetupGroup(playerIndex, SndWorld::SETUP_ON_EAR);
  // the road bikes the second kind
  if ((u32)(entry->m_info->m_category - RACE_CATEGORY_ROAD) <
      RACE_CATEGORY_ROAD_COUNT) {
    // the track in shade gives the emitters reverb
    int hard = (entry->m_bike->RearSurface() & COLL_SURFACE_MASK) >=
               CollFace::SURFACE_SHADED;

    if (hard) {
      gSndWorld.reverb = 1;
    }
    m_b.Update(entry);
  } else {
    if (Sfx::s_flagEmitters) {
      gSndWorld.reverb = 1;
    }
    m_a.Update(entry);
  }
  bike = entry->m_bike;
  if (bike->m_human) {
    s8 onGround = bike->m_onGround;

    if (!(m_lastOnGround & MotoBase::GROUND_FRONT) &&
        (onGround & MotoBase::GROUND_FRONT)) {
      int fallSpeed = -bike->m_frontRiseSpeed;
      int vol;

      // the front wheel landing: louder from 1 to 2 m/s (PlayRandom's volume
      // 0 to 255)
      if (fallSpeed > METRES_PER_SECOND(1)) {
        if (fallSpeed < METRES_PER_SECOND(2)) {
          vol = (fallSpeed - METRES_PER_SECOND(1)) * 255 /
                (METRES_PER_SECOND(2) - METRES_PER_SECOND(1));
        } else {
          vol = 255;
        }
      } else {
        vol = 0;
      }
      if (vol) {
        Sfx::PlayRandom(vol, Sfx::SOUND_WHEEL, Sfx::SOUND_WHEEL2,
                        Sfx::SOUND_WHEEL3, Sfx::SOUND_NONE, Sfx::SOUND_NONE);
      }
    }
    m_lastOnGround = onGround;
  }
  if (entry->m_horn) {
    if (Sfx::s_horn) {
      Sfx::PlayOnce(&gSndWorld, Sfx::SOUND_HORN);
    }
    entry->m_horn = 0;
  }
  if (entry->m_crashStart) {
    Sfx::PlayOnce(&gSndWorld, Sfx::SOUND_CRASH);
  }
  if (bike->m_wallHitVolume) {
    int hit = bike->m_wallHitVolume;
    int vol = Sfx::BumpVolume(hit);

    if ((s8)bike->m_wallHitVolume < 0) { // a hard one (0x80 and up)
      Sfx::PlayRandom(vol, Sfx::SOUND_CHOC_GRAVE, Sfx::SOUND_NONE,
                      Sfx::SOUND_NONE, Sfx::SOUND_NONE, Sfx::SOUND_NONE);
    }
    Sfx::PlayRandom(vol, Sfx::SOUND_CHOC1, Sfx::SOUND_CHOC2, Sfx::SOUND_NONE,
                    Sfx::SOUND_NONE, Sfx::SOUND_NONE);
    bike->m_wallHitVolume = 0;
  }
  if (bike->m_bumpVolume) {
    Sfx::PlayRandom(bike->m_bumpVolume, Sfx::SOUND_CHOC1, Sfx::SOUND_CHOC2,
                    Sfx::SOUND_NONE, Sfx::SOUND_NONE, Sfx::SOUND_NONE);
    bike->m_bumpVolume = 0;
  }
  if (bike->m_landVolume) {
    bike->m_landVolume = 0;
  }
  gSndWorld.emitterFlags = SndWorld::SETUP_PAN | SndWorld::SETUP_LISTENER |
                           SndWorld::SETUP_PLACE | SndWorld::SETUP_SCALED |
                           SndWorld::SETUP_REVERB_ALL;

  gSndWorld.SetPlace(&entry->m_crash.m_riderPos,
                     &entry->m_crash.m_moveVelocity);
  if (entry->m_crashing) {
    if (entry->m_crash.m_landed) {
      int fallSpeed = entry->m_crash.m_lastMoveVelocity.vy >> 6;
      int vol;

      fallSpeed = (fallSpeed ^ (entry->m_crash.m_lastMoveVelocity.vy >> 31)) -
                  (entry->m_crash.m_lastMoveVelocity.vy >> 31);
      if (fallSpeed > 0x60) {
        if (fallSpeed < 0x380) {
          vol = (fallSpeed - 0x60) * 255 / 800;
        } else {
          vol = 255;
        }
      } else {
        vol = 0;
      }
      if (entry->m_crash.m_bounces < 4) {
        Sfx::PlayRandom(vol, Sfx::SOUND_CHUTE_PILOTE, Sfx::SOUND_NONE,
                        Sfx::SOUND_NONE, Sfx::SOUND_NONE, Sfx::SOUND_NONE);
      }
    }
    if (entry->m_crash.m_groundFrames >= 3) {
      int slideVoice = m_slideVoice;
      int speed, vol;

      if (slideVoice == -1) {
        int voice = gSndWorld.Play(Sfx::SOUND_GLISSE, 0);

        gSndWorld.SetVolume(voice, SFX_VOLUME_MAX);
        gSndWorld.Restart(voice);
        m_slideVoice = voice;
        if (voice == slideVoice) {
          goto done;
        }
      }
      // the slide louder from 0.4 to 1.6 m/s
      speed = entry->m_crash.m_speed;
      if (speed > METRES_PER_SECOND(0.4)) {
        if (speed < METRES_PER_SECOND(1.6)) {
          vol = (speed - METRES_PER_SECOND(0.4)) * SFX_VOLUME_MAX /
                (METRES_PER_SECOND(1.6) - METRES_PER_SECOND(0.4));
        } else {
          vol = SFX_VOLUME_MAX;
        }
      } else {
        vol = 0;
      }
      gSndWorld.SetVolume(m_slideVoice, vol);
    } else if (m_slideVoice != -1) {
      gSndWorld.Stop(m_slideVoice);
      m_slideVoice = -1;
    }
  } else if (m_slideVoice != -1) {
    gSndWorld.Stop(m_slideVoice);
    m_slideVoice = -1;
  }
done:
  gSndWorld.emitterFlags = 0;
  gSndWorld.emitterScale = FIXED(1);
  gSndWorld.reverb = 0;
}

/* Guests: Sfx's (its other methods are sfx.cpp's, another object), among the
 * bikes' sounds, where the original has them; they read this object's data,
 * whose order binds the file. */
void Sfx::RestartRace(void) {
  StopRace();
  gSndWorld.FreeAll();
  SceneSounds::SetupAll();
}

void Sfx::StopRace(void) {
  u32 i;

  for (i = 0; i < RACE_MAX_ENTRIES; i++) {
    gSfxMotoSounds[i].Reset();
  }
  SceneSounds::StopAll();
}

void BikeSounds::SetupBike(int i, RaceEntry *) { gSfxMotoSounds[i].Setup(); }

void BikeSounds::ResetBike(int i, RaceEntry *entry) {
  gSfxMotoSounds[i].Reset();
}

void BikeSounds::UpdateBike(int i, RaceEntry *entry, int distance) {
  int pan = SFX_PAN_CENTRE;

  if (Sfx::s_twoPlayers) {
    pan = Sfx::s_twoPlayerPans[i];
  }
  gSndWorld.emitterPan = pan;
  if (entry->m_putBack) {
    ResetBike(i, entry);
  }
  if (distance < METRES(150) && !Sfx::s_bikesMuted) {
    gSfxMotoSounds[i].Update(entry);
  } else {
    gSfxMotoSounds[i].Stop();
  }
}

void Sfx::SetListener(int i, Vector3 *pos, Vector3 *speed, Vector3 *front,
                      Vector3 *up) {
  SndWorld *world = &gSndWorld;
  SndListener *listener = &world->listeners[i];

  listener->Place(pos, speed, front, up);
  world->listener = listener;
}

void Sfx::SetOutput(int mode) {
  switch (mode) {
  case OUTPUT_MONO:
    CdAudio::Mono();
    SndEngine::SetOutput(OUTPUT_MONO);
    break;
  case OUTPUT_STEREO:
    CdAudio::Stereo();
    SndEngine::SetOutput(OUTPUT_STEREO);
    break;
  case 2: // the third mode (the menu's), stereo too
    CdAudio::Stereo();
    SndEngine::SetOutput(OUTPUT_STEREO);
    break;
  }
}

/* Sets one of the volumes (0 to SFX_CHANNEL_VOLUME_MAX): the master's, the
 * CD's, or a group's. */
void Sfx::SetVolume(int channel, int vol) {
  int clamped;

  if (vol >= 0) {
    if (vol < SFX_CHANNEL_VOLUME_MAX + 1) {
      clamped = vol;
    } else {
      clamped = SFX_CHANNEL_VOLUME_MAX;
    }
  } else {
    clamped = 0;
  }
  // the SPU's master volume 0 to 0x3FFF, the groups' and the CD's 0 to 127
  if (channel == CHANNEL_MASTER) {
    SpuSetCommonMasterVolume((short)(clamped << 6), (short)(clamped << 6));
  } else if (channel == CHANNEL_CD) {
    CdAudio::SetVolume(clamped * 2);
  } else {
    Dir::SetGroupVolume(s_volumeGroups[channel], clamped * 2);
  }
  s_volumes[channel] = clamped;
}

short Sfx::GetVolume(int channel) { return s_volumes[channel]; }

short Sfx::AddVolume(int channel, int change) {
  SetVolume(channel, GetVolume(channel) + change);
  return GetVolume(channel);
}
