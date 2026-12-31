#include "langimg/scenesound.h"
#include "cdaudio.h"
#include "common.h"
#include "langimg/bike.h"
#include "langimg/bikesound.h"
#include "langimg/cobjet.h"
#include "langimg/controls.h"
#include "langimg/font.h"
#include "langimg/motobase.h"
#include "langimg/mr3.h"
#include "langimg/replay.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "match.h"
#include "mulshift.h"
#include <inline_c.h>
#include <memory.h>
#include <stdio.h>
#include <stdlib.h>

/* (docs/matching/issue-46-langimg-chunk45.md) */

int gReplayDesyncs = 0;

/* Three values packed into a word: 13 bits, 5 and 14 (-1 is 0x3FFF). */
int ReplayEvent::Set(u32 a, u32 b, u32 c) {
  int r = 0;

  if (a < 8000) {
    if (c == (u32)-1) {
      c = 0x3FFF;
    }
    if (a < 0x2000 && b < 0x20 && c < 0x4000) {
      m_a = a;
      m_b = b;
      m_c = c;
      r = 1;
    }
  }
  return r;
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

int ReplayInput::Alloc(int a, u32 *words, int c, BitStreamBlock *d, int e) {
  int r = m_stream.Alloc(a, words, c, d, e);

  m_stream.Rewind();
  return r;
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
  memset(&m_cur, 0, 12);
  memset(&m_prev, 0, 12);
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
  memset(&m_cur, 0, 12);
  memset(&m_prev, 0, 12);
  m_stream.Open(BitStream::MODE_READ);
}

/* The entry at the cursor, or 0 past the end. */
ReplayEvent *ReplayInput::Event() {
  ReplayEvent *r = 0;

  if (m_cursor < m_count) {
    r = &m_items[m_cursor];
  }
  return r;
}

/* An entry added; its index, or -1. */
int ReplayInput::AddEvent(u32 b, u32 c) {
  int r = -1;

  if (m_count < 0x100 && m_items[m_count].Set(m_recorded, b, c)) {
    r = m_count++;
  }
  return r;
}

int ReplayInput::SetFrameTime(short s) {
  if (m_recorded >= 8000) {
    return 0;
  }
  m_cur.m_time = s;
  m_hasControls = 0;
  return 1;
}

int ReplayInput::SetControls(int a, BikeControls *d) {
  if (m_recorded >= 8000) {
    return 0;
  }
  m_cur.m_steerAxis = d->m_steerAxis;
  m_cur.m_throttleAxis = d->m_throttleAxis;
  m_cur.m_held = a;
  m_cur.m_steer = d->m_steer;
  m_cur.m_throttle = d->m_throttle;
  m_cur.m_seqDone = d->m_seqDone;
  m_cur.m_pitch = d->m_pitch;
  m_cur.m_pitchAxis = d->m_pitchAxis;
  m_hasControls = 1;
  return 1;
}

int ReplayInput::Record() {
  int r = Write();

  m_recorded++;
  return r;
}

/* The settings written to the stream, each field after a bit that keeps the
 * last one (as ReplayInput::Read reads them). */
int ReplayInput::Write() {
  int r = 0;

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
      r = 1;
    }
  }
  return r;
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
int ReplayInput::Play(BikeControls *d, short *out) {
  if (m_played >= m_recorded) {
    return 0;
  }
  if (!Read()) {
    return 0;
  }
  *out = m_cur.m_time;
  d->Clear();
  d->m_held = m_cur.m_held;
  d->m_steer = m_cur.m_steer;
  d->m_steerAxis = m_cur.m_steerAxis != 0;
  d->m_throttle = m_cur.m_throttle;
  d->m_throttleAxis = m_cur.m_throttleAxis != 0;
  d->m_pitch = m_cur.m_pitch;
  d->m_pitchAxis = m_cur.m_pitchAxis != 0;
  d->m_seqDone = m_cur.m_seqDone;
  while (m_cursor < m_count - 1 && (&m_items[m_cursor])[1].m_a == m_played) {
    m_cursor++;
  }
  m_played++;
  return 1;
}

/* The parity of a vector's bits. */
int ReplayInput::BitParity(Vector3 v) {
  int n = 0;
  int i;

  for (i = 0; i < 32; i++) {
    if ((v.vx >> i) & 1) {
      n++;
    }
    if ((v.vy >> i) & 1) {
      n++;
    }
    if ((v.vz >> i) & 1) {
      n++;
    }
  }
  return n & 1;
}

