#include "langimg/sfx.h"
#include "langimg/bikesound.h"
#include "langimg/cdaudio.h"
#include "langimg/scenesound.h"
#include <stdio.h>
#include <stdlib.h>

/* The sound effects (Sfx): the names by bank, the menu's and the race's banks
 * loaded and freed, the reverbs, the effects played and stopped; GCC 2.91.66,
 * -G5956, -fmove-all-movables, without -fwritable-strings (its identical
 * literals one object each): between the replays' input (replayinput.cpp) and
 * the scene's sounds (scenesound.cpp) (docs/source_files.md,
 * docs/matching/issue-46-langimg-chunk45.md). */

/* The sound effects' names by bank: the names every race adds, the bikes'
   two sets, the menu's, and the banks. Some names are in several tables
   (Sfx::s_menuNames has most of Sfx::s_raceNames' first names, the bike sets
   share "accel" and "decel") or twice in one (Sfx::s_banks' "traffic"): one
   object each, as the file is built without -fwritable-strings (identical
   literals merged, written where first used). */
// clang-format off
NoteDef Sfx::s_raceNames[SFX_RACE_NAMES] = {
    {"back", Sfx::SOUND_BACK},
    {"cancel", Sfx::SOUND_CANCEL},
    {"clack", Sfx::SOUND_CLACK},
    {"continue", Sfx::SOUND_CONTINUE},
    {"deplett", Sfx::SOUND_DEPLETT},
    {"focus", Sfx::SOUND_FOCUS},
    {"select", Sfx::SOUND_SELECT},
    {"tictic", Sfx::SOUND_TICTIC},
    {"land1", Sfx::SOUND_LAND1},
    {"land2", Sfx::SOUND_LAND2},
    {"choc1", Sfx::SOUND_CHOC1},
    {"choc2", Sfx::SOUND_CHOC2},
    {"choc_grave", Sfx::SOUND_CHOC_GRAVE},
    {"rouleman", Sfx::SOUND_ROULEMAN},
    {"derap", Sfx::SOUND_DERAP},
    {"crash", Sfx::SOUND_CRASH},
    {"wheel", Sfx::SOUND_WHEEL},
    {"wheel2", Sfx::SOUND_WHEEL2},
    {"wheel3", Sfx::SOUND_WHEEL3},
    {"brake1", Sfx::SOUND_BRAKE1},
    {"brake2", Sfx::SOUND_BRAKE2},
    {"herbe", Sfx::SOUND_HERBE},
    {"vibre", Sfx::SOUND_VIBRE},
    {"terre", Sfx::SOUND_TERRE},
    {"pont_bois", Sfx::SOUND_PONT_BOIS},
    {"criss", Sfx::SOUND_CRISS},
    {"horn", Sfx::SOUND_HORN},
    {"lfo", Sfx::SOUND_LFO},
    {"cri1", Sfx::SOUND_CRI1},
    {"cri2", Sfx::SOUND_CRI2},
    {"cri3", Sfx::SOUND_CRI3},
    {"cri4", Sfx::SOUND_CRI4},
    {"chute_pilote", Sfx::SOUND_CHUTE_PILOTE},
    {"glisse", Sfx::SOUND_GLISSE},
    {"start", Sfx::SOUND_START},
    {"start2", Sfx::SOUND_START2},
    {"alarm", Sfx::SOUND_ALARM},
    {"checkpoint", Sfx::SOUND_CHECKPOINT},
    {"finish", Sfx::SOUND_FINISH, 1},
    {"idle", Sfx::SOUND_IDLE},
    {"idle2", Sfx::SOUND_IDLE2},
    {"b18", Sfx::SOUND_B18},
    {"b19", Sfx::SOUND_B18 + 1},
    {"b20", Sfx::SOUND_B18 + 2},
    {"b21", Sfx::SOUND_B18 + 3},
    {"b22", Sfx::SOUND_B18 + 4},
    {"b23", Sfx::SOUND_B18 + 5},
    {"b24", Sfx::SOUND_B18 + 6},
    {"b25", Sfx::SOUND_B18 + 7},
    {"b26", Sfx::SOUND_B18 + 8},
    {"b27", Sfx::SOUND_B18 + 9},
    {"b28", Sfx::SOUND_B18 + 10},
    {"b29", Sfx::SOUND_B18 + 11},
    {"b30", Sfx::SOUND_B18 + 12},
    {"b31", Sfx::SOUND_B18 + 13},
    {"b32", Sfx::SOUND_B18 + 14},
    {"b33", Sfx::SOUND_B18 + 15},
    {"b34", Sfx::SOUND_B18 + 16},
    {"b35", Sfx::SOUND_B18 + 17},
    {"b36", Sfx::SOUND_B18 + 18},
    {"b37", Sfx::SOUND_B18 + 19},
    {"b38", Sfx::SOUND_B18 + 20},
    {"b39", Sfx::SOUND_B18 + 21},
    {"b40", Sfx::SOUND_B18 + 22},
    {"b41", Sfx::SOUND_B41},
    {"three", Sfx::SOUND_THREE},
    {"two", Sfx::SOUND_TWO},
    {"one", Sfx::SOUND_ONE},
    {"go", Sfx::SOUND_GO},
    {"timeout", Sfx::SOUND_TIMEOUT},
    {"tryagain", Sfx::SOUND_TRYAGAIN},
    {"wrongway", Sfx::SOUND_WRONGWAY},
    {"racecompleted", Sfx::SOUND_RACECOMPLETED},
    {"raceover", Sfx::SOUND_RACEOVER},
    {"bestlap", Sfx::SOUND_BESTLAP},
    {"finallap", Sfx::SOUND_FINALLAP},
    {"gameover", Sfx::SOUND_GAMEOVER},
    {"newrecord", Sfx::SOUND_NEWRECORD},
    {"youwin", Sfx::SOUND_YOUWIN},
    {"youlose", Sfx::SOUND_YOULOSE},
    {"winner", Sfx::SOUND_WINNER},
    {"topspeed", Sfx::SOUND_TOPSPEED},
    {"a6", Sfx::SOUND_A6},
    {"a47", Sfx::SOUND_A47},
    {"a17", Sfx::SOUND_A17},
    {"a45", Sfx::SOUND_A45},
    {"a46", Sfx::SOUND_A46},
    {"a54", Sfx::SOUND_A54},
    {"a60", Sfx::SOUND_A60},
    {"a58", Sfx::SOUND_A58},
    {"a57", Sfx::SOUND_A57},
    {"a56", Sfx::SOUND_A56},
    {"a55", Sfx::SOUND_A55},
    {"a59", Sfx::SOUND_A59},
};
NoteDef Sfx::s_dirtBikeNames[SFX_DIRT_BIKE_NAMES] = {
    {"accel", Sfx::SOUND_ACCEL},
    {"decel", Sfx::SOUND_DECEL},
    {"accel2", Sfx::SOUND_ACCEL2},
    {"decel2", Sfx::SOUND_DECEL2},
    {"freeWheel", Sfx::SOUND_FREEWHEEL},
};
NoteDef Sfx::s_roadBikeNames[SFX_ROAD_BIKE_NAMES] = {
    {"accel", Sfx::SOUND_ACCEL},
    {"acc2", Sfx::SOUND_ACCEL2},
    {"acc3", Sfx::SOUND_ACC3},
    {"acc4", Sfx::SOUND_ACC4},
    {"decel", Sfx::SOUND_DECEL},
    {"dec2", Sfx::SOUND_DECEL2},
    {"dec3", Sfx::SOUND_DEC3},
    {"dec4", Sfx::SOUND_DEC4},
};
NoteDef Sfx::s_menuNames[SFX_MENU_NAMES] = {
    {"back", Sfx::SOUND_BACK},
    {"cancel", Sfx::SOUND_CANCEL},
    {"clack", Sfx::SOUND_CLACK},
    {"continue", Sfx::SOUND_CONTINUE},
    {"deplett", Sfx::SOUND_DEPLETT},
    {"focus", Sfx::SOUND_FOCUS},
    {"glassbrk", Sfx::SOUND_GLASSBRK},
    {"select", Sfx::SOUND_SELECT},
    {"select2", Sfx::SOUND_SELECT2},
    {"title", Sfx::SOUND_TITLE},
    {"vent1", Sfx::SOUND_VENT1},
    {"tictic", Sfx::SOUND_TICTIC},
    {"mrwt", Sfx::SOUND_MRWT},
};
// The traffic tracks (14 and 15) are speed races with the traffic's bank
SfxBank Sfx::s_banks[SFX_BANKS] = {
    {(int)"traffic", Race::TRACK_SPEED, 0, 14, SFX_ROAD_BIKE_NAMES, Sfx::s_roadBikeNames},
    {(int)"traffic", Race::TRACK_SPEED, 0, 15, SFX_ROAD_BIKE_NAMES, Sfx::s_roadBikeNames},
    {(int)"cross1", Race::TRACK_MOTOCROSS, 0, SFX_TRACK_ANY, SFX_DIRT_BIKE_NAMES, Sfx::s_dirtBikeNames},
    {(int)"cross2", Race::TRACK_MOTOCROSS, 1, SFX_TRACK_ANY, SFX_DIRT_BIKE_NAMES, Sfx::s_dirtBikeNames},
    {(int)"scross1", Race::TRACK_SUPERCROSS, 0, SFX_TRACK_ANY, SFX_DIRT_BIKE_NAMES, Sfx::s_dirtBikeNames},
    {(int)"scross2", Race::TRACK_SUPERCROSS, 1, SFX_TRACK_ANY, SFX_DIRT_BIKE_NAMES, Sfx::s_dirtBikeNames},
    {(int)"fstyle", Race::TRACK_FREESTYLE, 0, SFX_TRACK_ANY, SFX_DIRT_BIKE_NAMES, Sfx::s_dirtBikeNames},
    {(int)"trial", Race::TRACK_TRIAL, 0, SFX_TRACK_ANY, SFX_DIRT_BIKE_NAMES, Sfx::s_dirtBikeNames},
    {(int)"speed1", Race::TRACK_SPEED, 0, SFX_TRACK_ANY, SFX_ROAD_BIKE_NAMES, Sfx::s_roadBikeNames},
    {(int)"speed2", Race::TRACK_SPEED, 1, SFX_TRACK_ANY, SFX_ROAD_BIKE_NAMES, Sfx::s_roadBikeNames},
    {(int)"dragster", Race::TRACK_DRAGSTER, 0, SFX_TRACK_ANY, SFX_ROAD_BIKE_NAMES, Sfx::s_roadBikeNames},
};
// clang-format on

