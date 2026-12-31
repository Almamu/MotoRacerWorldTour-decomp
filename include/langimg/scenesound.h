#ifndef LANGIMG_SCENESOUND_H
#define LANGIMG_SCENESOUND_H

// The scene's sounds (chunks 45c-46): sounds defined by the scene's data
// (SceneSounds::s_sounds, one of chunk_28's SDF roots), started for an object
// (Cobjet::m_sound is the one it makes, SceneSounds::StartFor and
// SceneSounds::StopFor) or on their own, in each of the two players' sets. A
// sound playing is a list of voices, each going through its definitions in turn
// with their values spread at random, and stepped each frame through its
// attack, hold, release and repeats, its volume and pitch from its distance
// to the listener. SceneSounds, SceneSoundSet and SceneSoundList are
// placeholder names (their functions methods; SceneSoundsSetup, SceneSoundsStop
// and SceneSoundsFreeIn, on the array of two sets, stay plain).

#include "common.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/vector.h"

// A voice's definition: its samples and the spreads of its values
struct SceneSoundVoiceDef {
  // m_flags' bits (2 and 4, either: placed in the world, off past m_maxDist
  // from the camera, 4 dropping the engine's 0x800 mode bit; what sets the two
  // apart in the engine isn't known, so they stay numbers)
  enum {
    FLAG_RESTART = 1,            // started again if stopped while holding
    FLAG_RANDOM_PAN = 8,         // the voice's m_pan, never read, at random
    FLAG_ATTACK = 0x10,          // an attack (its volume from 0)
    FLAG_RELEASE = 0x20,         // a release (its volume to 0)
    FLAG_PITCH_ENVELOPE = 0x40,  // the pitch moved by the attack and release
    FLAG_HOLD_ALWAYS = 0x80,     // the hold doesn't end
    FLAG_TREMOLO = 0x100,        // the volume swung (m_tremPeriod, m_tremDepth)
    FLAG_VIBRATO = 0x200,        // the pitch swung over m_hold
    FLAG_HOLD_SAMPLE = 0x400,    // the hold ends with the sample
    FLAG_NEAR = 0x800,           // it starts once the bike is nearer
    FLAG_SPEED = 0x1000,         // pitch and volume from its speed
    FLAG_DELAY_REPEATS = 0x2000, // m_delay between repeats, not before it
    FLAG_WAIT_TRIGGER = 0x4000   // it waits for its list's Trigger
  };

  u8 m_pad00[8];     // nothing reads them
  u16 *m_samples;    // the samples
  s8 m_sampleCount;  // how many
  s8 m_repeats;      // how many times it plays (the voice's m_repeats)
  s8 m_repeatSpread; // its spread
  int m_delay;       // 0x10: before it starts (and between repeats)
  int m_delaySpread; // its spread
  int m_hold;        // how long it holds (and FLAG_VIBRATO's period)
  int m_holdSpread;
  int m_attack;        // the attack's time
  int m_release;       // the release's time
  int m_tremPeriod;    // the tremolo's period
  short m_tremDepth;   // and depth
  u16 m_flags;         // flags
  short m_pitch;       // 0x30: the pitch (0x1000 as recorded)
  short m_pitchSpread; // its spread, and how far FLAG_PITCH_ENVELOPE and
                       // FLAG_VIBRATO move it
  u8 m_pad34[2];       // nothing reads them
  short m_volume;      // the volume
  u16 m_pan;           // copied to the voice's m_pan, which nothing reads
  short m_nearLimit;   // FLAG_NEAR: it starts once the player's bike is nearer
  short m_minDist; // the engine's distance below m_maxDist (SndParams' unk14,
                   // with m_maxDist's unk18, << 12 both)
  short m_maxDist; // flags 6: off past it (<< 12) from the camera
};

// A voice's definitions, played in turn (8 bytes)
struct SceneSoundBank {
  int m_count;
  SceneSoundVoiceDef **m_defs;
};

// A voice (0x40 bytes)
struct SceneSoundVoice {
  // m_state
  enum {
    STATE_DELAY,        // its delay
    STATE_WAIT_TRIGGER, // held until its list's Trigger
    STATE_READY,        // starts (once near, with FLAG_NEAR)
    STATE_START,
    STATE_ATTACK,
    STATE_HOLD,
    STATE_RELEASE,
    STATE_STOP,
    STATE_REPEAT_DELAY, // between repeats (FLAG_DELAY_REPEATS)
    STATE_REPEAT        // repeated, or set up from the next definition
  };