void ReplayInput::SetParity(CobjetMotoHumain *s) {
  m_cur.m_parity = BitParity(s->m_pos);
}

int ReplayInput::CheckParity(CobjetMotoHumain *s) {
  int r = 0;
  int p;

  if (m_played >= m_recorded) {
    return 0;
  }
  p = BitParity(s->m_pos);
  if ((m_cur.m_parity && !p) || (!m_cur.m_parity && p)) {
    r = 1;
  }
  if (r) {
    gReplayDesyncs++;
  }
  return r;
}

/* The sound effects' names by bank: the names every race adds, the bikes'
   two sets, the menu's, and the banks. Some names are in several tables
   (Sfx::s_menuNames has most of Sfx::s_raceNames' first names, the bike sets
   share "accel" and "decel") or twice in one (Sfx::s_banks' "traffic"): one
   object each, as the file is built without -fwritable-strings (identical
   literals merged, written where first used). */
// clang-format off
NoteDef Sfx::s_raceNames[94] = {
    {"back", 0},
    {"cancel", 1},
    {"clack", 2},
    {"continue", 3},
    {"deplett", 4},
    {"focus", 5},
    {"select", 7},
    {"tictic", 10},
    {"land1", 96},
    {"land2", 97},
    {"choc1", 92},
    {"choc2", 93},
    {"choc_grave", 94},
    {"rouleman", 95},
    {"derap", 84},
    {"crash", 87},
    {"wheel", 88},
    {"wheel2", 89},
    {"wheel3", 90},
    {"brake1", 85},
    {"brake2", 86},
    {"herbe", 98},
    {"vibre", 100},
    {"terre", 101},
    {"pont_bois", 102},
    {"criss", 99},
    {"horn", 103},
    {"lfo", 104},
    {"cri1", 105},
    {"cri2", 106},
    {"cri3", 107},
    {"cri4", 108},
    {"chute_pilote", 109},
    {"glisse", 110},
    {"start", 66},
    {"start2", 67},
    {"alarm", 68},
    {"checkpoint", 69},
    {"finish", 70, 1},
    {"idle", 72},
    {"idle2", 73},
    {"b18", 13},
    {"b19", 14},
    {"b20", 15},
    {"b21", 16},
    {"b22", 17},
    {"b23", 18},
    {"b24", 19},
    {"b25", 20},
    {"b26", 21},
    {"b27", 22},
    {"b28", 23},
    {"b29", 24},
    {"b30", 25},
    {"b31", 26},
    {"b32", 27},
    {"b33", 28},
    {"b34", 29},
    {"b35", 30},
    {"b36", 31},
    {"b37", 32},
    {"b38", 33},
    {"b39", 34},
    {"b40", 35},
    {"b41", 36},
    {"three", 37},
    {"two", 38},
    {"one", 39},
    {"go", 40},
    {"timeout", 41},
    {"tryagain", 42},
    {"wrongway", 43},
    {"racecompleted", 47},
    {"raceover", 48},
    {"bestlap", 52},
    {"finallap", 56},
    {"gameover", 57},
    {"newrecord", 58},
    {"youwin", 53},
    {"youlose", 54},
    {"winner", 45},
    {"topspeed", 44},
    {"a6", 55},
    {"a47", 51},
    {"a17", 46},
    {"a45", 49},
    {"a46", 50},
    {"a54", 63},
    {"a60", 59},
    {"a58", 60},
    {"a57", 61},
    {"a56", 62},
    {"a55", 64},
    {"a59", 65},
};
NoteDef Sfx::s_dirtBikeNames[5] = {
    {"accel", 74},
    {"decel", 78},
    {"accel2", 75},
    {"decel2", 79},
    {"freeWheel", 83},
};
NoteDef Sfx::s_roadBikeNames[8] = {
    {"accel", 74},
    {"acc2", 75},
    {"acc3", 76},
    {"acc4", 77},
    {"decel", 78},
    {"dec2", 79},
    {"dec3", 80},
    {"dec4", 81},
};
NoteDef Sfx::s_menuNames[13] = {
    {"back", 0},
    {"cancel", 1},
    {"clack", 2},
    {"continue", 3},
    {"deplett", 4},
    {"focus", 5},
    {"glassbrk", 6},
    {"select", 7},
    {"select2", 11},
    {"title", 8},
    {"vent1", 9},
    {"tictic", 10},
    {"mrwt", 12},
};
SfxBank Sfx::s_banks[11] = {
    {(int)"traffic", 5, 0, 14, 8, Sfx::s_roadBikeNames},
    {(int)"traffic", 5, 0, 15, 8, Sfx::s_roadBikeNames},
    {(int)"cross1", 1, 0, -1, 5, Sfx::s_dirtBikeNames},
    {(int)"cross2", 1, 1, -1, 5, Sfx::s_dirtBikeNames},
    {(int)"scross1", 2, 0, -1, 5, Sfx::s_dirtBikeNames},
    {(int)"scross2", 2, 1, -1, 5, Sfx::s_dirtBikeNames},
    {(int)"fstyle", 4, 0, -1, 5, Sfx::s_dirtBikeNames},
    {(int)"trial", 3, 0, -1, 5, Sfx::s_dirtBikeNames},
    {(int)"speed1", 5, 0, -1, 8, Sfx::s_roadBikeNames},
    {(int)"speed2", 5, 1, -1, 8, Sfx::s_roadBikeNames},
    {(int)"dragster", 6, 0, -1, 8, Sfx::s_roadBikeNames},
};
// clang-format on

