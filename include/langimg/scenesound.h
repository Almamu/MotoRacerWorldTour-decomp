#ifndef LANGIMG_SCENESOUND_H
#define LANGIMG_SCENESOUND_H

// The scene's sounds (chunks 45c-46): sounds defined by the scene's data
// (gSceneSounds, one of chunk_28's SDF roots), started for an object
// (Cobjet::m_3F is the one it makes, cobjet.h's SceneSoundStart and
// SceneSoundStop) or on their own, in each of the two players' sets. A sound
// playing is a list of voices, each going through its definitions in turn
// with their values spread at random, and stepped each frame through its
// attack, hold, release and repeats, its volume and pitch from its distance
// to the listener. Plain names: no class is known.

#include "common.h"
#include "langimg/vector.h"
#include "langimg/cobjet.h"
#include "langimg/camera.h"

#ifdef __cplusplus
extern "C" {
#endif

// A voice's definition: its samples and the spreads of its values
struct SceneSoundVoiceDef {
    u8 m_00[8];
    u16 *m_samples;   // the samples
    s8 m_sampleCount; // how many
    s8 m_pan;         // the pan
    s8 m_panSpread;   // its spread
    u8 m_0F;
    int m_10;
    int m_14;
    int m_18;
    int m_1C;
    int m_attack;      // the attack's time
    int m_release;     // the release's time
    int m_tremPeriod;  // the tremolo's period
    short m_tremDepth; // and depth
    u16 m_flags;       // flags
    short m_30;
    short m_32;
    u8 m_34[2];
    short m_volume; // the volume
    u16 m_38;
    short m_3A;
    short m_3C;
    short m_3E;
};

// A voice's definitions, played in turn (8 bytes)
struct SceneSoundBank {
    int m_count;
    SceneSoundVoiceDef **m_defs;
};

// A voice (0x40 bytes)
struct SceneSoundVoice {
    SceneSoundBank *m_bank;
    SceneSoundVoiceDef *m_def;
    SceneSoundVoice *m_next; // 0x08
    short m_nextDef;         // the bank's next
    short m_sample;          // the sample
    int m_handle;            // the engine's sound, or -1
    int m_start;             // when it started
    int m_18;
    int m_1C;
    short m_20;
    short m_22;
    u16 m_24;
    short m_26;
    u8 m_state; // its state
    s8 m_29;
    s8 m_2A;
    s8 m_wasOn; // it played last time
    int m_2C;
    int m_30;
    Vector3 m_34;
};

// A sound (12 bytes): its voices' banks
struct SceneSoundDef {
    int m_00;
    short m_count; // its voices
    u16 m_flags;   // flags (1: started on its own)
    u8 *m_banks;   // a SceneSoundBank for each voice
};

// A sound playing (0xC bytes): what for, and its voices
struct SceneSoundList {
    Cobjet *m_obj;
    SceneSoundDef *m_def;
    SceneSoundVoice *m_first;
};

// A player's set (0x4C0 bytes): 16 voices and 16 sounds
struct SceneSoundSet {
    SceneSoundVoice m_voices[16];
    SceneSoundList m_lists[16];
};

// A group of the engine's sounds by name, and their handles (0x40 bytes)
struct SceneSoundGroup {
    int m_00;
    int *m_names;     // the names
    short *m_handles; // their handles
    s8 m_count;       // the count
    u8 m_0D[0x33];
};

// What the scene's data defines
struct SceneSoundData {
    SceneSoundGroup *m_groups;
    SceneSoundDef *m_defs;
    short m_groupCount; // the groups' count
    short m_defCount;   // the sounds' count
};

// The scene's sounds: the players' two sets and what they share
struct SceneSounds {
    SceneSoundSet m_sets[2];
    SceneSoundData *m_data;
    int m_984;
    short *m_byId; // by the engine's sound id, the sound, or -1
};

extern SceneSounds *gSceneSounds;
extern int gSceneSoundPlayer; // the set being updated, or -1

struct SfxWorld;

void SceneSoundDataResolve(SceneSoundData *s, SfxWorld *a); // the groups' names to handles
void SceneSoundSetStartUnowned(SceneSoundData *s, SceneSoundSet *b);
void SceneSoundListClear(SceneSoundList *h);
void SceneSoundListFree(SceneSoundList *h); // its voices stopped and given back
void SceneSoundListSet(SceneSoundList *h, Cobjet *c, SceneSoundDef *e, SceneSoundVoice *n);
int SceneSoundListUsed(SceneSoundList *h);
void SceneSoundListSetup(SceneSoundList *h);
void SceneSoundListStop(SceneSoundList *h);
void SceneSoundListTrigger(SceneSoundList *h);
void SceneSoundListUpdate(SceneSoundList *h, Camera *cam);
void SceneSoundSetSetup(SceneSoundSet *b);
void SceneSoundSetStop(SceneSoundSet *b);
int SceneSoundSetStart(SceneSoundSet *b, Cobjet *c, SceneSoundDef *e); // the list's index, or -1
void SceneSoundSetFreeFor(SceneSoundSet *b, Cobjet *c);
void SceneSoundSetUpdate(SceneSoundSet *b, Camera *cam);
void SceneSoundsResolve(SceneSounds *o, SfxWorld *a);
// These three take the sounds as their two sets (m_sets)
void SceneSoundsSetup(SceneSoundSet *b);
void SceneSoundsStop(SceneSoundSet *b);
void SceneSoundsFreeIn(SceneSoundSet *b, Cobjet *a, int i);
int SceneSoundsStartIn(SceneSounds *o, Cobjet *s, int i);
int SceneSoundsStart(SceneSounds *o, Cobjet *s); // in both sets
void SceneSoundsFree(SceneSounds *m, Cobjet *a);
void SceneSoundsUpdate(SceneSounds *m, int i, Camera *cam);
void SceneSoundsTrigger(SceneSounds *m, int k);
void SceneSoundVoiceSetup(SceneSoundVoice *v); // from its bank's next definition
void SceneSoundVoiceApply(SceneSoundVoice *v);
void SceneSoundVoiceStart(SceneSoundVoice *v);
void SceneSoundVoiceStop(SceneSoundVoice *v);
void SceneSoundVoiceUpdate(SceneSoundVoice *v, int on, Vector3 *pos, Camera *cam);
// On gSceneSounds (SceneSoundStart and SceneSoundStop are declared in cobjet.h)
void SceneSoundResolve(void);
void SceneSoundSetupAll(void);
void SceneSoundStopAll(void);
// Set i's sounds placed for the camera that hears them (a player's)
void SceneSoundUpdate(int i, Camera *cam);

#ifdef __cplusplus
}
#endif

#endif
