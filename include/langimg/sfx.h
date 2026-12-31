#ifndef LANGIMG_SFX_H
#define LANGIMG_SFX_H

// The game's sounds (chunks 45c, 46-47), on the sound engine (sndengine.cpp):
// its world of emitters and listeners, gSndWorld; the menu's bank and each
// race's (data\sounds\<name>.snd, picked by the race's kind, bike and track,
// with its reverb), sounds played and stopped by their ids, the volumes of
// the engine's groups (MOTO, AMBIANCE, EFFECT, VOICE, SPECIAL), the master's
// and the CD's, and the listener: class Sfx (static methods and members).

#include "common.h"
#include "langimg/sndworld.h"
#include "langimg/vector.h"
#include <libspu.h>

// A bank's or reverb's track for any track (SfxBank's and SfxReverb's m_track)
#define SFX_TRACK_ANY -1
// The tables' sizes (Sfx::s_raceNames, s_dirtBikeNames, s_roadBikeNames,
// s_menuNames, s_banks, s_reverbs)
#define SFX_RACE_NAMES 94
#define SFX_DIRT_BIKE_NAMES 5
#define SFX_ROAD_BIKE_NAMES 8
#define SFX_MENU_NAMES 13
#define SFX_BANKS 11
#define SFX_REVERBS 10

// A race's bank (Sfx::s_banks): its file's name, what it's for, and its names
struct SfxBank {
  int m_name; // data\sounds\<this>.snd
  s8 m_kind;  // the race's kind (Race::TRACK_*)
  s8 m_bike;  // the bike's (Sfx::s_raceBike): 0 or 1
  s8 m_track; // or SFX_TRACK_ANY
  u8 m_count; // the names'
  NoteDef *m_names;
};

// A race's reverb, by its kind or track (Sfx::s_reverbs, 5 bytes)
struct SfxReverb {
  u8 m_flagEmitters; // copied to Sfx::s_flagEmitters: the bikes' sounds then
                     // set gSndWorld's unk3 (their emitters flagged 0x100000)
  s8 m_kind;         // the race's kind (Race::TRACK_*), or a track's
  s8 m_track;        // or SFX_TRACK_ANY, a kind's
  s8 m_type;         // the reverb's type (libspu's SPU_REV_MODE_*)
  s8 m_depth;        // and its depth
};

extern SndWorld gSndWorld;

// The sound engine's functions (sndengine.cpp) the game calls besides its
// world's methods (sndworld.h; the engine's sound.h clashes with the game's
// headers)
void SndSetReverb(int type, int depth); // the reverb
void SndSetGroupVolume(const char *group, int vol);
void SndSetOutput(int mode);

// A sound's volume (SndWorld::SetVolume's, Sfx::Play's): 0 to this
#define SFX_VOLUME_MAX 0x7F
// A channel's volume (Sfx::SetVolume's): 0 to this
#define SFX_CHANNEL_VOLUME_MAX 0x3F
// The engine's pan (gSndWorld.emitterPan, Sfx::s_twoPlayerPans): 0 left to
// 127 right
#define SFX_PAN_CENTRE 0x40