// The channels' volumes (bikesound.cpp reads and writes them)
short Sfx::s_volumes[8] = {SFX_CHANNEL_VOLUME_MAX, SFX_CHANNEL_VOLUME_MAX,
                           SFX_CHANNEL_VOLUME_MAX, SFX_CHANNEL_VOLUME_MAX,
                           SFX_CHANNEL_VOLUME_MAX, SFX_CHANNEL_VOLUME_MAX,
                           SFX_CHANNEL_VOLUME_MAX, 0};
// The scene's sounds' instance (scenesound.cpp's class): its word is here,
// among the effects' settings
SceneSounds *SceneSounds::s_sounds = 0;
s8 Sfx::s_horn = 0;
s8 Sfx::s_twoPlayers = 0;
s8 Sfx::s_flagEmitters =
    0; // the track's reverb entry's first byte (sfx.h's SfxReverb)

void Sfx::Init(void) {
  gSndWorld.InitSpu();
  CdAudio::SetFadeSteps(CD_AUDIO_DEFAULT_FADE);
}

void Sfx::Quit(void) { gSndWorld.Quit(); }

void Sfx::Update(void) { gSndWorld.Frame(gTimer.m_frameRate); }

// Sfx::s_menuNames declared small: its address is one la

void Sfx::LoadMenu(void) {
  if (gSndWorld.LoadBank("data\\sounds\\menu.snd")) {
    gSndWorld.AddNotes(SFX_MENU_NAMES, s_menuNames);
    SndEngine::SetReverb(SPU_REV_MODE_STUDIO_C, 40);
    gSndWorld.reverb = 1;
  }
}

