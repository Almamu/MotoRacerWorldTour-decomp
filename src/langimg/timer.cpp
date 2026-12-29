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

// Divisions with HI and LO driven by hand: the divide in one asm statement,
// each result moved out in its own, so GCC schedules other work between them
// and loads a constant divisor into a register for each (TimeSplit,
// IntToStr). A C division by a variable compiles to one insn, its
// quotient and remainder moved out together; by a constant, to a multiply.
#define DIVU74(a, b) __asm__ volatile("divu\t$0,%0,%1" : : "r"(a), "r"(b))
#define DIV74(a, b) __asm__ volatile("div\t$0,%0,%1" : : "r"(a), "r"(b))
#define MFLO74(x) __asm__ volatile("mflo %0" : "=r"(x))
#define MFHI74(x) __asm__ volatile("mfhi %0" : "=r"(x))

/* The timer: the clock, gTimer and its frames' times, up to TimerAcquire, the
 * file's static initializer (docs/source_files.md). Built with -G0, as the
 * original was (no $gp in its code).
 * (docs/matching/issue-75-langimg-chunk74.md) */

extern "C" {

// Read as an array, as chunk_52 does: its address's high half built apart (lui,
// lw)
extern Display *gDisplayArr[] asm("gDisplay");
}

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
  int t = gDisplayArr[0]->m_frameLen;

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

/* Milliseconds as minutes, seconds and hundredths; 0 for -1. */
int TimeSplit(u32 ms, int *m, int *sec, int *cs) {
  u32 k;

  if (ms != (u32)-1) {
    u32 r;

    DIVU74(ms, 60000);
    MFLO74(k);
    *m = k;
    MFHI74(ms);
    DIVU74(ms, 1000);
    MFLO74(k);
    *sec = k;
    MFHI74(r);
    *cs = r / 10;
    return 1;
  }
  return 0;
}

// The constructor by its symbol: gTimer is built in place by the users' counter
// (TimerAcquire)
Timer *TimerCtor74(Timer *t) asm("__5Timer");

void TimerRelease(void) {
  if (--gTimerRefs[0] == 0) {
    gTimer.~Timer();
  }
}

void TimerAcquire(void) {
  if (++gTimerRefs[0] == 1) {
    TimerCtor74(&gTimer);
  }
}

/* The file's data, .data before the libraries' (0x800BC938), and its
 * uninitialized globals, .bss (0x800D60E0), in this order (docs/data_map.md,
 * ".bss"). The names other chunks read gTimer's fields by are second names. */
extern "C" {
/* timer.h: the clock (chunk_74) */
int gClockMs_def[1] asm("gClockMs") = {0};

int gTimerRefs_def asm("gTimerRefs"); // gTimer's users (TimerAcquire)
// storage only: TimerAcquire constructs it
int gTimer_def[sizeof(Timer) / 4] asm("gTimer");
}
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