// The channels' volumes (bikesound.cpp reads and writes them)
short Sfx::s_volumes[8] = {0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0};
SceneSounds *SceneSounds::s_sounds = 0;
s8 Sfx::s_horn = 0;
s8 Sfx::s_twoPlayers = 0;
s8 Sfx::s_flagEmitters =
    0; // the track's reverb entry's first byte (sfx.h's SfxReverb)

void Sfx::Init(void) {
  gSndWorld.InitSpu();
  CdDaSetFadeSteps(5);
}

void Sfx::Quit(void) { gSndWorld.Quit(); }

void Sfx::Update(void) { gSndWorld.Frame(gTimer.m_frameRate); }

// Sfx::s_menuNames declared small: its address is one la

void Sfx::LoadMenu(void) {
  if (gSndWorld.LoadBank("data\\sounds\\menu.snd")) {
    gSndWorld.AddNotes(13, s_menuNames);
    SndSetReverb(4, 40);
    gSndWorld.unk3 = 1;
  }
}

void Sfx::UnloadMenu(void) {
  gSndWorld.FreeBank();
  gSndWorld.unk3 = 0;
}

// The sound table declared small: each address built from it is one la
inline SfxBank *Sfx::Banks(void) { return s_banks; }

SfxBank *Sfx::FindBank(int a, int b, int c) {
  SfxBank *r = 0;
  u32 i;

  for (i = 0; i < 11; i++) {
    if (Banks()[i].m_kind == a && Banks()[i].m_bike == b &&
        (Banks()[i].m_track == -1 || Banks()[i].m_track == c)) {
      r = &Banks()[i];
      break;
    }
  }
  return r;
}

// Sfx::s_raceNames and Sfx::s_reverbs declared small: their addresses are one
// la
inline SfxReverb *Sfx::Reverbs(void) { return s_reverbs; }

void Sfx::LoadRace(int a, int b, int c) {
  char buf[256];
  SfxBank *d = FindBank(a, b, c);
  u32 i;

  if (d) {
    sprintf(buf, "data\\sounds\\%s.snd", (char *)d->m_name);
    if (gSndWorld.LoadBank(buf)) {
      gSndWorld.AddNotes(d->m_count, d->m_names);
      gSndWorld.AddNotes(0x5E, s_raceNames);
    }
  }
  AddVolume(0, 0);
  gSndWorld.nListeners = 2;
  s_flagEmitters = 0;
  for (i = 0; i < 10; i++) {
    if (c == Reverbs()[i].m_track || a == Reverbs()[i].m_kind) {
      s_flagEmitters = Reverbs()[i].m_flagEmitters;
      SndSetReverb(Reverbs()[i].m_type, Reverbs()[i].m_depth);
      break;
    }
  }
  s_raceBike = b;
  s_kind = a;
  s_track = c;
  s_horn = (u32)(c - 14) < 2;
}

