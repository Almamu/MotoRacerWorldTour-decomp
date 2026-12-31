#ifndef LANGIMG_TIMER_H
#define LANGIMG_TIMER_H

// The frame timer (chunk_74): a clock in milliseconds advanced by the
// display's frame length, and gTimer, which times each frame from it: its
// real length, the game's frame length (35 ms after a restart, clamped to
// 20-66 ms), the game's time (their sum), the frame rates, and a pause.
// Timer is a placeholder name.

#include "common.h"

// The clock's time: 30 bits, and a flag's 2
struct TimerTime {
  int m_t : 30;
  u32 m_f : 2;
};

#define TIMER_NOW_FLAG 0x40000000    // m_now's m_f set to 1 (nothing reads it)
#define TIMER_MAX_ELAPSED 0x7FFFFFFF // m_elapsed's clamp: the largest int
#define TIMER_NO_FPS 999             // m_avgFps with no frames counted yet
#define TIMER_LINE_US 64             // a display line's length, in microseconds

#define TIMER_HISTORY 4           // the frames m_avgFps is over
#define TIMER_RESTART_FRAME_MS 35 // a frame's length after a restart
#define TIMER_MIN_FRAME_MS 20     // m_frameMs' clamp
#define TIMER_MAX_FRAME_MS 66
#define TIMER_TIME_MASK 0x3FFFFFFF // m_now's time (m_t) in m_nowWord

// 0x60 bytes
struct Timer {

  int m_last;    // the clock at the last frame (35 ms back after a restart)
  int m_runTime; // real time, not paused
  // only written: both 1 at the frame's end (EndFrame), 0 in Update once the
  // game time runs (m_unused08 1 again at a Reset, m_unused0C 0)
  int m_unused08;
  int m_unused0C;
  int m_prevGameTime;
  int m_gameTime; // the game's time: its frames' lengths added up
  int m_frameMs;  // this frame's length for the game (20 to 66, 0 paused)
  int m_frames;   // frames counted, not paused
  int m_fps;      // 1000 / m_elapsed (16.16)
  int m_avgFps;   // over the last TIMER_HISTORY frames (16.16)
  int m_hist[TIMER_HISTORY]; // the last frames' lengths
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

  Timer();  // zeroed, its first frame to come
  ~Timer(); // empty (GCC's delete flag test)
  void Reset();
  void Start();
  // Each frame: the clock read, the real length and the rates
  void Update();
  // The frame's length for the game (n, if not negative), and its time
  void EndFrame(int frameMs);
  void TogglePause();

  // The clock advanced by the display's last frame (its lines, 64 us each)
  static int UpdateClock(void);
  static int s_clockMs[]; // the clock (read split: an array used as [0])
};

// (the classes above stay outside extern "C": a destructor declared inside it
// loses its delete flag's test, docs/decomp.md "C++ names")

extern Timer gTimer;

// gTimer constructed by the first acquire, destroyed by the last release

#endif