void Sfx::UnloadMenu(void) {
  gSndWorld.FreeBank();
  gSndWorld.reverb = 0;
}

// The sound table declared small: each address built from it is one la
inline SfxBank *Sfx::Banks(void) { return s_banks; }

SfxBank *Sfx::FindBank(int kind, int bike, int track) {
  SfxBank *bank = 0;
  u32 i;

  for (i = 0; i < SFX_BANKS; i++) {
    if (Banks()[i].m_kind == kind && Banks()[i].m_bike == bike &&
        (Banks()[i].m_track == SFX_TRACK_ANY || Banks()[i].m_track == track)) {
      bank = &Banks()[i];
      break;
    }
  }
  return bank;
}

// Sfx::s_raceNames and Sfx::s_reverbs declared small: their addresses are one
// la
inline SfxReverb *Sfx::Reverbs(void) { return s_reverbs; }

void Sfx::LoadRace(int kind, int bike, int track) {
  char path[256];
  SfxBank *bank = FindBank(kind, bike, track);
  u32 i;

  if (bank) {
    sprintf(path, "data\\sounds\\%s.snd", (char *)bank->m_name);
    if (gSndWorld.LoadBank(path)) {
      gSndWorld.AddNotes(bank->m_count, bank->m_names);
      gSndWorld.AddNotes(SFX_RACE_NAMES, s_raceNames);
    }
  }
  AddVolume(CHANNEL_MOTO, 0);
  gSndWorld.nListeners = 2; // one for each player
  s_flagEmitters = 0;
  for (i = 0; i < SFX_REVERBS; i++) {
    if (track == Reverbs()[i].m_track || kind == Reverbs()[i].m_kind) {
      s_flagEmitters = Reverbs()[i].m_flagEmitters;
      SndEngine::SetReverb(Reverbs()[i].m_type, Reverbs()[i].m_depth);
      break;
    }
  }
  s_raceBike = bike;
  s_kind = kind;
  s_track = track;
  s_horn = (u32)(track - 14) < 2; // the traffic tracks, 14 and 15
}

