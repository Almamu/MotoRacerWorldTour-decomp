#ifndef LANGIMG_BIKESOUND_H
#define LANGIMG_BIKESOUND_H

// The bikes' sounds (chunks 46-47): for each of the race's five bikes
// (gSfxMotoSounds), a sound of each of two kinds (the dirt bikes' and the road
// bikes'), each on a base that plays a rolling sound by the surface
// under the rear wheel, its volume from the speed; and each frame's bumps,
// skids, landings and wind played through the engine (BikeSounds::Update).
// The base declares the four as virtual: Setup sets the sound up, Reset
// resets it, Stop stops its voices, Update updates it for a bike. The class
// names are placeholders. The file
// is built with -G1024 for cc1 (as the sound library, lib/sound: the Makefile),
// so its tables and the vtables are small data to GCC, each address one la.

#include "common.h"
#include "langimg/race.h"
#include "langimg/sfx.h"

// The base (0x10 bytes): the rolling sound, by the surface
// under the rear wheel (gBikeSurfaceSounds and the race kinds' tables)
struct BikeSound {
  int m_groundTime; // when the bike was last on the ground
  int m_voice;      // its voice, or -1
  u8 m_surface;     // the surface (MotoBase::RearSurface)
  u8 m_lastSurface; // last time's (the voice restarts when it changes)
  // (the vtable pointer at 0x0C, after the base's data)

  BikeSound(); // the vtable, Setup
  virtual void Setup();
  virtual void Reset();
  virtual void Stop();
  // Their frames, by the entry's bike (and the set's)
  virtual void Update(RaceEntry *b);
};

// The second kind (0x30 bytes), the road bikes' (RaceInfo::m_category 5 and
// 6), defined before the first: GCC writes the vtables in reverse definition
// order, the original has the first kind's first
struct BikeSoundB : BikeSound {
  // m_voices
  enum {
    VOICE_UNUSED, // only cleared and stopped
    VOICE_ENGINE,
    VOICE_RUMBLE, // Sfx::SOUND_LFO, paired with the engine's
    VOICE_SKID    // the skid's, by the surface
  };
  // The mode picked (m_lastMode, never read); Reset's 1 is none of these
  enum {
    MODE_SILENT,      // the engine's volume 0
    MODE_PULLING = 2, // on the throttle (or the rumble just toggled)
    MODE_COASTING     // off it
  };

  int m_voices[4];  // its voices
  int m_lastMode;   // the mode last picked (MODE_*), never read
  int m_pitchAdd;   // added to the pitch, only ever 0
  int m_rumbleTime; // when the rumble toggles next
  int m_rumbleOn;   // the rumble (VOICE_RUMBLE) on

  void Setup();
  void Reset();
  void Stop();
  void Update(RaceEntry *b);
};

// A set's sample lists (BikeSoundA::m_sampleNext, NEXT_*)
#define BIKESOUND_SAMPLE_LISTS 6

// The first kind (0x40 bytes), the dirt bikes' (the other categories)
struct BikeSoundA : BikeSound {
  // m_voices
  enum {
    VOICE_IDLE,
    VOICE_ACCEL,     // on the throttle (Sfx::SOUND_ACCEL)
    VOICE_DECEL,     // off it (Sfx::SOUND_DECEL), then the idle
    VOICE_FREEWHEEL, // in the air (Sfx::SOUND_FREEWHEEL)
    VOICE_UNUSED     // only cleared and stopped
  };
  // m_sampleNext: the next loop start of each of the set's lists
  enum {
    NEXT_LOW,
    NEXT_SHIFT,
    NEXT_HIGH,
    NEXT_LANDING,
    NEXT_DECEL,
    NEXT_FREEWHEEL
  };

  int m_voices[5];   // its voices
  int m_decelStart;  // when the decel sound started
  u8 m_unused28;     // cleared by the setup, never read (as m_unused2A and
                     // m_lastVy)
  s8 m_lastOnGround; // m_onGround last time (MotoBase::GROUND_*)
  short m_unused2A;  // only written, never read
  int m_lastVy;      // the bike's vy, kept; never read
  int m_decelLength; // the decel sound's length less a second: the idle
                     // starts then
  int m_gripTime;    // when it last gripped (the free wheel starts 51 ms
                     // on); never written (0)
  s8 m_sampleNext[BIKESOUND_SAMPLE_LISTS]; // the sample lists' next
                                           // (gBikeSoundSets')

  void Setup();
  void Reset();
  void Stop();
  void Update(RaceEntry *b);
};

// A bike's sounds (124 bytes): one of each kind
struct BikeSounds {
  BikeSoundA m_a;    // the first kind's
  BikeSoundB m_b;    // the second kind's (road bikes: category 5 and 6)
  u8 m_lastOnGround; // last frame's m_onGround (a landing's sound)
  int m_unused74;    // nothing reads or writes it
  int m_slideVoice;  // the rider sliding (Sfx::SOUND_GLISSE), or -1

  BikeSounds() { Setup(); }
  void Setup();
  void Stop();
  void Reset();
  void Update(RaceEntry *b);

  // Player i's bike sound set up for the race; b is its entry, which it
  // doesn't read
  static void SetupBike(int i, RaceEntry *b);
  // Bike i's sounds reset (Reset), and its frame: d, its distance from the
  // listener, stops them past 0x96000
  static void ResetBike(int i, RaceEntry *b);
  static void UpdateBike(int i, RaceEntry *b, int d);
};

// The race's bikes' (five). A global, not BikeSounds' static member: as
// one (its own type incomplete in the class) GCC builds s_bikes[i]'s address
// another way, 27 of UpdateBike's 54 instructions differ
extern BikeSounds gSfxMotoSounds[RACE_MAX_ENTRIES];

#endif
