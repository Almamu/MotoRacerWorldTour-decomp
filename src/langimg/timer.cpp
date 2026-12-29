#include "langimg/timer.h"
#include "common.h"
#include "langimg/archive.h"
#include "langimg/display.h"
#include "langimg/keyseq.h"
#include "langimg/sdf.h"
#include "langimg/strutil.h"
#include "match.h"
#include "psyq.h"
#include "stdarg.h"

/* The timer: the clock, gTimer and its frames' times, up to TimerAcquire, the
 * file's static initializer (docs/source_files.md). Built with -G0, as the
 * original was (no $gp in its code).
 * (docs/matching/issue-75-langimg-chunk74.md) */

Timer::Timer() {
  m_last = 0;
  m_elapsed = 1;
  m_08 = 1;
  m_gameTime = 0;
  m_prevGameTime = 0;
  m_runTime = 0;
  m_0C = 0;
  m_frameMs = 0;
  m_rawMs = 0;
  m_frameRate = 0;
  m_fps = 0;
  m_avgFps = 0;
  m_nowWord &= 0xC0000000;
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

int ClockUpdate(void) {
  int t = gDisplay->m_frameLen;

  if (t) {
    gClockMs[0] += t * 64 / 1000;
  }
  return gClockMs[0];
}

void Timer::Reset() {
  int i;

  m_restart = 1;
  m_prevGameTime = 0;
  m_gameTime = 0;
  m_histPos = 0;
  m_08 = 1;
  m_0C = 0;
  for (i = 0; i < 4; i++) {
    m_hist[i] = 0x23;
  }
  m_frames = 0;
}

void Timer::Start() {
  int e;
  int r;

  m_nowWord = (m_nowWord & 0xC0000000) | (ClockUpdate() & 0x3FFFFFFF);
  m_last = m_now.m_t - 0x23;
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
    m_nowWord = (m_nowWord & 0xC0000000) | (ClockUpdate() & 0x3FFFFFFF);
    m_last = m_now.m_t - 0x23;
  } else {
    m_last = m_now.m_t;
    m_nowWord = (m_nowWord & 0xC0000000) | (ClockUpdate() & 0x3FFFFFFF);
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
    m_08 = 0;
    m_0C = 0;
  }
  q = m_hist;
  *(int *)((u8 *)q + (m_histPos << 2)) = m_elapsed;
  if (++m_histPos >= 4) {
    m_histPos = 0;
  }
  m_avgFps = 0;
  for (i = 0; i < 4; i++) {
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
      m_frameMs = 0x23;
      m_rawMs = 0x23;
    } else {
      m_frameMs = m_elapsed;
      m_rawMs = m_now.m_t - m_last;
    }
    if (n >= 0) {
      m_frameMs = n;
      m_rawMs = n;
    }
    if (m_frameMs > 0x42) {
      m_frameMs = 0x42;
    }
    if (m_frameMs < 0x14) {
      m_frameMs = 0x14;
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
  m_08 = 1;
  m_0C = 1;
}

void Timer::TogglePause() { m_pause = !m_paused; }

/* Milliseconds as minutes, seconds and hundredths; 0 for -1.
 * The two divides stay asm: the original keeps 60000 and 1000 in a register
 * and stores each quotient between its mflo and mfhi. GCC 2.91 turns a C
 * division by a constant into a multiply, and by a variable prints the divu
 * and both moves as one insn (its udivmodsi4), so nothing can come between
 * them. Here the divu leaves its results in LO and HI ("=l", "=h") for GCC to
 * move out; the second remainder is moved out after the store, as the
 * original does, which takes an mfhi of its own. */
int TimeSplit(u32 ms, int *m, int *sec, int *cs) {
  if (ms != (u32)-1) {
    u32 q, r;

    __asm__("divu\t$0,%2,%3" : "=l"(q), "=h"(ms) : "r"(ms), "r"(60000));
    *m = q;
    __asm__ volatile("divu\t$0,%1,%2" : "=l"(q) : "r"(ms), "r"(1000));
    *sec = q;
    __asm__ volatile("mfhi\t%0" : "=r"(r));
    *cs = r / 10;
    return 1;
  }
  return 0;
}

void TimerRelease(void) {
  if (--gTimerRefs[0] == 0) {
    gTimer.~Timer();
  }
}

void TimerAcquire(void) {
  if (++gTimerRefs[0] == 1) {
    new (&gTimer) Timer;
  }
}

/* The file's data, .data before the libraries' (0x800BC938), and its
 * uninitialized globals, .bss (0x800D60E0), in this order (docs/data_map.md,
 * ".bss"). The names other chunks read gTimer's fields by are second names
 * (their readers, -G8 files, declare them ints, small data: one la or lw each,
 * where gTimer's fields are split). */
extern "C" {
/* timer.h: the clock (chunk_74) */
int gClockMs[1] = {0};

int gTimerRefs[1]; // gTimer's users (TimerAcquire)
// storage only, TimerAcquire constructs it (defined a Timer, it gets a static
// constructor and destructor)
int gTimer_def[sizeof(Timer) / 4] asm("gTimer");
}
// The names other chunks read gTimer's fields by stay second names, not
// separate globals: Timer's constructor and methods reach every field through
// this (the constructor stores this + 0x40, gTimerElapsed's), so the original's
// gTimer was one object too
__asm__(".globl gTimerRunTime, gTimerGameTime, gTimerFrameMs, gTimerFrames, "
        "gTimerFps, gTimerNow, "
        "gTimerElapsed, gTimerRawMs, gTimerFrameRate, gTimerPaused");
SECOND_NAME("gTimerRunTime", "gTimer + 0x4");
SECOND_NAME("gTimerGameTime", "gTimer + 0x14");
SECOND_NAME("gTimerFrameMs", "gTimer + 0x18");
SECOND_NAME("gTimerFrames", "gTimer + 0x1C");
SECOND_NAME("gTimerFps", "gTimer + 0x20");
SECOND_NAME("gTimerNow", "gTimer + 0x3C");
SECOND_NAME("gTimerElapsed", "gTimer + 0x40");
SECOND_NAME("gTimerRawMs", "gTimer + 0x44");
SECOND_NAME("gTimerFrameRate", "gTimer + 0x48");
SECOND_NAME("gTimerPaused", "gTimer + 0x54");
