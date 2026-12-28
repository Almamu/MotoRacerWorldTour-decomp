#ifndef LANGIMG_BIKESOUND_H
#define LANGIMG_BIKESOUND_H

// The bikes' sounds (chunks 46-47): for each of the race's five bikes
// (gBikeSounds), a sound of each of two kinds (the second for the races of
// kind 5 and 6), each on a base that plays the engine by the gear, its
// volume from the speed; and each frame's bumps, skids, landings and wind
// played through the engine (BikeSoundsUpdate). Their vtables' entries: 1
// sets the sound up, 2 resets it, 3 stops its voices, 4 updates it for a
// bike. Plain names: no class is known, and the kinds' meaning isn't.

#include "common.h"
#include "langimg/race.h"

#ifdef __cplusplus
extern "C" {
#endif

// A GCC 2 vtable entry
struct BikeSoundVtEntry {
    short m_delta;
    short m_index;
    void (*m_func)(void *self);
};

// The base (0x10 bytes, gBikeSoundVtable): the engine's sound
struct BikeSound {
    int m_00;
    int m_voice;   // its voice, or -1
    u8 m_gear;     // the gear
    u8 m_lastGear; // last time's
    u8 m_0A[2];
    BikeSoundVtEntry *m_0C;
};

// The first kind (0x40 bytes, gBikeSoundAVtable)
struct BikeSoundA : BikeSound {
    int m_10[5];     // its voices
    int m_idleStart; // when the idle sound started
    u8 m_28;
    s8 m_wasInAir; // in the air last time
    short m_2A;
    int m_2C;
    int m_idleLength; // the idle sound's length
    int m_34;
    s8 m_38[6]; // the sample lists' next
    u8 m_3E[2];
};

// The second kind (0x30 bytes, gBikeSoundBVtable)
struct BikeSoundB : BikeSound {
    int m_10[4]; // its voices
    int m_20;
    int m_24;
    int m_28;
    int m_2C;
};

// A bike's sounds (124 bytes): one of each kind
struct BikeSounds {
    BikeSoundA m_00;
    BikeSoundB m_40;
    u8 m_70; // last frame's flags at the model's 0x158
    u8 m_71[7];
    int m_78; // a voice playing, or -1
};

extern BikeSoundVtEntry gBikeSoundVtable[], gBikeSoundAVtable[], gBikeSoundBVtable[];
// chunk_46's .sbss, in this order (docs/data_map.md, ".bss")
extern int gBikeSoundsUsers;      // SfxStaticInit's count of gBikeSounds' users
extern BikeSounds gBikeSounds[5]; // the race's bikes'
extern int gSfxBike;              // the race's bike, as SfxLoadRace was given it
// gBikeSounds and the kinds' vtables declared small (an int), so each address
// is one la (chunk_46)
extern int gBikeSoundsSmall asm("gBikeSounds");
extern int gBikeSoundAVtableSmall asm("gBikeSoundAVtable");
extern int gBikeSoundBVtableSmall asm("gBikeSoundBVtable");

BikeSound *BikeSoundInit(BikeSound *s);
void BikeSoundSetup(BikeSound *s); // 1
void BikeSoundReset(BikeSound *s); // 2
void BikeSoundStop(BikeSound *s);  // 3
void BikeSoundASetup(BikeSoundA *s);
void BikeSoundAReset(BikeSound *s);
void BikeSoundAStop(BikeSoundA *s);
void BikeSoundBSetup(BikeSoundB *s);
void BikeSoundBReset(BikeSoundB *s);
void BikeSoundBStop(BikeSoundB *s);
void BikeSoundsSetup(BikeSounds *e);
void BikeSoundsStop(BikeSounds *e);
void BikeSoundsReset(BikeSounds *e);
// Their frames, by the entry's bike (vtable entry 4, and the set's)
void BikeSoundUpdate(BikeSound *s, RaceEntry *b);
void BikeSoundAUpdate(BikeSoundA *s, RaceEntry *b);
void BikeSoundBUpdate(BikeSoundB *s, RaceEntry *b);
void BikeSoundsUpdate(BikeSounds *e, RaceEntry *b);

void SfxRestartRace(void);
void SfxStopRace(void);
void SfxBikeSetup(int i);
// Bike i's sounds reset (BikeSoundsReset), and its frame: d, its distance from the listener,
// stops them past 0x96000
void SfxBikeReset(int i, RaceEntry *b);
void SfxBikeUpdate(int i, RaceEntry *b, int d);

#ifdef __cplusplus
}
#endif

#endif
