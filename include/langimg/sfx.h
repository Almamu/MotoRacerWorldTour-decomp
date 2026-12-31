#ifndef LANGIMG_SFX_H
#define LANGIMG_SFX_H

// The game's sounds (chunks 45c, 46-47), on the sound engine (lib/sound):
// its world of emitters and listeners, gSndWorld; the menu's bank and each
// race's (data\sounds\<name>.snd, picked by the race's kind, bike and track,
// with its reverb), sounds played and stopped by their ids, the volumes of
// the engine's groups (MOTO, AMBIANCE, EFFECT, VOICE, SPECIAL), the master's
// and the CD's, and the listener: class Sfx (static methods and members).

#include "common.h"
#include "langimg/vector.h"
#include "sndworld.h"
#include <libspu.h>

// A race's bank (Sfx::s_banks): its file's name, what it's for, and its names
struct SfxBank {
  int m_name; // data\sounds\<this>.snd
  s8 m_kind;  // the race's kind
  s8 m_bike;
  s8 m_track; // or -1, any
  u8 m_count; // the names'
  NoteDef *m_names;
};

// A race's reverb, by its kind or track (Sfx::s_reverbs, 5 bytes)
struct SfxReverb {
  u8 m_flagEmitters; // copied to Sfx::s_flagEmitters: the bikes' sounds then
                     // set gSndWorld's unk3 (their emitters flagged 0x100000)
  s8 m_kind;
  s8 m_track;
  s8 m_type;  // the reverb's type
  s8 m_depth; // and its depth
};

extern SndWorld gSndWorld;

// The sound engine's functions (lib/sound) the game calls besides its world's
// methods (sndworld.h; the engine's sound.h clashes with the game's headers)
void SndSetReverb(int type, int depth); // the reverb
void SndSetGroupVolume(const char *group, int vol);
void SndSetOutput(int mode);

// The game's sounds: class Sfx (static methods)
class Sfx {
public:
  static void Init(void);
  static void Quit(void);
  static void Update(void); // each frame
  static void LoadMenu(void);
  static void UnloadMenu(void);
  static SfxBank *FindBank(int kind, int bike, int track);
  static void LoadRace(int kind, int bike, int track);
  static void UnloadRace(void);
  static int Play(int id, int vol); // a handle, or -1
  static void Stop(int h);
  static int PlayRandom(int vol, int a, int b, int c, int d,
                        int e); // one of up to five
  static void SetListener(int i, Vector3 *pos, Vector3 *speed, Vector3 *front,
                          Vector3 *up);
  static void SetOutput(int mode);
  static void SetVolume(int ch, int vol);
  static short GetVolume(int ch);
  static short AddVolume(int ch, int d);
  static void SetTwoPlayers(u8 c);
  // The race's bikes' and scene's sounds stopped, then set up again
  // (bikesound.cpp)
  static void RestartRace(void);
  static void StopRace(void);

  // The voice *v stopped, if there is one (then -1)
  static void StopVoice(int *v) {
    if (*v != -1) {
      gSndWorld.Stop(*v);
      *v = -1;
    }
  }

  // Sound id started in w once, at full volume
  static void PlayOnce(SndWorld *w, int id) {
    int n = w->Play(id, 0);

    w->SetVolume(n, 0x7F);
    w->Restart(n);
  }

  // A bump's strength (0x80: a hard one) as a volume: twice it, at most 0xFF
  static int BumpVolume(u8 h) {
    int v = h << 1;

    if (v >= 0) {
      if (v < 0x100) {
        return v;
      }
      return 0xFF;
    }
    return 0;
  }

private:
  // The tables declared small: each address built from them is one la
  static SfxBank *Banks(void);
  static SfxReverb *Reverbs(void);

public:
  // scenesound.cpp's .sdata
  static NoteDef s_raceNames[94]; // the names every race's bank adds
  static NoteDef s_dirtBikeNames[5];
  static NoteDef s_roadBikeNames[8];
  static NoteDef s_menuNames[13];
  static SfxBank s_banks[11];
  // The volumes (0-63) by channel: MOTO, AMBIANCE, EFFECT, VOICE, SPECIAL, the
  // master's and the CD's.
  static short s_volumes[8];
  // Set by LoadRace: the horn, tracks 14 and 15 (BikeSounds::UpdateBike plays
  // it, sound 0x67, there when an entry asks: PadHandlers::Horn, chunk_38)
  static s8 s_horn;
  // A two-player race (SetTwoPlayers; CModuleMr3::Start): each player's bike
  // sounds panned to their side (s_twoPlayerPans, 14 and 114; 0x40, the
  // centre, in a one-player race)
  static s8 s_twoPlayers;
  // Set by LoadRace: the reverb found for the race's track or kind (its
  // m_flagEmitters), which BikeSounds::UpdateBike passes on to the bikes'
  // sounds
  static s8 s_flagEmitters;
  static SfxReverb s_reverbs[10];
  // bikesound.cpp's .sdata
  static s8 s_bikesMuted;         // only read (0): nothing sets it
  static int s_twoPlayerPans[2];  // each player's pan in a two-player race
  static char *s_volumeGroups[6]; // the five groups' names
  // bikesound.cpp's commons: the race's kind, track and bike, as LoadRace was
  // given them (psylink places commons by their names' buckets, so the names
  // keep the original's order: s_kind, s_track, then the bike sounds, then
  // s_raceBike)
  static int s_kind;
  static int s_track;
  static int s_raceBike;
};

#endif