// The reverb by race kind or track (Sfx::LoadRace)
// clang-format off
SfxReverb Sfx::s_reverbs[10] = {
    {1, 0, 0, 3, 20}, {1, 0, 2, 3, 40}, {1, 0, 3, 3, 40}, {1, 0, 4, 2, 10}, {0, 0, 5, 0, 10},
    {1, 0, 11, 3, 20}, {1, 0, 12, 3, 40}, {1, 0, 13, 3, 15}, {0, 5, -1, 4, 60}, {0, 6, -1, 4, 60},
};
// clang-format on

void Sfx::UnloadRace(void) {
  SceneSounds::s_sounds = 0;
  gSndWorld.FreeBank();
}

void Sfx::SetTwoPlayers(u8 c) { s_twoPlayers = c; }

/* A sound started: on the banks if they have it, else on the channels. */
int Sfx::Play(int id, int a) {
  int r = -1;

  if (id != -1) {
    if (SceneSounds::s_sounds && SceneSounds::s_sounds->m_byId[id] != -1) {
      SceneSounds::s_sounds->Trigger(id);
    } else {
      r = gSndWorld.Play(id, 0);
      gSndWorld.SetVolume(r, a);
      gSndWorld.Restart(r);
    }
  }
  return r;
}

void Sfx::Stop(int id) {
  if (id != -1) {
    gSndWorld.Stop(id);
  }
}

/* One of up to five sounds (the list ends at -1), picked at random. */
int Sfx::PlayRandom(int vol, int a, int b, int c, int d, int e) {
  short ids[5];
  int n = 0;
  int h;

  ids[0] = a;
  ids[1] = b;
  ids[2] = c;
  ids[3] = d;
  ids[4] = e;
  while (ids[n] != -1) {
    n++;
  }
  vol = (vol * 127) >> 8;
  h = gSndWorld.Play(ids[rand() % n], 0);
  gSndWorld.SetVolume(h, vol);
  gSndWorld.Restart(h);
  return h;
}

/* Each group's ids to handles. */
void SceneSoundData::Resolve(SndWorld *a) {
  int i;
  int j;

  for (i = 0; i < m_groupCount; i++) {
    SceneSoundGroup *g = &m_groups[i];

    for (j = 0; j < g->m_count; j++) {
      g->m_handles[j] = a->FindNote(g->m_names[j]);
    }
  }
}

void SceneSoundData::StartUnowned(SceneSoundSet *b) {
  int i;
  int n = m_defCount;

  for (i = 0; i < n; i++) {
    SceneSoundDef *e = &m_defs[i];

    if (e->m_flags & SceneSoundDef::FLAG_UNOWNED) {
      b->SceneSoundSet::Start(0, e);
    }
  }
}

void SceneSoundList::Clear() {
  m_obj = 0;
  m_def = 0;
  m_first = 0;
}

void SceneSoundList::Free() {
  SceneSoundVoice *p = m_first;
  SceneSoundVoice *n;

  while (p) {
    n = p->m_next;
    p->Stop();
    p->m_bank = 0;
    p->m_next = 0;
    p = n;
  }
  Clear();
}

void SceneSoundList::Set(Cobjet *c, SceneSoundDef *e, SceneSoundVoice *n) {
  m_obj = c;
  m_def = e;
  m_first = n;
}

int SceneSoundList::Used() { return m_first != 0; }

void SceneSoundList::Setup() {
  SceneSoundVoice *p;

  for (p = m_first; p; p = p->m_next) {
    p->Setup();
  }
}

void SceneSoundList::Stop() {
  SceneSoundVoice *p;

  for (p = m_first; p; p = p->m_next) {
    p->Stop();
  }
}

void SceneSoundList::Trigger() {
  SceneSoundVoice *p;

  for (p = m_first; p; p = p->m_next) {
    p->m_state = SceneSoundVoice::STATE_READY;
  }
}

void SceneSoundList::Update(Camera *cam) {
  SceneSoundVoice *p = m_first;
  Cobjet *c = m_obj;

  for (; p; p = p->m_next) {
    Vector3 *d = 0;
    int f = 1;

    if (c) {
      f = c->m_flags & Cobjet::FLAG_SHOWN;
      d = &c->m_pos;
    }
    p->SceneSoundVoice::Update(f, d, cam);
  }
}

void SceneSoundSet::Setup() {
  u32 i;

  for (i = 0; i < 16; i++) {
    m_lists[i].SceneSoundList::Setup();
  }
}

