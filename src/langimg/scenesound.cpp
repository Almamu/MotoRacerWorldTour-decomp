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

/* The scene's sounds (SceneSoundData, SceneSoundList, SceneSoundSet,
 * SceneSounds, SceneSoundVoice): GCC 2.91.66, -G5956, -fmove-all-movables,
 * after the sound effects' file (sfx.cpp; docs/source_files.md,
 * docs/matching/issue-46-langimg-chunk45.md). SceneSounds::s_sounds is
 * defined there, among the effects' data, where the original has it. */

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

  for (i = 0; i < SCENE_SOUND_SET_MAX_LISTS; i++) {
    m_lists[i].SceneSoundList::Setup();
  }
}

void SceneSoundSet::Stop() {
  u32 i;

  for (i = 0; i < SCENE_SOUND_SET_MAX_LISTS; i++) {
    m_lists[i].SceneSoundList::Stop();
  }
}

/* An entry's nodes taken from the free ones into the first empty list; the
 * list's index, or -1. */
int SceneSoundSet::Start(Cobjet *obj, SceneSoundDef *def) {
  int list = -1;
  u32 i;
  u32 j;

  for (i = 0; i < SCENE_SOUND_SET_MAX_LISTS; i++) {
    if (!m_lists[i].Used()) {
      SceneSoundVoice *voice = m_voices;
      SceneSoundVoice *prev = 0;
      SceneSoundBank *bank = def->m_banks;
      int left = def->m_count;

      for (j = 0; j < SCENE_SOUND_SET_MAX_VOICES; j++, voice++) {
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

  for (i = 0; i < SCENE_SOUND_SET_MAX_LISTS; i++) {
    if (m_lists[i].m_obj == obj) {
      m_lists[i].SceneSoundList::Free();
    }
  }
}

void SceneSoundSet::Update(Camera *cam) {
  u32 i;

  for (i = 0; i < SCENE_SOUND_SET_MAX_LISTS; i++) {
    if (m_lists[i].Used()) {
      m_lists[i].SceneSoundList::Update(cam);
    }
  }
}

void SceneSounds::Resolve(SndWorld *world) {
  u32 i;

  m_data->Resolve(world);
  for (i = 0; i < SCENE_SOUNDS_MAX_SETS; i++) {
    m_data->StartUnowned(&m_sets[i]);
  }
}

void SceneSounds::Setup() {
  u32 i;

  for (i = 0; i < SCENE_SOUNDS_MAX_SETS; i++) {
    m_sets[i].SceneSoundSet::Setup();
  }
}

void SceneSounds::Stop() {
  u32 i;

  for (i = 0; i < SCENE_SOUNDS_MAX_SETS; i++) {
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

  for (i = 0; i < SCENE_SOUNDS_MAX_SETS; i++) {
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

  for (i = 0; i < SCENE_SOUNDS_MAX_SETS; i++) {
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
    for (i = 0, set = m_sets; i < SCENE_SOUNDS_MAX_SETS; i++, set++) {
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
    params.mask = SndParams::SET_VOLUME;
    params.volume = m_volume;
    params.mask |= SndParams::SET_PITCH;
    params.pitch = m_pitch;
    params.mask |= SndParams::SET_DISTANCES;
    params.nearDist = def->m_minDist << 12;
    params.farDist = def->m_maxDist << 12;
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
  // flags 2 and 4: placed in the world, and not panned (SndWorld::
  // SETUP_NOT_PANNED, 0x800) unless 4
  if (flags & 6) {
    m_handle = gSndWorld.Play(
        m_sample, (IsZero(flags & 4) << 11) | SndWorld::SETUP_PAN |
                      SndWorld::SETUP_LISTENER | SndWorld::SETUP_AT_EAR |
                      SndWorld::SETUP_TRACKED);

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
