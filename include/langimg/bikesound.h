#ifndef LANGIMG_BIKESOUND_H
#define LANGIMG_BIKESOUND_H

// The bikes' sounds (chunks 46-47): for each of the race's five bikes
// (gBikeSounds), a sound of each of two kinds (the second for the races of
// kind 5 and 6), each on a base that plays a rolling sound by the surface
// under the rear wheel, its volume from the speed; and each frame's bumps,
// skids, landings and wind played through the engine (BikeSounds::Update).
// Their vtables' entries: 1 sets the sound up, 2 resets it, 3 stops its voices,
// 4 updates it for a bike. The class names are placeholders (the kinds' meaning
// isn't known either). The vtables stay VtEntry tables and m_vt a field, the
// calls through them inline methods, and the constructor the method Init: the
// five sets are built by SfxStaticInit's counter, which calls Init on each kind
// and then stores the kind's vtable (the subclasses' constructors inlined), not
// by constructors GCC would write.

#include "common.h"
#include "langimg/race.h"
#include "langimg/vtable.h"

#ifdef __cplusplus
extern "C" {
#endif

// The base (0x10 bytes, gBikeSoundVtable): the rolling sound, by the surface
// under the rear wheel (gBikeSurfaceSounds and the race kinds' tables)
struct BikeSound {
  int m_groundTime; // when the bike was last on the ground
  int m_voice;      // its voice, or -1
  u8 m_surface;     // the surface (MotoBase::RearSurface)
  u8 m_lastSurface; // last time's (the voice restarts when it changes)
  u8 m_0A[2];
  VtEntry *m_vt;

  void Setup(); // 1
  void Reset(); // 2
  void Stop();  // 3
  // Their frames, by the entry's bike (vtable entry 4, and the set's)
  void Update(RaceEntry *b);

  BikeSound *Init(); // the constructor (see the top): the vtable, Setup

  // The calls through m_vt (its entries: see the top)
  void VirtualVoid(int i) {
    ((void (*)(void *))m_vt[i].m_func)((char *)this + m_vt[i].m_delta);
  }
  void VirtualReset() { VirtualVoid(2); }
  void VirtualStop() { VirtualVoid(3); }
};

// The first kind (0x40 bytes, gBikeSoundAVtable)
struct BikeSoundA : BikeSound {
  int m_voices[5]; // its voices
  int m_idleStart; // when the idle sound started
  u8 m_28;         // m_28, m_2A, m_2C: cleared by the setup; m_2C last kept the
                   // bike's vy, but nothing reads the three
  s8 m_wasInAir;   // in the air last time
  short m_2A;      // only written, never read
  int m_2C;        // only written, never read
  int m_idleLength;   // the idle sound's length
  int m_34;           // read as a time, never written (0)
  s8 m_sampleNext[6]; // the sample lists' next (gBikeSoundSets')
  u8 m_3E[2];

  void Setup();
  void Reset();
  void Stop();
  void Update(RaceEntry *b);
};

// The second kind (0x30 bytes, gBikeSoundBVtable)
struct BikeSoundB : BikeSound {
  int m_voices[4];  // its voices
  int m_20;         // the mode last picked (2 or 3), never read
  int m_24;         // added to the pitch, only ever 0
  int m_rumbleTime; // when the rumble toggles next
  int m_rumbleOn;   // the rumble (sound 0x68 paired with the engine's) on

  void Setup();
  void Reset();
  void Stop();
  void Update(RaceEntry *b);
};

// A bike's sounds (124 bytes): one of each kind
struct BikeSounds {
  BikeSoundA m_a;    // the first kind's
  BikeSoundB m_b;    // the second kind's (races of kind 5 and 6)
  u8 m_lastOnGround; // last frame's m_onGround (a landing's sound)
  u8 m_71[7];
  int m_slideVoice; // the crashed rider sliding on the ground (0x6E), or -1

  void Setup();
  void Stop();
  void Reset();
  void Update(RaceEntry *b);
};

extern VtEntry gBikeSoundVtable[], gBikeSoundAVtable[], gBikeSoundBVtable[];
// chunk_46's .sbss, in this order (docs/data_map.md, ".bss")
extern int gBikeSoundsUsers;      // SfxStaticInit's count of gBikeSounds' users
extern BikeSounds gBikeSounds[5]; // the race's bikes'
extern int gSfxBike; // the race's bike, as SfxLoadRace was given it
// gBikeSounds and the kinds' vtables declared small (an int), so each address
// is one la (chunk_46)
extern int gBikeSoundsSmall asm("gBikeSounds");
extern int gBikeSoundAVtableSmall asm("gBikeSoundAVtable");
extern int gBikeSoundBVtableSmall asm("gBikeSoundBVtable");

void SfxRestartRace(void);
void SfxStopRace(void);
void SfxBikeSetup(int i);
// Bike i's sounds reset (BikeSounds::Reset), and its frame: d, its distance
// from the listener, stops them past 0x96000
void SfxBikeReset(int i, RaceEntry *b);
void SfxBikeUpdate(int i, RaceEntry *b, int d);

#ifdef __cplusplus
}
#endif

#endif