void SceneSoundSet::Stop() {
  u32 i;

  for (i = 0; i < 16; i++) {
    m_lists[i].SceneSoundList::Stop();
  }
}

/* An entry's nodes taken from the free ones into the first empty list; the
 * list's index, or -1. */
int SceneSoundSet::Start(Cobjet *c, SceneSoundDef *e) {
  int r = -1;
  u32 i;
  u32 j;

  for (i = 0; i < 16; i++) {
    if (!m_lists[i].Used()) {
      SceneSoundVoice *nd = m_voices;
      SceneSoundVoice *prev = 0;
      u8 *d = e->m_banks;
      int k = e->m_count;

      for (j = 0; j < 16; j++, nd++) {
        if (!nd->m_bank) {
          nd->m_bank = (SceneSoundBank *)d;
          d += 8;
          nd->m_next = prev;
          nd->m_nextDef = 0;
          prev = nd;
          if (--k == 0) {
            break;
          }
        }
      }
      m_lists[i].Set(c, e, prev);
      m_lists[i].SceneSoundList::Setup();
      r = i;
      break;
    }
  }
  return r;
}

/* The lists of a context emptied. */
void SceneSoundSet::FreeFor(Cobjet *c) {
  u32 i;

  for (i = 0; i < 16; i++) {
    if (m_lists[i].m_obj == c) {
      m_lists[i].SceneSoundList::Free();
    }
  }
}

void SceneSoundSet::Update(Camera *cam) {
  u32 i;

  for (i = 0; i < 16; i++) {
    if (m_lists[i].Used()) {
      m_lists[i].SceneSoundList::Update(cam);
    }
  }
}

void SceneSounds::Resolve(SndWorld *a) {
  u32 i;

  m_data->Resolve(a);
  for (i = 0; i < 2; i++) {
    m_data->StartUnowned(&m_sets[i]);
  }
}

void SceneSounds::Setup() {
  u32 i;

  for (i = 0; i < 2; i++) {
    m_sets[i].SceneSoundSet::Setup();
  }
}

void SceneSounds::Stop() {
  u32 i;

  for (i = 0; i < 2; i++) {
    m_sets[i].SceneSoundSet::Stop();
  }
}

int SceneSounds::StartIn(Cobjet *s, int i) {
  int r = 0;
  int k = s->m_sound;

  if (k != -1) {
    SceneSoundDef *e = &m_data->m_defs[k];
    r = m_sets[i].SceneSoundSet::Start(s, e) != -1;
  }
  return r;
}

void SceneSounds::FreeIn(Cobjet *a, int i) { m_sets[i].FreeFor(a); }

/* A sound in both banks. */
int SceneSounds::Start(Cobjet *s) {
  int r = 1;
  u32 i;

  for (i = 0; i < 2; i++) {
    if (!StartIn(s, i)) {
      r = 0;
      break;
    }
  }
  return r;
}

/* Was chunk_46's head: the scene's sounds
 * (docs/matching/issue-47-langimg-chunk46.md) */

void SceneSounds::Free(Cobjet *a) {
  u32 i;

  for (i = 0; i < 2; i++) {
    FreeIn(a, i);
  }
}

void SceneSounds::Update(int i, Camera *cam) {
  s_player = i;
  m_sets[i].SceneSoundSet::Update(cam);
  s_player = -1;
}

void SceneSounds::Trigger(int k) {
  SceneSoundSet *c;
  u32 i;

  if (m_byId[k] != -1) {
    for (i = 0, c = m_sets; i < 2; i++, c++) {
      (&c->m_lists[m_byId[k]])->SceneSoundList::Trigger();
    }
  }
}

/* A voice set up from its bank's next definition, its values spread at
 * random. */
