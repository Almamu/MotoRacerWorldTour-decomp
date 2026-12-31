#include "langimg/scenesound.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/bikesound.h"
#include "langimg/cdaudio.h"
#include "langimg/cobjet.h"
#include "langimg/controls.h"
#include "langimg/font.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/replay.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include "langimg/vecmath.h"
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

/* (docs/matching/issue-46-langimg-chunk45.md) */

int gReplayDesyncs = 0;

/* Three values packed into a word: 13 bits, 5 and 14 (-1 is
 * REPLAY_EVENT_VALUE_NONE). */
int ReplayEvent::Set(u32 frame, u32 kind, u32 value) {
  int ok = 0;

  if (frame < REPLAY_MAX_FRAMES) {
    if (value == (u32)-1) {
      value = REPLAY_EVENT_VALUE_NONE;
    }
    if (frame < REPLAY_EVENT_FRAME_LIMIT && kind < REPLAY_EVENT_KIND_LIMIT &&
        value < REPLAY_EVENT_VALUE_LIMIT) {
      m_frame = frame;
      m_kind = kind;
      m_value = value;
      ok = 1;
    }
  }
  return ok;
}

ReplayInput::ReplayInput() {
  m_stream.Clear();
  Clear();
}

/* The destructor. */
ReplayInput::~ReplayInput() {
  if (m_stream.HasBuffer()) {
    m_stream.Free();
  }
  m_stream.Free();
}

int ReplayInput::Alloc(int size, u32 *words, int cap, BitStreamBlock *blocks,
                       int bytes) {
  int ok = m_stream.Alloc(size, words, cap, blocks, bytes);

  m_stream.Rewind();
  return ok;
}

/* The table emptied. */
void ReplayInput::Clear() {
  gReplayDesyncs = 0;
  gGameState.m_debugBit.m_replayDesync = 0;
  m_recorded = 0;
  m_count = 0;
  m_played = 0;
  m_cursor = 0;
  m_size = 0;
  memset(&m_cur, 0, sizeof(m_cur));
  memset(&m_prev, 0, sizeof(m_prev));
  m_hasControls = 0;
  m_stream.Open(BitStream::MODE_WRITE);
}

/* The table reset. */
void ReplayInput::Rewind() {
  gReplayDesyncs = 0;
  gGameState.m_debugBit.m_replayDesync = 0;
  m_played = 0;
  m_cursor = 0;
  m_hasControls = 0;
  memset(&m_cur, 0, sizeof(m_cur));
  memset(&m_prev, 0, sizeof(m_prev));
  m_stream.Open(BitStream::MODE_READ);
}

/* The entry at the cursor, or 0 past the end. */
ReplayEvent *ReplayInput::Event() {
  ReplayEvent *event = 0;

  if (m_cursor < m_count) {
    event = &m_items[m_cursor];
  }
  return event;
}

/* An entry added; its index, or -1. */
int ReplayInput::AddEvent(u32 kind, u32 value) {
  int index = -1;

  if (m_count < REPLAY_MAX_EVENTS &&
      m_items[m_count].Set(m_recorded, kind, value)) {
    index = m_count++;
  }
  return index;
}

int ReplayInput::SetFrameTime(short ms) {
  if (m_recorded >= REPLAY_MAX_FRAMES) {
    return 0;
  }
  m_cur.m_time = ms;
  m_hasControls = 0;
  return 1;
}

int ReplayInput::SetControls(int held, BikeControls *controls) {
  if (m_recorded >= REPLAY_MAX_FRAMES) {
    return 0;
  }
  m_cur.m_steerAxis = controls->m_steerAxis;
  m_cur.m_throttleAxis = controls->m_throttleAxis;
  m_cur.m_held = held;
  m_cur.m_steer = controls->m_steer;
  m_cur.m_throttle = controls->m_throttle;
  m_cur.m_seqDone = controls->m_seqDone;
  m_cur.m_pitch = controls->m_pitch;
  m_cur.m_pitchAxis = controls->m_pitchAxis;
  m_hasControls = 1;
  return 1;
}

