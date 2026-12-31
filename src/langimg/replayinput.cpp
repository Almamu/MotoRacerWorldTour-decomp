#include "langimg/bike.h"
#include "langimg/controls.h"
#include "langimg/replay.h"
#include <memory.h>

/* The replays' input (ReplayEvent, ReplayInput): the table of events and the
 * stream of the bikes' settings, recorded, written, read and played back, and
 * the bikes' parity checks; GCC 2.91.66, -G5956, -fmove-all-movables (the
 * sound effects' file's flags, which follows: sfx.cpp, then scenesound.cpp;
 * docs/source_files.md, docs/matching/issue-46-langimg-chunk45.md). */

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
