#ifndef LANGIMG_SFX_H
#define LANGIMG_SFX_H

// The game's sounds (chunks 45c, 46-47), on the sound engine (lib/sound):
// its world of emitters and listeners, gSndWorld; the menu's bank and each
// race's (data\sounds\<name>.snd, picked by the race's kind, bike and track,
// with its reverb), sounds played and stopped by their ids, the volumes of
// the engine's groups (MOTO, AMBIANCE, EFFECT, VOICE, SPECIAL), the master's
// and the CD's, and the listener. Plain names: no class is known.

#include "common.h"
#include "langimg/vector.h"
#include "sndworld.h"

#ifdef __cplusplus
extern "C" {
#endif

// A race's bank (gSfxBanks): its file's name, what it's for, and its names
struct SfxBank {
  int m_name; // data\sounds\<this>.snd
  s8 m_kind;  // the race's kind
  s8 m_bike;
  s8 m_track; // or -1, any
  u8 m_count; // the names'
  NoteDef *m_names;
};

// A race's reverb, by its kind or track (gSfxReverbs, 5 bytes)
struct SfxReverb {
  u8 m_00; // copied to D_800C7F2E (the bike sounds then set gSndWorld's
           // m_03); what the flag selects isn't shown
  s8 m_kind;
  s8 m_track;
  s8 m_type;  // the reverb's type
  s8 m_depth; // and its depth
};

extern int gSfxRaceKind; // the race's, as SfxLoadRace was given them
// Set by SfxLoadRace: the reverb found for the race's track or kind (its m_00),
// which SfxBikeUpdate passes on to the bikes' sounds; gSfxHorn, tracks 14 and
// 15 (SfxBikeUpdate plays the horn, sound 0x67, there when an entry asks:
// PadHorn, chunk_38)
extern s8 D_800C7F2E;
extern s8 gSfxHorn;
// A two-player race (SfxSetTwoPlayers; CModuleMr3::Start): each player's bike
// sounds panned to their side (gSfxTwoPlayerPans, 14 and 114; 0x40, the centre,
// in a one-player race)
extern s8 gSfxTwoPlayers;
void SfxSetTwoPlayers(u8 c);
extern int gSfxTrack;
extern SndWorld gSndWorld;
extern int gSndWorldUsers; // SfxStaticInit's count of gSndWorld's users
extern NoteDef gSfxMenuNames[13];
extern NoteDef gSfxRaceNames[94]; // the names every race's bank adds
extern SfxBank gSfxBanks[11];
extern SfxReverb gSfxReverbs[10];
// The volumes (0-63) by channel: MOTO, AMBIANCE, EFFECT, VOICE, SPECIAL, the
// master's and the CD's.
extern short gSfxVolumes[8];
extern char *gSfxVolumeGroups[6]; // the five groups' names

// The sound engine's functions (lib/sound) the game calls besides its world's
// methods (sndworld.h; the engine's sound.h clashes with the game's headers)
void SndSetReverb(int type, int depth); // the reverb
void SndSetGroupVolume(void *group, int vol);
void SndSetOutput(int mode);
void SpuSetCommonMasterVolume(short left, short right);

void SfxInit(void);
void SfxQuit(void);
void SfxUpdate(void); // each frame
void SfxLoadMenu(void);
void SfxUnloadMenu(void);
SfxBank *SfxFindBank(int kind, int bike, int track);
void SfxLoadRace(int kind, int bike, int track);
void SfxUnloadRace(void);
int SfxPlay(int id, int vol); // a handle, or -1
void SfxStop(int h);
int SfxPlayRandom(int vol, int a, int b, int c, int d,
                  int e); // one of up to five
void SfxSetListener(int i, Vector3 *pos, Vector3 *speed, Vector3 *front,
                    Vector3 *up);
void SfxSetOutput(int mode);
void SfxSetVolume(int ch, int vol);
short SfxGetVolume(int ch);
short SfxAddVolume(int ch, int d);
void SfxStaticInit(void);
void SfxStaticFini(void);

#ifdef __cplusplus
}

// The voice *v stopped, if there is one (then -1)
inline void SndWorldStopVoice(int *v) {
  if (*v != -1) {
    gSndWorld.Stop(*v);
    *v = -1;
  }
}

// Sound id started in w once, at full volume
inline void SndWorldPlayOnce(SndWorld *w, int id) {
  int n = w->Play(id, 0);

  w->SetVolume(n, 0x7F);
  w->Restart(n);
}

// A bump's strength (0x80: a hard one) as a volume: twice it, at most 0xFF
inline int SndBumpVolume(u8 h) {
  int v = h << 1;

  if (v >= 0) {
    if (v < 0x100) {
      return v;
    }
    return 0xFF;
  }
  return 0;
}
#endif

#endif