int ReplayInput::Record() {
  int ok = Write();

  m_recorded++;
  return ok;
}

/* The settings written to the stream, each field after a bit that keeps the
 * last one (as ReplayInput::Read reads them). */
int ReplayInput::Write() {
  int ok = 0;

  if (!m_stream.AtEnd()) {
    m_stream.Write(1, m_cur.m_parity);
    m_stream.Write(1, m_cur.m_steerAxis);
    m_stream.Write(1, m_cur.m_throttleAxis);
    m_stream.Write(1, m_cur.m_pitchAxis);
    if (m_cur.m_time == m_prev.m_time) {
      m_stream.Write(1, 0);
    } else {
      m_stream.Write(1, 1);
      m_stream.Write(8, m_cur.m_time);
    }
    if (m_cur.m_held == m_prev.m_held) {
      m_stream.Write(1, 1);
    } else {
      m_stream.Write(1, 0);
      m_stream.Write(16, m_cur.m_held);
    }
    if (m_cur.m_seqDone == m_prev.m_seqDone) {
      m_stream.Write(1, 1);
    } else {
      m_stream.Write(1, 0);
      m_stream.Write(8, m_cur.m_seqDone);
    }
    if ((*(u32 *)&m_cur.m_steer & 0xFFFFFF) ==
        (*(u32 *)&m_prev.m_steer & 0xFFFFFF)) {
      m_stream.Write(1, 1);
    } else {
      m_stream.Write(1, 0);
      m_stream.Write(8, m_cur.m_steer);
      m_stream.Write(8, m_cur.m_throttle);
      m_stream.Write(8, m_cur.m_pitch);
    }
    *(ReplayInputWords *)&m_prev = *(ReplayInputWords *)&m_cur;
    m_size = m_stream.Tell();
    if (!m_stream.AtEnd()) {
      ok = 1;
    }
  }
  return ok;
}

/* The next settings read from the stream: each field after a bit that keeps the
 * last one; nonzero if the stream goes on. */
int ReplayInput::Read() {
  m_cur.m_parity = m_stream.Read(1);
  m_cur.m_steerAxis = m_stream.Read(1);
  m_cur.m_throttleAxis = m_stream.Read(1);
  m_cur.m_pitchAxis = m_stream.Read(1);
  if (m_stream.Read(1)) {
    m_cur.m_time = m_stream.Read(8);
  }
  if (m_stream.Read(1)) {
    m_cur.m_held = m_prev.m_held;
  } else {
    m_cur.m_held = m_stream.Read(16);
  }
  if (m_stream.Read(1)) {
    m_cur.m_seqDone = m_prev.m_seqDone;
  } else {
    m_cur.m_seqDone = m_stream.Read(8);
  }
  if (m_stream.Read(1)) {
    m_cur.m_steer = m_prev.m_steer;
    m_cur.m_throttle = m_prev.m_throttle;
    m_cur.m_pitch = m_prev.m_pitch;
  } else {
    m_cur.m_steer = m_stream.Read(8);
    m_cur.m_throttle = m_stream.Read(8);
    m_cur.m_pitch = m_stream.Read(8);
  }
  *(ReplayInputWords *)&m_prev = *(ReplayInputWords *)&m_cur;
  return !m_stream.AtEnd();
}

/* The next entry's settings read back; the cursor past the entries of the
 * same time. */
int ReplayInput::Play(BikeControls *controls, short *time) {
  if (m_played >= m_recorded) {
    return 0;
  }
  if (!Read()) {
    return 0;
  }
  *time = m_cur.m_time;
  controls->Clear();
  controls->m_held = m_cur.m_held;
  controls->m_steer = m_cur.m_steer;
  controls->m_steerAxis = m_cur.m_steerAxis != 0;
  controls->m_throttle = m_cur.m_throttle;
  controls->m_throttleAxis = m_cur.m_throttleAxis != 0;
  controls->m_pitch = m_cur.m_pitch;
  controls->m_pitchAxis = m_cur.m_pitchAxis != 0;
  controls->m_seqDone = m_cur.m_seqDone;
  while (m_cursor < m_count - 1 &&
         (&m_items[m_cursor])[1].m_frame == m_played) {
    m_cursor++;
  }
  m_played++;
  return 1;
}

