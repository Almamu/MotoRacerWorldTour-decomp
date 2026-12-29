#ifndef LANGIMG_TIMER_H
#define LANGIMG_TIMER_H

// The frame timer (chunk_74): a clock in milliseconds advanced by the
// display's frame length, and gTimer, which times each frame from it: its
// real length, the game's frame length (35 ms after a restart, clamped to
// 20-66 ms), the game's time (their sum), the frame rates, and a pause.
// Its fields are read elsewhere through their own symbols (gTimerNow,
// gTimerFrameMs, ...). Timer is a placeholder name.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

// The clock's time: 30 bits, and a flag's 2
struct TimerTime {
  int m_t : 30;
  u32 m_f : 2;
};

// 0x60 bytes
struct Timer {
  int m_last;    // the clock at the last frame (35 ms back after a restart)
  int m_runTime; // real time, not paused
  int m_08;      // only written, never read
  int m_0C;      // only written, never read
  int m_prevGameTime;
  int m_gameTime; // the game's time: its frames' lengths added up
  int m_frameMs;  // this frame's length for the game (20 to 66, 0 paused)
  int m_frames;   // frames counted, not paused
  int m_fps;      // 1000 / m_elapsed (16.16)
  int m_avgFps;   // over the last 4 frames (16.16)
  int m_hist[4];  // the last 4 frames' lengths
  int m_histPos;
  union {
    TimerTime m_now; // the clock
    u32 m_nowWord;
  };
  int m_elapsed;     // the frame's real length
  int m_rawMs;       // its length before the clamp
  int m_frameRate;   // 1000 / m_frameMs (4.12)
  int m_pause;       // pause asked
  int m_togglePause; // toggle the pause at the next frame
  int m_paused;      // this frame is paused
  int m_first;       // the first frame since the start
  int m_restart;     // the next frame restarts the times

  // Its constructor as Init and its destructor as TimerDelete (below), not
  // real ones: gTimer is built and destroyed by TimerAcquire and
  // TimerRelease's counter, which a real constructor would duplicate as a
  // static one on gTimer's definition
  Timer *Init();
  void Reset();
  void Start();
  // Each frame: the clock read, the real length and the rates
  void Update();
  // The frame's length for the game (n, if not negative), and its time
  void EndFrame(int n);
  void TogglePause();
};

extern int gClockMs[]; // the clock (read split: an array used as [0])
extern int gTimerRefs[];
extern Timer gTimer;
// gTimer declared small (an int), so its address is one la (chunks 25, 33:
// as the 0x60-byte Timer, their code differs)
extern int gTimerSmall asm("gTimer");
// gTimer's fields, as other chunks read them
extern int gTimerRunTime;
extern int gTimerGameTime;
extern int gTimerFrameMs;
extern int gTimerFrames;
extern int gTimerFps;
extern TimerTime gTimerNow;
// gTimerNow read as the word it is, its time and flag together (chunks 28,
// 36c: their shifts and masks of the word don't match as the bit-fields)
extern int gTimerNowWord asm("gTimerNow");
extern int gTimerElapsed;
extern int gTimerRawMs;
extern int gTimerFrameRate;
extern int gTimerPaused;

// The clock advanced by the display's last frame (its lines, 64 us each)
int ClockUpdate(void);
void TimerDelete(void *p, int flags);
// gTimer constructed by the first acquire, destroyed by the last release
void TimerAcquire(void);
void TimerRelease(void);

#ifdef __cplusplus
}
#endif

#endif