  SceneSoundBank *m_bank;
  SceneSoundVoiceDef *m_def;
  SceneSoundVoice *m_next; // 0x08
  short m_nextDef;         // the bank's next
  short m_sample;          // the sample
  int m_handle;            // the engine's sound, or -1
  int m_start;             // when it started
  int m_delay;             // its definition's, spread
  int m_hold;              // the same
  short m_pitch;           // the same (SndParams' m_pitch)
  short m_curPitch; // moved by the envelope (FLAG_PITCH_ENVELOPE, FLAG_VIBRATO,
                    // FLAG_SPEED), but
                    // never passed on
  u16 m_volume;     // this frame's
  short m_pan;      // its pan, presumably: 0x40 (the centre), the definition's
                    // m_pan, or at random (FLAG_RANDOM_PAN); never read
  u8 m_state;       // STATE_*
  s8 m_repeats;     // times left
  s8 m_stopped;     // not playing
  s8 m_wasOn;       // it played last time
  int m_dist;       // last frame's distance from the camera
  int m_near;       // and from the player's bike (FLAG_NEAR)
  Vector3 m_lastPos; // last frame's position (FLAG_SPEED's speed)

  void Setup(); // from its bank's next definition
  void Apply();
  void Start();
  void Stop();
  void Update(int on, Vector3 *pos, Camera *cam);
};

#define SCENE_SOUND_DEF_FLAG_UNOWNED 1 // m_flags: started on its own

// A sound (12 bytes): its voices' banks
struct SceneSoundDef {
  int m_pad00;             // nothing reads it
  short m_count;           // its voices
  u16 m_flags;             // SCENE_SOUND_DEF_FLAG_UNOWNED
  SceneSoundBank *m_banks; // one for each voice
};

struct SndWorld;

// A sound playing (0xC bytes): what for, and its voices
struct SceneSoundList {
  Cobjet *m_obj;
  SceneSoundDef *m_def;
  SceneSoundVoice *m_first;

  void Clear();
  void Free(); // its voices stopped and given back
  void Set(Cobjet *obj, SceneSoundDef *def, SceneSoundVoice *first);
  int Used();
  void Setup();
  void Stop();
  void Trigger();
  void Update(Camera *cam);
};

// A player's set's voices and sounds playing, and the sets (one for each
// player)
#define SCENE_SOUND_SET_MAX_VOICES 16
#define SCENE_SOUND_SET_MAX_LISTS 16
#define SCENE_SOUNDS_MAX_SETS 2

// A player's set (0x4C0 bytes): 16 voices and 16 sounds
struct SceneSoundSet {
  SceneSoundVoice m_voices[SCENE_SOUND_SET_MAX_VOICES];
  SceneSoundList m_lists[SCENE_SOUND_SET_MAX_LISTS];

  void Setup();
  void Stop();
  int Start(Cobjet *obj, SceneSoundDef *def); // the list's index, or -1
  void FreeFor(Cobjet *obj);
  void Update(Camera *cam);
};

// A group of the engine's sounds by name, and their handles (0x40 bytes)
struct SceneSoundGroup {
  int m_pad00;          // nothing reads it
  const char **m_names; // the names
  short *m_handles;     // their handles
  s8 m_count;           // the count
  u8 m_pad0D[0x33];     // nothing reads them
};

// What the scene's data defines
struct SceneSoundData {
  SceneSoundGroup *m_groups;
  SceneSoundDef *m_defs;
  short m_groupCount; // the groups' count
  short m_defCount;   // the sounds' count

  void Resolve(SndWorld *world); // the groups' names to handles
  // The sounds started on their own (SCENE_SOUND_DEF_FLAG_UNOWNED) started in
  // the set
  void StartUnowned(SceneSoundSet *set);
};

// The scene's sounds: the players' two sets and what they share
struct SceneSounds {
  SceneSoundSet m_sets[SCENE_SOUNDS_MAX_SETS];
  SceneSoundData *m_data;
  int m_pad984;  // nothing reads it
  short *m_byId; // by the engine's sound id, the sound, or -1

  void Resolve(SndWorld *world);
  void Setup(); // both sets'
  void Stop();
  void FreeIn(Cobjet *obj, int player); // the player's set's sounds of obj
  int StartIn(Cobjet *obj, int player);
  int Start(Cobjet *obj); // in both sets
  void Free(Cobjet *obj);
  void Update(int player, Camera *cam);
  void Trigger(int id); // the engine's sound id's lists

  // On s_sounds, the scene's (loaded with the track, an SDF root)
  static void ResolveNames(void); // its groups' names to gSndWorld's handles
  static void SetupAll(void);
  static void StopAll(void);
  // The player's set's sounds placed for the camera that hears them
  static void UpdatePlayer(int player, Camera *cam);
  // An object's sounds started (Start) and stopped (Free)
  static void StartFor(Cobjet *obj);
  static void StopFor(Cobjet *obj);

  static SceneSounds *s_sounds;
  static int s_player; // the set being updated, or -1
};

#endif