/* The parity of a vector's bits. */
int ReplayInput::BitParity(Vector3 v) {
  int bits = 0;
  int i;

  for (i = 0; i < 32; i++) {
    if ((v.vx >> i) & 1) {
      bits++;
    }
    if ((v.vy >> i) & 1) {
      bits++;
    }
    if ((v.vz >> i) & 1) {
      bits++;
    }
  }
  return bits & 1;
}

void ReplayInput::SetParity(CobjetMotoHumain *bike) {
  m_cur.m_parity = BitParity(bike->m_pos);
}

int ReplayInput::CheckParity(CobjetMotoHumain *bike) {
  int desync = 0;
  int parity;

  if (m_played >= m_recorded) {
    return 0;
  }
  parity = BitParity(bike->m_pos);
  if ((m_cur.m_parity && !parity) || (!m_cur.m_parity && parity)) {
    desync = 1;
  }
  if (desync) {
    gReplayDesyncs++;
  }
  return desync;
}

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
SceneSounds *SceneSounds::s_sounds = 0;
s8 Sfx::s_horn = 0;
s8 Sfx::s_twoPlayers = 0;
s8 Sfx::s_flagEmitters =
    0; // the track's reverb entry's first byte (sfx.h's SfxReverb)

void Sfx::Init(void) {
  gSndWorld.InitSpu();
  CdAudio::SetFadeSteps(CDAUDIO_DEFAULT_FADE);
}

void Sfx::Quit(void) { gSndWorld.Quit(); }

void Sfx::Update(void) { gSndWorld.Frame(gTimer.m_frameRate); }

// Sfx::s_menuNames declared small: its address is one la

void Sfx::LoadMenu(void) {
  if (gSndWorld.LoadBank("data\\sounds\\menu.snd")) {
    gSndWorld.AddNotes(SFX_MENU_NAMES, s_menuNames);
    SndSetReverb(SPU_REV_MODE_STUDIO_C, 40);
    gSndWorld.unk3 = 1;
  }
}

void Sfx::UnloadMenu(void) {
  gSndWorld.FreeBank();
  gSndWorld.unk3 = 0;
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
      SndSetReverb(Reverbs()[i].m_type, Reverbs()[i].m_depth);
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

/* Each group's ids to handles. */
void SceneSoundData::Resolve(SndWorld *world) {
  int i;
  int j;

  for (i = 0; i < m_groupCount; i++) {
    SceneSoundGroup *group = &m_groups[i];

    for (j = 0; j < group->m_count; j++) {
      group->m_handles[j] = world->FindNote(group->m_names[j]);
    }
  }
}

void SceneSoundData::StartUnowned(SceneSoundSet *set) {
  int i;
  int count = m_defCount;

  for (i = 0; i < count; i++) {
    SceneSoundDef *def = &m_defs[i];

    if (def->m_flags & SCENE_SOUND_DEF_FLAG_UNOWNED) {
      set->SceneSoundSet::Start(0, def);
    }
  }
}

void SceneSoundList::Clear() {
  m_obj = 0;
  m_def = 0;
  m_first = 0;
}

void SceneSoundList::Free() {
  SceneSoundVoice *voice = m_first;
  SceneSoundVoice *next;

  while (voice) {
    next = voice->m_next;
    voice->Stop();
    voice->m_bank = 0;
    voice->m_next = 0;
    voice = next;
  }
  Clear();
}

void SceneSoundList::Set(Cobjet *obj, SceneSoundDef *def,
                         SceneSoundVoice *first) {
  m_obj = obj;
  m_def = def;
  m_first = first;
}

int SceneSoundList::Used() { return m_first != 0; }

void SceneSoundList::Setup() {
  SceneSoundVoice *voice;

  for (voice = m_first; voice; voice = voice->m_next) {
    voice->Setup();
  }
}

void SceneSoundList::Stop() {
  SceneSoundVoice *voice;

  for (voice = m_first; voice; voice = voice->m_next) {
    voice->Stop();
  }
}

void SceneSoundList::Trigger() {
  SceneSoundVoice *voice;

  for (voice = m_first; voice; voice = voice->m_next) {
    voice->m_state = SceneSoundVoice::STATE_READY;
  }
}

void SceneSoundList::Update(Camera *cam) {
  SceneSoundVoice *voice = m_first;
  Cobjet *obj = m_obj;

  for (; voice; voice = voice->m_next) {
    Vector3 *pos = 0;
    int on = 1;

    if (obj) {
      on = obj->m_flags & Cobjet::FLAG_SHOWN;
      pos = &obj->m_pos;
    }
    voice->SceneSoundVoice::Update(on, pos, cam);
  }
}

void SceneSoundSet::Setup() {
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_LISTS; i++) {
    m_lists[i].SceneSoundList::Setup();
  }
}

