#ifndef LANGIMG_REPLAY_H
#define LANGIMG_REPLAY_H

// The race's recorders (chunks 45c, 47), each on a bit stream (bitstream.h,
// at their 0x42C and 0x08): ReplayInput, a bike's controls frame by frame
// (each field after a bit saying it's the last frame's) with up to 256 events
// and a check that the bike is where it was (the parity of its position's
// bits); and ReplayPath, a bike's position and angle every third tick, as
// the changes of their second differences, played back between the last two
// frames read. chunk_38 records and plays them (CModuleMr3::s_recordingPath,
// CModuleMr3::s_ghostReplay). The class names are placeholders.

#include "common.h"
#include "langimg/bitstream.h"
#include "langimg/gamestate.h"
#include "langimg/svector.h"
#include "langimg/vector.h"

struct CobjetMotoHumain;
struct BikeControls; // controls.h

// An event: three values packed into a word (13 bits: the frame, 5, 14)
struct ReplayEvent {
  u32 m_a : 13;
  u32 m_b : 5;
  u32 m_c : 14;

  int Set(u32 a, u32 b, u32 c);
};

// A frame of the controls (12 bytes): the BikeControls fields it keeps
struct ReplayInputFrame {
  u16 m_held;   // the buttons held (CModuleMr3::RecordControls' f)
  u8 m_time;    // the frame's time (ReplayInput::SetFrameTime)
  s8 m_seqDone; // the sequence finished, or -1
  s8 m_steer, m_throttle, m_pitch; // three bytes compared as one
  s8 m_parity;                     // the parity of the bike's position's bits
  s8 m_steerAxis, m_throttleAxis, m_pitchAxis;
};

// The same 12 bytes as words
struct ReplayInputWords {
  int m_words[3]; // no use as a field (the struct is copied whole)
};

// The controls' recorder (0x458 bytes)
struct ReplayInput {
  u32 m_recorded;    // frames recorded (up to 8000)
  u32 m_played;      // frames played
  int m_hasControls; // the frame's controls set (ReplayInput::SetControls)
  ReplayEvent m_items[0x100]; // 0x0C
  u32 m_cursor;               // the cursor
  u32 m_count;                // the events' count
  ReplayInputFrame m_cur;     // 0x414
  ReplayInputFrame m_prev;    // 0x420, what the next frame is read against
  BitStream m_stream;         // 0x42C
  int m_size;                 // its size

  int Alloc(int a, u32 *words, int c, BitStreamBlock *d, int e);
  void Clear();
  void Rewind();
  ReplayEvent *Event(); // at the cursor, or 0
  int AddEvent(u32 b, u32 c);
  int SetFrameTime(short ms); // the frame's time, into m_cur
  int SetControls(int a, BikeControls *d);
  int Record();
  int Write();
  int Read();
  int Play(BikeControls *d, short *out);
  void SetParity(CobjetMotoHumain *s);  // the bike's, into the frame
  int CheckParity(CobjetMotoHumain *s); // 1 if it differs
  // The parity of a vector's bits (static: the vector is passed by value)
  static int BitParity(Vector3 v);

  ReplayInput();  // its stream and state cleared
  ~ReplayInput(); // its stream freed
};

// A value's history: the newest two and their differences, and the change
// between those (recorded as the change, read back as the sums)
struct ReplayHist {
  Vector3 m_diff2;    // m_diff - m_lastDiff
  Vector3 m_lastDiff; // the previous difference
  Vector3 m_diff;     // m_value - m_last
  Vector3 m_last;     // the previous value
  Vector3 m_value;    // the newest

  void FromDiff(Vector3 *diff2);
  void FromValue(Vector3 *value);
  // The history's pushes (replaypath.cpp's inlines)
  void PushValue(Vector3 *value);
  void PushDiff(Vector3 *diff2);
  void PushAngleDiff(SVector *angles);
  // The newest value as an angle, into out (replaypath.cpp's inline)
  void GetAngle(SVector *out);
};

// A path's frame: its time step's change, a position and an angle
struct ReplayPathFrame {
  int m_stepChange; // the step (ticks since the last frame) less the last one
  Vector3 m_pos;
  SVector m_angles;
};

#define REPLAY_PATH_BUFFER_SIZE 0x2800 // a path's stream's bytes (Alloc)
// the bytes a frame may take (226 bits): a path's stream is full under them
#define REPLAY_PATH_MIN_ROOM 0x1C
#define REPLAY_PATH_MAX_LAPS 8 // ReplayPath::m_lapTimes

// The path's recorder (0x118 bytes): its bit stream, and the positions' and
// angles' histories
struct ReplayPath {
  enum { FRAME_TICKS = 3 };   // a frame recorded every FRAME_TICKS ticks
  enum { NO_RACE_TIME = -1 }; // m_raceTime: not recorded in a race
  int m_written;              // frames written
  int m_read;                 // frames read
  BitStream m_stream;         // 0x08
  int m_ticks;                // ticks to the next frame
  ReplayHist m_posHist;
  ReplayHist m_angHist;
  ReplayPathFrame m_last;  // the last frame read
  ReplayPathFrame m_frame; // the frame read
  int m_lastStep;          // the step before m_step (never read)
  int m_step;              // the last frame's step, in ticks
  int m_lastTime;          // the time of the frame before the last
  int m_time;              // the last frame's (recording: the ticks so far)
  int m_playTime; // the ticks played: m_lastTime to m_time interpolates
  int m_raceTime; // the race's time the path was recorded in (or NO_RACE_TIME;
                  // CModuleMr3::RaceOver gives it to the replayed entry)
  int m_lapTimes[REPLAY_PATH_MAX_LAPS]; // its lap times (only written, never
                                        // read)
  int m_unused114; // only written (-1, eight times in a loop: just past
                   // m_lapTimes), never read

  void Alloc();
  void Free();
  int HasRoom();
  ReplayPath *Copy(ReplayPath *src);
  void Reset(int all);
  void Clear();
  void Rewind();
  void WriteFrame(ReplayPathFrame *frame);
  void ReadFrame(ReplayPathFrame *frame);
  void Record(int elapsed, Vector3 pos, SVector ang);
  int Play(int elapsed, Vector3 *pos, SVector *ang);
  // The last frame read made the one before (replaypath.cpp's inline)
  void KeepLastFrame(Vector3 *lastPos, Vector3 *pos);
  int HasFrames();     // a frame left to read
  void ClearWritten(); // no frames written

  ReplayPath();  // its stream cleared, reset
  ~ReplayPath(); // freed
};

extern int
    gReplayDesyncs; // the frames played where the bike wasn't where it was

// Two blocks of a demo's header (mr3.h's DemoHeader), each copied as one
struct ReplayDemoSeats {
  Seat m_seat[5]; // copied as one
};
struct ReplayDemoWords {
  int m_w[5]; // copied as one
};

#endif
