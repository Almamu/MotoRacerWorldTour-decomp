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

#ifdef __cplusplus
extern "C" {
#endif

// Where sounds are heard from (lib/sound's SndListener, 0x3C bytes)
struct SfxListener {
  u8 m_00[8];
  Vector3 m_pos;    // where it is (SfxWorld's m_earPos)
  Vector3 m_facing; // the point it faces (m_facing)
  u8 m_20[0x1C];
};

// The sound engine's world (lib/sound's SndWorld, 0x1D00 bytes), as the game
// reads it
struct SfxWorld {
  u8 m_00[3];
  s8 m_03; // only written, never read
  u8 m_04[0x1C08];
  SfxListener m_listeners[2]; // the players'
  u8 m_1C84[0x4C];
  SfxListener *m_listener; // the one in use
  Vector3 *m_earPos;       // where sounds are heard from
  Vector3 *m_facing;       // and the point faced
  u8 m_1CDC[0x1A];
  short m_1CF6; // only written, never read
  int m_1CF8;   // only written, never read
  int m_1CFC;   // only written, never read
};

// A sound's name and its id in a bank
struct SfxName {
  char *m_name;
  int m_id;
};

// A race's bank (gSfxBanks): its file's name, what it's for, and its names
struct SfxBank {
  int m_name; // data\sounds\<this>.snd
  s8 m_kind;  // the race's kind
  s8 m_bike;
  s8 m_track; // or -1, any
  u8 m_count; // the names'
  SfxName *m_names;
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

// A sound's settings, each set when its bit is in m_mask (lib/sound's
// SndParams)
struct SfxParams {
  u16 m_mask;
  u16 m_volume; // mask 1
  u8 m_04[8];
  int m_pitch; // mask 8
  u8 m_10[4];
  int m_14; // only written, never read
  int m_18; // only written, never read
  u8 m_1C[0x1C];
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
extern SfxWorld gSndWorld;
extern int gSndWorldUsers; // SfxStaticInit's count of gSndWorld's users
extern SfxName gSfxMenuNames[13];
extern SfxName gSfxRaceNames[94]; // the names every race's bank adds
extern SfxBank gSfxBanks[11];
extern SfxReverb gSfxReverbs[10];
// The volumes (0-63) by channel: MOTO, AMBIANCE, EFFECT, VOICE, SPECIAL, the
// master's and the CD's. Declared a scalar, as the groups' names: chunk_46
// reads them with the index's shift before the address's lui.
extern short gSfxVolumes;
extern char *gSfxVolumeGroups[6]; // the five groups' names

// The sound engine's functions (lib/sound), as the game calls them (its own
// header's declarations clash with vecmath.h's)
void SndSetReverb(int type, int depth); // the reverb
void SndSetGroupVolume(void *group, int vol);
void SndSetOutput(int mode);
void SpuSetCommonMasterVolume(short left, short right);
// Its position, speed and the ears' axes (sound.h's SndVectors)
void SndListenerPlace(SfxListener *l, Vector3 *pos, Vector3 *speed,
                      Vector3 *front, Vector3 *up);
void SndWorldInit(SfxWorld *w); // the world's constructor
void SndWorldAddNotes(SfxWorld *w, int n, SfxName *names);
short SndWorldFindNote(SfxWorld *w, int name);
void SndWorldFrame(SfxWorld *w, int rate); // each frame
void SndWorldSetVolumePitch(SfxWorld *w, int h, int vol, int pitch);
void SndWorldSetVolume(SfxWorld *w, int h, int vol);
void SndWorldSetPitch(SfxWorld *w, int h, int x);
void SndWorldSetLoop(SfxWorld *w, int h, int x);
void SndWorldSetParams(SfxWorld *w, int h, SfxParams *p);
void SndWorldSetPlace(SfxWorld *w, Vector3 *a, Vector3 *b);
int SndWorldIsPlaying(SfxWorld *w, int h);
void SndWorldFreeAll(SfxWorld *w);
int SndWorldPlayPaired(SfxWorld *w, int a, int b, int other);
void SndWorldInitSpu(SfxWorld *w);
int SndWorldLoadBank(SfxWorld *w, char *name); // a bank loaded
void SndWorldFreeBank(SfxWorld *w);            // and freed
void SndWorldQuit(SfxWorld *w);
void SndWorldSetupNote(SfxWorld *w, int k, int n);
int SndWorldPlay(SfxWorld *w, int id, int mode); // a sound's handle
void SndWorldRestart(SfxWorld *w, int h);        // started
void SndWorldStop(SfxWorld *w, int h);           // stopped
u16 SndWorldNoteLoop(SfxWorld *w, int i);
int SndWorldNoteLength(SfxWorld *w, int i);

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
    SndWorldStop(&gSndWorld, *v);
    *v = -1;
  }
}

// Sound id started in w once, at full volume
inline void SndWorldPlayOnce(SfxWorld *w, int id) {
  int n = SndWorldPlay(w, id, 0);

  SndWorldSetVolume(w, n, 0x7F);
  SndWorldRestart(w, n);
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