void SceneSoundSet::Stop() {
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_LISTS; i++) {
    m_lists[i].SceneSoundList::Stop();
  }
}

/* An entry's nodes taken from the free ones into the first empty list; the
 * list's index, or -1. */
int SceneSoundSet::Start(Cobjet *obj, SceneSoundDef *def) {
  int list = -1;
  u32 i;
  u32 j;

  for (i = 0; i < SCENESOUND_MAX_LISTS; i++) {
    if (!m_lists[i].Used()) {
      SceneSoundVoice *voice = m_voices;
      SceneSoundVoice *prev = 0;
      SceneSoundBank *bank = def->m_banks;
      int left = def->m_count;

      for (j = 0; j < SCENESOUND_MAX_VOICES; j++, voice++) {
        if (!voice->m_bank) {
          voice->m_bank = bank;
          bank++;
          voice->m_next = prev;
          voice->m_nextDef = 0;
          prev = voice;
          if (--left == 0) {
            break;
          }
        }
      }
      m_lists[i].Set(obj, def, prev);
      m_lists[i].SceneSoundList::Setup();
      list = i;
      break;
    }
  }
  return list;
}

/* The lists of a context emptied. */
void SceneSoundSet::FreeFor(Cobjet *obj) {
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_LISTS; i++) {
    if (m_lists[i].m_obj == obj) {
      m_lists[i].SceneSoundList::Free();
    }
  }
}

void SceneSoundSet::Update(Camera *cam) {
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_LISTS; i++) {
    if (m_lists[i].Used()) {
      m_lists[i].SceneSoundList::Update(cam);
    }
  }
}

void SceneSounds::Resolve(SndWorld *world) {
  u32 i;

  m_data->Resolve(world);
  for (i = 0; i < SCENESOUND_MAX_SETS; i++) {
    m_data->StartUnowned(&m_sets[i]);
  }
}

void SceneSounds::Setup() {
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_SETS; i++) {
    m_sets[i].SceneSoundSet::Setup();
  }
}

void SceneSounds::Stop() {
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_SETS; i++) {
    m_sets[i].SceneSoundSet::Stop();
  }
}

int SceneSounds::StartIn(Cobjet *obj, int player) {
  int started = 0;
  int sound = obj->m_sound;

  if (sound != -1) {
    SceneSoundDef *def = &m_data->m_defs[sound];
    started = m_sets[player].SceneSoundSet::Start(obj, def) != -1;
  }
  return started;
}

void SceneSounds::FreeIn(Cobjet *obj, int player) {
  m_sets[player].FreeFor(obj);
}

/* A sound in both banks. */
int SceneSounds::Start(Cobjet *obj) {
  int started = 1;
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_SETS; i++) {
    if (!StartIn(obj, i)) {
      started = 0;
      break;
    }
  }
  return started;
}

/* Was chunk_46's head: the scene's sounds
 * (docs/matching/issue-47-langimg-chunk46.md) */

void SceneSounds::Free(Cobjet *obj) {
  u32 i;

  for (i = 0; i < SCENESOUND_MAX_SETS; i++) {
    FreeIn(obj, i);
  }
}

void SceneSounds::Update(int player, Camera *cam) {
  s_player = player;
  m_sets[player].SceneSoundSet::Update(cam);
  s_player = -1;
}

