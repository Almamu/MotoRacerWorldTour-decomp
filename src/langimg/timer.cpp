#include "langimg/timer.h"
#include "common.h"
#include "langimg/archive.h"
#include "langimg/display.h"
#include "langimg/keyseq.h"
#include "langimg/sdf.h"
#include "langimg/strutil.h"
#include "match.h"
#include <memory.h>
#include <stdarg.h>

/* The timer: the clock, gTimer and its frames' times, up to the file's
 * static initializer, GCC's (docs/source_files.md). Built with -G0, as the
 * original was (no $gp in its code).
 * (docs/matching/issue-75-langimg-chunk74.md) */

Timer::Timer() {
  m_last = 0;
  m_elapsed = 1;
  m_unused08 = 1;
  m_gameTime = 0;
  m_prevGameTime = 0;
  m_runTime = 0;
  m_unused0C = 0;
  m_frameMs = 0;
  m_rawMs = 0;
  m_frameRate = 0;
  m_fps = 0;
  m_avgFps = 0;
  m_nowWord &= ~TIME_MASK;
  m_histPos = 0;
  m_nowWord |= 0x40000000;
  memset(m_hist, 0, sizeof(m_hist));
  m_first = 1;
  m_restart = 1;
  m_pause = 0;
  m_paused = 0;
  m_frames = 0;
}

Timer::~Timer() {}

int Timer::UpdateClock(void) {
  int t = gDisplay->m_frameLen;

  if (t) {
    s_clockMs[0] += t * 64 / 1000;
  }
  return s_clockMs[0];
}

void Timer::Reset() {
  int i;

  m_restart = 1;
  m_prevGameTime = 0;
  m_gameTime = 0;
  m_histPos = 0;
  m_unused08 = 1;
  m_unused0C = 0;
  for (i = 0; i < HISTORY; i++) {
    m_hist[i] = RESTART_FRAME_MS;
  }
  m_frames = 0;
}

void Timer::Start() {
  int e;
  int r;

  m_nowWord = (m_nowWord & ~TIME_MASK) | (UpdateClock() & TIME_MASK);
  m_last = m_now.m_t - RESTART_FRAME_MS;
  e = m_now.m_t - m_last;
  if (e > 0) {
    r = e > 0x7FFFFFFF ? 0x7FFFFFFF : e;
  } else {
    r = 1;
  }
  m_elapsed = r;
  m_runTime = 0;
}

void Timer::Update() {
  int e;
  int r;
  int i;
  int *q;

  m_paused = m_pause;
  if (m_togglePause) {
    TogglePause();
    m_togglePause = 0;
  }
  if (m_first) {
    m_nowWord = (m_nowWord & ~TIME_MASK) | (UpdateClock() & TIME_MASK);
    m_last = m_now.m_t - RESTART_FRAME_MS;
  } else {
    m_last = m_now.m_t;
    m_nowWord = (m_nowWord & ~TIME_MASK) | (UpdateClock() & TIME_MASK);
  }
  e = m_now.m_t - m_last;
  if (e > 0) {
    r = e > 0x7FFFFFFF ? 0x7FFFFFFF : e;
  } else {
    r = 1;
  }
  m_elapsed = r;
  if (!m_paused) {
    m_runTime += r;
  }
  m_frameMs = m_elapsed;
  if (m_gameTime && !m_first) {
    m_unused08 = 0;
    m_unused0C = 0;
  }
  q = m_hist;
  m_hist[m_histPos] = m_elapsed;
  if (++m_histPos >= HISTORY) {
    m_histPos = 0;
  }
  m_avgFps = 0;
  for (i = 0; i < HISTORY; i++) {
    m_avgFps += q[i];
  }
  if (m_avgFps) {
    m_avgFps = 0xFA00000 / m_avgFps;
  } else {
    m_avgFps = 999;
  }
  m_first = 0;
  m_fps = 0x3E80000 / m_elapsed;
}

/* The frame's time: its length (20 to 66, or n), and the running total. */
void Timer::EndFrame(int n) {
  if (!m_paused) {
    m_frames++;
    if (m_restart) {
      m_frameMs = RESTART_FRAME_MS;
      m_rawMs = RESTART_FRAME_MS;
    } else {
      m_frameMs = m_elapsed;
      m_rawMs = m_now.m_t - m_last;
    }
    if (n >= 0) {
      m_frameMs = n;
      m_rawMs = n;
    }
    if (m_frameMs > MAX_FRAME_MS) {
      m_frameMs = MAX_FRAME_MS;
    }
    if (m_frameMs < MIN_FRAME_MS) {
      m_frameMs = MIN_FRAME_MS;
    }
    m_frameRate = 0x3E8000 / m_frameMs;
  } else {
    m_frameMs = 0;
    m_rawMs = 0;
    m_frameRate = 0;
  }
  if (m_restart) {
    m_prevGameTime = 0;
    m_gameTime = 0;
    m_restart = 0;
  } else {
    m_prevGameTime = m_gameTime;
    m_gameTime += m_frameMs;
  }
  m_unused08 = 1;
  m_unused0C = 1;
}

void Timer::TogglePause() { m_pause = !m_paused; }

/* Milliseconds as minutes, seconds and hundredths; 0 for -1. */
int TimeSplit(u32 ms, int *m, int *sec, int *cs) {
  u32 k;

  if (ms != (u32)-1) {
    u32 r;

    DIVU_START(ms, 60000);
    QUOTIENT_TO(k);
    *m = k;
    REMAINDER_TO(ms);
    DIVU_START(ms, 1000);
    QUOTIENT_TO(k);
    *sec = k;
    REMAINDER_TO(r);
    *cs = r / 10;
    return 1;
  }
  return 0;
}

/* The file's data, .data before the libraries' (0x800BC938), and its
 * uninitialized globals, .bss (0x800D60E0), in this order (docs/data_map.md,
 * ".bss"). The names other chunks read gTimer's fields by are second names
 * (their readers, -G8 files, declare them ints, small data: one la or lw each,
 * where gTimer's fields are split). */
/* timer.h: the clock (chunk_74) */
int Timer::s_clockMs[1] = {0};

// With -fconserve-space (this file's flags) a common symbol, which the file's
// static initializer and finalizer (GCC's _GLOBAL_.I and _GLOBAL_.D, the
// constructor lists' last) build and destroy under its sentry, __sngTimer:
// `if (++__sngTimer == 1)` (docs/data_map.md, "The users counts")
Timer gTimer;