void SceneSoundVoice::Setup() {
  SceneSoundVoiceDef *d = m_def;
  int t;

  m_handle = -1;
  m_stopped = 1;
  t = gTimer.m_now.m_t;
  m_state = STATE_DELAY;
  m_pitch = 0x1000;
  m_start = t;
  if (d) {
    u16 *p;

    d = m_bank->m_defs[m_nextDef++];
    if (m_nextDef == m_bank->m_count) {
      m_nextDef = 0;
    }
    if (d->m_flags & SceneSoundVoiceDef::FLAG_DELAY_REPEATS) {
      m_state = STATE_READY;
    }
    if (d->m_flags & SceneSoundVoiceDef::FLAG_WAIT_TRIGGER) {
      m_state = STATE_WAIT_TRIGGER;
    }
    p = d->m_samples;
    if (d->m_sampleCount) {
      p += rand() % d->m_sampleCount;
    }
    m_sample = *p;
    {
      int x = d->m_pitch;

      if (d->m_pitchSpread) {
        x += rand() % d->m_pitchSpread;
      }
      m_pitch = x;
    }
    {
      int x = d->m_delay;

      if (d->m_delaySpread) {
        x += rand() % d->m_delaySpread;
      }
      m_delay = x;
    }
    {
      int x = d->m_hold;

      if (d->m_holdSpread) {
        x += rand() % d->m_holdSpread;
      }
      m_hold = x;
    }
    {
      int x = d->m_repeats;

      if (d->m_repeatSpread) {
        x += rand() % d->m_repeatSpread;
      }
      m_repeats = x;
    }
  }
  m_volume = d->m_volume;
  m_curPitch = m_pitch;
  m_pan = 0x40;
  m_def = d;
  m_dist = 0;
  m_near = 0;
  m_lastPos.Zero();
}

/* The voice's volume, pitch and envelope set from its definition. */
void SceneSoundVoice::Apply() {
  SndParams a;

  if (m_handle != -1) {
    SceneSoundVoiceDef *b = m_def;
    a.mask = 1;
    a.volume = m_volume;
    a.mask |= 8;
    a.pitch = m_pitch;
    a.mask |= 0x80;
    a.unk14 = b->m_minDist << 12;
    a.unk18 = b->m_maxDist << 12;
    gSndWorld.SetParams(m_handle, &a);
  }
}

// Whether x is 0, as a value: written in place, GCC branched to pick the mode's
// two constants where the original computes it with sltiu
static inline int IsZero(int x) { return x == 0; }