void SceneSounds::Trigger(int id) {
  SceneSoundSet *set;
  u32 i;

  if (m_byId[id] != -1) {
    for (i = 0, set = m_sets; i < SCENESOUND_MAX_SETS; i++, set++) {
      (&set->m_lists[m_byId[id]])->SceneSoundList::Trigger();
    }
  }
}

/* A voice set up from its bank's next definition, its values spread at
 * random. */
void SceneSoundVoice::Setup() {
  SceneSoundVoiceDef *def = m_def;
  int now;

  m_handle = -1;
  m_stopped = 1;
  now = gTimer.m_now.m_t;
  m_state = STATE_DELAY;
  m_pitch = ONE;
  m_start = now;
  if (def) {
    u16 *sample;

    def = m_bank->m_defs[m_nextDef++];
    if (m_nextDef == m_bank->m_count) {
      m_nextDef = 0;
    }
    if (def->m_flags & SceneSoundVoiceDef::FLAG_DELAY_REPEATS) {
      m_state = STATE_READY;
    }
    if (def->m_flags & SceneSoundVoiceDef::FLAG_WAIT_TRIGGER) {
      m_state = STATE_WAIT_TRIGGER;
    }
    sample = def->m_samples;
    if (def->m_sampleCount) {
      sample += rand() % def->m_sampleCount;
    }
    m_sample = *sample;
    {
      int pitch = def->m_pitch;

      if (def->m_pitchSpread) {
        pitch += rand() % def->m_pitchSpread;
      }
      m_pitch = pitch;
    }
    {
      int delay = def->m_delay;

      if (def->m_delaySpread) {
        delay += rand() % def->m_delaySpread;
      }
      m_delay = delay;
    }
    {
      int hold = def->m_hold;

      if (def->m_holdSpread) {
        hold += rand() % def->m_holdSpread;
      }
      m_hold = hold;
    }
    {
      int repeats = def->m_repeats;

      if (def->m_repeatSpread) {
        repeats += rand() % def->m_repeatSpread;
      }
      m_repeats = repeats;
    }
  }
  m_volume = def->m_volume;
  m_curPitch = m_pitch;
  m_pan = SFX_PAN_CENTRE;
  m_def = def;
  m_dist = 0;
  m_near = 0;
  m_lastPos.Zero();
}

/* The voice's volume, pitch and envelope set from its definition. */
void SceneSoundVoice::Apply() {
  SndParams params;

  if (m_handle != -1) {
    SceneSoundVoiceDef *def = m_def;
    // the mask's bits: the volume's, the pitch's and the distances' (the
    // engine's SndParams, its fields' comments)
    params.mask = 1;
    params.volume = m_volume;
    params.mask |= 8;
    params.pitch = m_pitch;
    params.mask |= 0x80;
    params.unk14 = def->m_minDist << 12;
    params.unk18 = def->m_maxDist << 12;
    gSndWorld.SetParams(m_handle, &params);
  }
}

// Whether x is 0, as a value: written in place, GCC branched to pick the mode's
// two constants where the original computes it with sltiu
static inline int IsZero(int x) { return x == 0; }

/* The voice started. */
void SceneSoundVoice::Start() {
  u16 flags;

  m_handle = -1;
  m_stopped = 1;
  flags = m_def->m_flags;
  // flags 2 and 4: placed in the world, with the engine's mode bits 0x56 and
  // 0x800 (unnamed in the engine) unless 4
  if (flags & 6) {
    m_handle = gSndWorld.Play(m_sample, (IsZero(flags & 4) << 11) | 0x56);
  } else {
    m_handle = gSndWorld.Play(m_sample, 0);
  }
  Apply();
  gSndWorld.Restart(m_handle);
  m_stopped = 0;
}

void SceneSoundVoice::Stop() {
  if (!m_stopped) {
    if (m_handle != -1) {
      gSndWorld.Stop(m_handle);
      m_handle = -1;
    }
    m_stopped = 1;
  }
}