// The game's sounds: class Sfx (static methods)
class Sfx {
public:
  // The sounds' ids (Play's), named as the banks' name tables name them
  // (s_menuNames, s_raceNames and the bikes' sets, scenesound.cpp); 71, 82 and
  // 91 have no name. SOUND_NONE: a table's entry without one.
  enum {
    SOUND_NONE = -1,
    // the menus' (and the race's first ones)
    SOUND_BACK,
    SOUND_CANCEL,
    SOUND_CLACK,
    SOUND_CONTINUE,
    SOUND_DEPLETT,
    SOUND_FOCUS,
    SOUND_GLASSBRK,
    SOUND_SELECT,
    SOUND_TITLE,
    SOUND_VENT1,
    SOUND_TICTIC,
    SOUND_SELECT2,
    SOUND_MRWT,
    // the speaker's voice: b18 to b41, then the announcements
    SOUND_B18,
    SOUND_B41 = SOUND_B18 + 23,
    SOUND_THREE,
    SOUND_TWO,
    SOUND_ONE,
    SOUND_GO,
    SOUND_TIMEOUT,
    SOUND_TRYAGAIN,
    SOUND_WRONGWAY,
    SOUND_TOPSPEED,
    SOUND_WINNER,
    SOUND_A17,
    SOUND_RACECOMPLETED,
    SOUND_RACEOVER,
    SOUND_A45,
    SOUND_A46,
    SOUND_A47,
    SOUND_BESTLAP,
    SOUND_YOUWIN,
    SOUND_YOULOSE,
    SOUND_A6,
    SOUND_FINALLAP,
    SOUND_GAMEOVER,
    SOUND_NEWRECORD,
    SOUND_A60,
    SOUND_A58,
    SOUND_A57,
    SOUND_A56,
    SOUND_A54,
    SOUND_A55,
    SOUND_A59,
    // the race's
    SOUND_START,
    SOUND_START2,
    SOUND_ALARM,
    SOUND_CHECKPOINT,
    SOUND_FINISH,
    SOUND_IDLE = 72,
    SOUND_IDLE2,
    // the bikes' sets (s_dirtBikeNames, s_roadBikeNames)
    SOUND_ACCEL,
    SOUND_ACCEL2,
    SOUND_ACC3,
    SOUND_ACC4,
    SOUND_DECEL,
    SOUND_DECEL2,
    SOUND_DEC3,
    SOUND_DEC4,
    SOUND_FREEWHEEL = 83,
    // the race's again: skids, brakes, crashes, impacts, landings, surfaces
    SOUND_DERAP, // a skid (French "dérapage")
    SOUND_BRAKE1,
    SOUND_BRAKE2,
    SOUND_CRASH,
    SOUND_WHEEL,
    SOUND_WHEEL2,
    SOUND_WHEEL3,
    SOUND_CHOC1 = 92, // an impact
    SOUND_CHOC2,
    SOUND_CHOC_GRAVE, // a heavy impact
    SOUND_ROULEMAN,
    SOUND_LAND1,
    SOUND_LAND2,
    SOUND_HERBE,     // grass
    SOUND_CRISS,     // a screech
    SOUND_VIBRE,     // a kerb's rumble
    SOUND_TERRE,     // dirt
    SOUND_PONT_BOIS, // a wooden bridge
    SOUND_HORN,
    SOUND_LFO,  // the road engine's rumble, paired with its engine sound
    SOUND_CRI1, // the rider's cries
    SOUND_CRI2,
    SOUND_CRI3,
    SOUND_CRI4,
    SOUND_CHUTE_PILOTE, // the rider's fall
    SOUND_GLISSE        // the rider sliding
  };
  // The volumes' channels (SetVolume, s_volumes): the engine's groups
  // (s_volumeGroups), then the master's and the CD's, each 0 to
  // SFX_CHANNEL_VOLUME_MAX
  enum {
    CHANNEL_MOTO,
    CHANNEL_AMBIANCE,
    CHANNEL_EFFECT,
    CHANNEL_VOICE,
    CHANNEL_SPECIAL,
    CHANNEL_MASTER,
    CHANNEL_CD
  };
  // SetOutput's modes (SoundSettings::m_mode); a third, 2, is stereo too
  enum { OUTPUT_MONO, OUTPUT_STEREO };

  static void Init(void);
  static void Quit(void);
  static void Update(void); // each frame
  static void LoadMenu(void);
  static void UnloadMenu(void);
  static SfxBank *FindBank(int kind, int bike, int track);
  static void LoadRace(int kind, int bike, int track);
  static void UnloadRace(void);
  static int Play(int id, int vol); // a handle, or -1
  static void Stop(int id);
  // One of up to five sounds, the list ended by SOUND_NONE; vol is 0 to 0xFF
  static int PlayRandom(int vol, int id1, int id2, int id3, int id4, int id5);
  static void SetListener(int i, Vector3 *pos, Vector3 *speed, Vector3 *front,
                          Vector3 *up);
  static void SetOutput(int mode);
  static void SetVolume(int ch, int vol);
  static short GetVolume(int ch);
  static short AddVolume(int ch, int d);
  static void SetTwoPlayers(u8 twoPlayers);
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

    w->SetVolume(n, SFX_VOLUME_MAX);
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
  // scenesound.cpp's .sdata: the tables (their sizes SFX_RACE_NAMES ...)
  static NoteDef
      s_raceNames[SFX_RACE_NAMES]; // the names every race's bank adds
  static NoteDef s_dirtBikeNames[SFX_DIRT_BIKE_NAMES];
  static NoteDef s_roadBikeNames[SFX_ROAD_BIKE_NAMES];
  static NoteDef s_menuNames[SFX_MENU_NAMES];
  static SfxBank s_banks[SFX_BANKS];
  // The volumes (0-63) by channel: MOTO, AMBIANCE, EFFECT, VOICE, SPECIAL, the
  // master's and the CD's.
  static short s_volumes[8];
  // Set by LoadRace: the horn, tracks 14 and 15 (BikeSounds::UpdateBike plays
  // it, Sfx::SOUND_HORN, there when an entry asks: PadHandlers::Horn, chunk_38)
  static s8 s_horn;
  // A two-player race (SetTwoPlayers; CModuleMr3::Start): each player's bike
  // sounds panned to their side (s_twoPlayerPans, 14 and 114; 0x40, the
  // centre, in a one-player race)
  static s8 s_twoPlayers;
  // Set by LoadRace: the reverb found for the race's track or kind (its
  // m_flagEmitters), which BikeSounds::UpdateBike passes on to the bikes'
  // sounds
  static s8 s_flagEmitters;
  static SfxReverb s_reverbs[SFX_REVERBS];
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