/* The voice started. */
void SceneSoundVoice::Start() {
  u16 f;

  m_handle = -1;
  m_stopped = 1;
  f = m_def->m_flags;
  if (f & 6) {
    m_handle = gSndWorld.Play(m_sample, (IsZero(f & 4) << 11) | 0x56);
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

// Sounds heard from p, facing nowhere
static inline void ListenFrom(SndWorld *w, Vector3 *p) {
  w->earPos = p;
  w->earDir = 0;
}

/* A voice's update: stopped when too far, its tremolo and envelope stepped by
 * its state. */
void SceneSoundVoice::Update(int on, Vector3 *pos, Camera *cam) {
  SceneSoundVoice *v = this;

  SceneSoundVoiceDef *d = v->m_def;

  if (d) {
    int dist = 0;
    int near = 0;
    int now;
    u32 el;
    int vol;
    int start;

    v->m_pan = d->m_pan;
    start = v->m_start;
    ListenFrom(&gSndWorld, pos);
    now = gTimer.m_now.m_t;
    el = now - start;
    if (d->m_flags & 6) {
      Vector3 u;
      Vector3 t = *pos - cam->m_pos;

      u.Set(t);
      dist = u.Length();
      if ((d->m_maxDist << 12) < dist) {
        on = 0;
      }
    }
    if (on && !v->m_wasOn) {
      v->Setup();
    }
    if (d->m_flags & SceneSoundVoiceDef::FLAG_NEAR) {
      // the entry as a sum (indexed, the registers differ)
      Vector3 u =
          (gRace->m_race->m_entries + SceneSounds::s_player)->m_bike->m_pos -
          *pos;

      near = u.Length();
    }
    if (!on) {
      v->Stop();
    } else {
      if ((d->m_flags & SceneSoundVoiceDef::FLAG_RESTART) &&
          v->m_state == STATE_HOLD && v->m_stopped) {
        v->Start();
      }
      vol = d->m_volume;
      if (d->m_flags & SceneSoundVoiceDef::FLAG_TREMOLO) {
        int per = d->m_tremPeriod;
        int ph = 0;

        if (per) {
          if (per < 0) {
            per = -per;
            ph = 0x800;
          }
          vol += (d->m_tremDepth *
                  rcossin_tbl[(ph + MulDiv64(el, 0x1000, per)) & 0xFFF][0]) >>
                 12;
        }
      }
      // The empty case far out (dropped, its code the default's) keeps GCC from
      // a jump table: the original tests the states with a tree
      switch (v->m_state) {
      case 0xFF:
        break;
      case STATE_DELAY:
        if ((u32)v->m_delay < el) {
          v->m_state = STATE_READY;
        }
        break;
      case STATE_READY:
        if (d->m_flags & SceneSoundVoiceDef::FLAG_NEAR) {
          int lim = d->m_nearLimit << 12;

          if (lim < v->m_near && lim >= near) {
            v->m_state = STATE_START;
          }
        } else {
          v->m_state = STATE_START;
        }
        break;
      case STATE_START:
        v->m_start = now;
        if (d->m_flags & SceneSoundVoiceDef::FLAG_ATTACK) {
          vol = 0;
          v->m_state = STATE_ATTACK;
        } else {
          v->m_state = STATE_HOLD;
        }
        if (d->m_flags & 8) {
          v->m_pan = rand() % 128 - 0x40;
        }
        if (on) {
          v->Start();
        }
        break;
      case STATE_ATTACK: {
        int t = el * vol / d->m_attack;

        if (vol < t) {
          t = vol;
        }
        vol = t;
        if (d->m_flags & SceneSoundVoiceDef::FLAG_PITCH_ENVELOPE) {
          v->m_curPitch = v->m_pitch + el * d->m_pitchSpread / d->m_attack;
        }
        if ((u32)d->m_attack < el) {
          v->m_start = now;
          v->m_state = STATE_HOLD;
        }
        break;
      }
      case STATE_HOLD:
        if (!(d->m_flags & SceneSoundVoiceDef::FLAG_HOLD_ALWAYS)) {
          if (d->m_flags & SceneSoundVoiceDef::FLAG_HOLD_SAMPLE) {
            if (!gSndWorld.IsPlaying(v->m_handle)) {
              v->m_state = STATE_STOP;
              v->m_start = now;
            }
          } else if ((u32)v->m_hold < el) {
            v->m_state = (d->m_flags & SceneSoundVoiceDef::FLAG_RELEASE)
                             ? STATE_RELEASE
                             : STATE_STOP;
            v->m_start = now;
          }
        }
        if (d->m_flags & SceneSoundVoiceDef::FLAG_SPEED) {
          int dd, pm, vv;

          Vector3 u = v->m_lastPos - *pos;

          dd = u.Length();
          if (dd > 0) {
            if (dd < 0x2800) {
              pm = dd * 0xE66 / 0x2800 + 0x666;
            } else {
              pm = 0x14CC;
            }
          } else {
            pm = 0x666;
          }
          vv = 0;
          if (dd >= 0x19A) {
            if (dd < 0x999) {
              vv = (dd - 0x199) * 127 / 2048;
            } else {
              vv = 0x7F;
            }
          }
          vol = vv;
          v->m_curPitch = (v->m_pitch * pm) >> 12;
        }
        if (d->m_flags & SceneSoundVoiceDef::FLAG_VIBRATO) {
          v->m_curPitch =
              v->m_pitch + d->m_pitchSpread *
                               rcossin_tbl[((el << 12) / d->m_hold) & 0xFFF][0];
        }
        break;
      case STATE_RELEASE: {
        int a = 0;

        if ((u32)d->m_release < el) {
          v->m_start = now;
          v->m_state = STATE_STOP;
        } else {
          if (d->m_flags & SceneSoundVoiceDef::FLAG_PITCH_ENVELOPE) {
            v->m_curPitch = v->m_pitch + (d->m_release - el) *
                                             d->m_pitchSpread / d->m_release;
          }
          a = (d->m_release - (int)el) * vol / d->m_release;
        }
        vol = a;
        break;
      }
      case STATE_STOP:
        v->m_start = now;
        v->m_state = (d->m_flags & SceneSoundVoiceDef::FLAG_DELAY_REPEATS)
                         ? STATE_REPEAT_DELAY
                         : STATE_REPEAT;
        v->Stop();
        break;
      case STATE_REPEAT_DELAY:
        if (el < (u32)v->m_delay) {
          v->m_state = STATE_REPEAT;
        }
        break;
      case STATE_REPEAT:
        if (--v->m_repeats > 0) {
          v->m_state = STATE_START;
        } else {
          v->Setup();
        }
        break;
      }
      v->m_volume = vol;
      v->Apply();
    }
    v->m_dist = dist;
    v->m_near = near;
    v->m_wasOn = on;
    if (pos) {
      v->m_lastPos.Set(*pos);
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