// Sounds heard from pos, facing nowhere
inline void SndWorld::ListenFrom(Vector3 *pos) {
  earPos = pos;
  earDir = 0;
}

/* A voice's update: stopped when too far, its tremolo and envelope stepped by
 * its state. */
void SceneSoundVoice::Update(int on, Vector3 *pos, Camera *cam) {
  SceneSoundVoice *voice = this;

  SceneSoundVoiceDef *def = voice->m_def;

  if (def) {
    int dist = 0;
    int near = 0;
    int now;
    u32 elapsed;
    int vol;
    int start;

    voice->m_pan = def->m_pan;
    start = voice->m_start;
    gSndWorld.ListenFrom(pos);
    now = gTimer.m_now.m_t;
    elapsed = now - start;
    if (def->m_flags & 6) { // placed in the world (SceneSoundVoiceDef)
      Vector3 fromCamera;
      Vector3 offset = *pos - cam->m_pos;

      fromCamera.Set(offset);
      dist = fromCamera.Length();
      if ((def->m_maxDist << 12) < dist) {
        on = 0;
      }
    }
    if (on && !voice->m_wasOn) {
      voice->Setup();
    }
    if (def->m_flags & SceneSoundVoiceDef::FLAG_NEAR) {
      // the entry as a sum (indexed, the registers differ)
      Vector3 fromBike =
          (gRace->m_race->m_entries + SceneSounds::s_player)->m_bike->m_pos -
          *pos;

      near = fromBike.Length();
    }
    if (!on) {
      voice->Stop();
    } else {
      if ((def->m_flags & SceneSoundVoiceDef::FLAG_RESTART) &&
          voice->m_state == STATE_HOLD && voice->m_stopped) {
        voice->Start();
      }
      vol = def->m_volume;
      if (def->m_flags & SceneSoundVoiceDef::FLAG_TREMOLO) {
        int period = def->m_tremPeriod;
        int phase = 0;

        if (period) {
          if (period < 0) {
            period = -period;
            phase = DEGREES(180);
          }
          vol +=
              (def->m_tremDepth *
               rcossin_tbl[(phase + MulDiv64(elapsed, DEGREES(360), period)) &
                           0xFFF][0]) >>
              12;
        }
      }
      // The empty case far out (dropped, its code the default's) keeps GCC from
      // a jump table: the original tests the states with a tree
      switch (voice->m_state) {
      case 0xFF:
        break;
      case STATE_DELAY:
        if ((u32)voice->m_delay < elapsed) {
          voice->m_state = STATE_READY;
        }
        break;
      case STATE_READY:
        if (def->m_flags & SceneSoundVoiceDef::FLAG_NEAR) {
          int limit = def->m_nearLimit << 12;

          if (limit < voice->m_near && limit >= near) {
            voice->m_state = STATE_START;
          }
        } else {
          voice->m_state = STATE_START;
        }
        break;
      case STATE_START:
        voice->m_start = now;
        if (def->m_flags & SceneSoundVoiceDef::FLAG_ATTACK) {
          vol = 0;
          voice->m_state = STATE_ATTACK;
        } else {
          voice->m_state = STATE_HOLD;
        }
        if (def->m_flags & SceneSoundVoiceDef::FLAG_RANDOM_PAN) {
          voice->m_pan = rand() % 128 - SFX_PAN_CENTRE;
        }
        if (on) {
          voice->Start();
        }
        break;
      case STATE_ATTACK: {
        int attackVol = elapsed * vol / def->m_attack;

        if (vol < attackVol) {
          attackVol = vol;
        }
        vol = attackVol;
        if (def->m_flags & SceneSoundVoiceDef::FLAG_PITCH_ENVELOPE) {
          voice->m_curPitch =
              voice->m_pitch + elapsed * def->m_pitchSpread / def->m_attack;
        }
        if ((u32)def->m_attack < elapsed) {
          voice->m_start = now;
          voice->m_state = STATE_HOLD;
        }
        break;
      }
      case STATE_HOLD:
        if (!(def->m_flags & SceneSoundVoiceDef::FLAG_HOLD_ALWAYS)) {
          if (def->m_flags & SceneSoundVoiceDef::FLAG_HOLD_SAMPLE) {
            if (!gSndWorld.IsPlaying(voice->m_handle)) {
              voice->m_state = STATE_STOP;
              voice->m_start = now;
            }
          } else if ((u32)voice->m_hold < elapsed) {
            voice->m_state = (def->m_flags & SceneSoundVoiceDef::FLAG_RELEASE)
                                 ? STATE_RELEASE
                                 : STATE_STOP;
            voice->m_start = now;
          }
        }
        if (def->m_flags & SceneSoundVoiceDef::FLAG_SPEED) {
          int moved, pitchScale, speedVolume;

          Vector3 step = voice->m_lastPos - *pos;

          // the distance moved since the last frame (4.12): the pitch from 0.4
          // to 1.3 up to 2.5, the volume from 0.1 up to full by 0.6
          moved = step.Length();
          if (moved > 0) {
            if (moved < FIXED(2.5)) {
              pitchScale = moved * FIXED(0.9) / FIXED(2.5) + FIXED(0.4);
            } else {
              pitchScale = FIXED(1.3);
            }
          } else {
            pitchScale = FIXED(0.4);
          }
          speedVolume = 0;
          if (moved > FIXED(0.1)) {
            if (moved < FIXED(0.6)) {
              speedVolume = (moved - FIXED(0.1)) * SFX_VOLUME_MAX / FIXED(0.5);
            } else {
              speedVolume = SFX_VOLUME_MAX;
            }
          }
          vol = speedVolume;
          voice->m_curPitch = (voice->m_pitch * pitchScale) >> 12;
        }
        if (def->m_flags & SceneSoundVoiceDef::FLAG_VIBRATO) {
          voice->m_curPitch =
              voice->m_pitch +
              def->m_pitchSpread *
                  rcossin_tbl[((elapsed << 12) / def->m_hold) & 0xFFF][0];
        }
        break;
      case STATE_RELEASE: {
        int releaseVol = 0;

        if ((u32)def->m_release < elapsed) {
          voice->m_start = now;
          voice->m_state = STATE_STOP;
        } else {
          if (def->m_flags & SceneSoundVoiceDef::FLAG_PITCH_ENVELOPE) {
            voice->m_curPitch = voice->m_pitch + (def->m_release - elapsed) *
                                                     def->m_pitchSpread /
                                                     def->m_release;
          }
          releaseVol = (def->m_release - (int)elapsed) * vol / def->m_release;
        }
        vol = releaseVol;
        break;
      }
      case STATE_STOP:
        voice->m_start = now;
        voice->m_state = (def->m_flags & SceneSoundVoiceDef::FLAG_DELAY_REPEATS)
                             ? STATE_REPEAT_DELAY
                             : STATE_REPEAT;
        voice->Stop();
        break;
      case STATE_REPEAT_DELAY:
        if (elapsed < (u32)voice->m_delay) {
          voice->m_state = STATE_REPEAT;
        }
        break;
      case STATE_REPEAT:
        if (--voice->m_repeats > 0) {
          voice->m_state = STATE_START;
        } else {
          voice->Setup();
        }
        break;
      }
      voice->m_volume = vol;
      voice->Apply();
    }
    voice->m_dist = dist;
    voice->m_near = near;
    voice->m_wasOn = on;
    if (pos) {
      voice->m_lastPos.Set(*pos);
    }
  }
}

void SceneSounds::ResolveNames(void) { s_sounds->Resolve(&gSndWorld); }

void SceneSounds::SetupAll(void) { s_sounds->Setup(); }

void SceneSounds::StopAll(void) { s_sounds->Stop(); }

void SceneSounds::UpdatePlayer(int i, Camera *cam) { s_sounds->Update(i, cam); }

void SceneSounds::StartFor(Cobjet *a) { s_sounds->Start(a); }

void SceneSounds::StopFor(Cobjet *a) { s_sounds->Free(a); }

/* The file's last data (0x800C7F90): the scene's sounds' player. The next
 * file's colours follow. */
int SceneSounds::s_player = -1;