// The reverb by track or race kind (Sfx::LoadRace takes the first whose track
// or kind matches; the tracks' rows have kind Race::TRACK_NONE, which a traffic
// race matches with the first); the depths are tuning
// clang-format off
SfxReverb Sfx::s_reverbs[SFX_REVERBS] = {
    {1, Race::TRACK_NONE, 0, SPU_REV_MODE_STUDIO_B, 20},
    {1, Race::TRACK_NONE, 2, SPU_REV_MODE_STUDIO_B, 40},
    {1, Race::TRACK_NONE, 3, SPU_REV_MODE_STUDIO_B, 40},
    {1, Race::TRACK_NONE, 4, SPU_REV_MODE_STUDIO_A, 10},
    {0, Race::TRACK_NONE, 5, SPU_REV_MODE_OFF, 10},
    {1, Race::TRACK_NONE, 11, SPU_REV_MODE_STUDIO_B, 20},
    {1, Race::TRACK_NONE, 12, SPU_REV_MODE_STUDIO_B, 40},
    {1, Race::TRACK_NONE, 13, SPU_REV_MODE_STUDIO_B, 15},
    {0, Race::TRACK_SPEED, SFX_TRACK_ANY, SPU_REV_MODE_STUDIO_C, 60},
    {0, Race::TRACK_DRAGSTER, SFX_TRACK_ANY, SPU_REV_MODE_STUDIO_C, 60},
};
// clang-format on

void Sfx::UnloadRace(void) {
  SceneSounds::s_sounds = 0;
  gSndWorld.FreeBank();
}

void Sfx::SetTwoPlayers(u8 twoPlayers) { s_twoPlayers = twoPlayers; }

/* A sound started: on the banks if they have it, else on the channels. */
int Sfx::Play(int id, int vol) {
  int handle = -1;

  if (id != SOUND_NONE) {
    if (SceneSounds::s_sounds && SceneSounds::s_sounds->m_byId[id] != -1) {
      SceneSounds::s_sounds->Trigger(id);
    } else {
      handle = gSndWorld.Play(id, 0);
      gSndWorld.SetVolume(handle, vol);
      gSndWorld.Restart(handle);
    }
  }
  return handle;
}

void Sfx::Stop(int id) {
  if (id != SOUND_NONE) {
    gSndWorld.Stop(id);
  }
}

/* One of up to five sounds (the list ends at SOUND_NONE), picked at random. */
int Sfx::PlayRandom(int vol, int id1, int id2, int id3, int id4, int id5) {
  short ids[5];
  int count = 0;
  int handle;

  ids[0] = id1;
  ids[1] = id2;
  ids[2] = id3;
  ids[3] = id4;
  ids[4] = id5;
  while (ids[count] != SOUND_NONE) {
    count++;
  }
  vol = (vol * SFX_VOLUME_MAX) >> 8; // 0-0xFF to 0-SFX_VOLUME_MAX
  handle = gSndWorld.Play(ids[rand() % count], 0);
  gSndWorld.SetVolume(handle, vol);
  gSndWorld.Restart(handle);
  return handle;
}
