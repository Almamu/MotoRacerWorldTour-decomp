#ifndef LANGIMG_REPLAY_H
#define LANGIMG_REPLAY_H

// The race's recorders (chunks 45c, 47), each on a bit stream (bitstream.h,
// at their 0x42C and 0x08): ReplayInput, a bike's controls frame by frame
// (each field after a bit saying it's the last frame's) with up to 256 events
// and a check that the bike is where it was (the parity of its position's
// bits); and ReplayPath, a bike's position and angle every third tick, as
// the changes of their second differences, played back between the last two
// frames read. chunk_38 records and plays them (gReplayPathRecorded,
// gReplayPathPlayed). The class names are placeholders.

#include "common.h"
#include "langimg/bitstream.h"
#include "langimg/gamestate.h"
#include "langimg/vector.h"
#include "psyq.h"

struct CobjetMotoHumain;

// An event: three values packed into a word (13 bits: the frame, 5, 14)
struct ReplayEvent {
  u32 m_a : 13;
  u32 m_b : 5;
  u32 m_c : 14;

  int Set(u32 a, u32 b, u32 c);
};

// A frame of the controls (12 bytes): ReplayControls' fields it keeps
struct ReplayInputFrame {
  u16 m_held;   // the buttons held (CModuleMr3::RecordControls' f)
  u8 m_time;    // the frame's time (ReplayInput::SetFrameTime)
  s8 m_seqDone; // the sequence finished, or -1
  s8 m_steer, m_throttle, m_pitch; // three bytes compared as one
  s8 m_parity;                     // the parity of the bike's position's bits
  s8 m_steerAxis, m_throttleAxis, m_pitchAxis;
  u8 m_0B; // no use as a field (only its place in the struct)
};

// The same 12 bytes as words
struct ReplayInputWords {
  int m_00, m_04, m_08; // no use as a field (only its place in the struct)
};

// A bike's controls, as the recorder reads them: controls.h's BikeControls'
// first 14 bytes, its bytes unsigned (chunk_38 passes its BikeControls cast)
struct ReplayControls {
  short m_held;
  u8 m_02[2];
  u8 m_steer, m_throttle, m_06,
      m_pitch; // no use as a field (only its place in the struct)
  u8 m_steerAxis, m_throttleAxis, m_pitchAxis,
      m_0B;           // no use as a field (only its place in the struct)
  u8 m_0C, m_seqDone; // no use as a field (only its place in the struct)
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

  int Alloc(int a, int b, int c, int d, int e);
  void Clear();
  void Rewind();
  ReplayEvent *Event(); // at the cursor, or 0
  int AddEvent(u32 b, u32 c);
  int SetFrameTime(short ms); // the frame's time, into m_cur
  int SetControls(int a, ReplayControls *d);
  int Record();
  int Write();
  int Read();
  int Play(ReplayControls *d, u16 *out);
  void SetParity(CobjetMotoHumain *s);  // the bike's, into the frame
  int CheckParity(CobjetMotoHumain *s); // 1 if it differs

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

  void FromDiff(Vector3 *v);
  void FromValue(Vector3 *v);
};

// A path's frame: its time step's change, a position and an angle
struct ReplayPathFrame {
  int m_stepChange; // the step (ticks since the last frame) less the last one
  Vector3 m_pos;
  SVECTOR m_angles;
};

// The path's recorder (0x118 bytes): its bit stream, and the positions' and
// angles' histories
struct ReplayPath {
  int m_written;      // frames written
  int m_read;         // frames read
  BitStream m_stream; // 0x08
  int m_ticks;        // ticks to the next frame
  ReplayHist m_posHist;
  ReplayHist m_angHist;
  ReplayPathFrame m_last;  // the last frame read
  ReplayPathFrame m_frame; // the frame read
  int m_lastStep;          // the step before m_step (never read)
  int m_step;              // the last frame's step, in ticks
  int m_lastTime;          // the time of the frame before the last
  int m_time;              // the last frame's (recording: the ticks so far)
  int m_playTime; // the ticks played: m_lastTime to m_time interpolates
  int m_F0;       // m_F0, m_F4, m_114: set to -1 or copied, never read
  int m_F4[8];    // only written, never read
  int m_114;      // only written, never read

  void Alloc();
  void Free();
  int HasRoom();
  ReplayPath *Copy(ReplayPath *src);
  void Reset(int all);
  void Clear();
  void Rewind();
  void WriteFrame(ReplayPathFrame *f);
  void ReadFrame(ReplayPathFrame *f);
  void Record(int dt, Vector3 pos, SVECTOR ang);
  int Play(int dt, Vector3 *pos, SVECTOR *ang);

  ReplayPath();  // its stream cleared, reset
  ~ReplayPath(); // freed
};

#ifdef __cplusplus
extern "C" {
#endif
extern int
    gReplayDesyncs; // the frames played where the bike wasn't where it was
extern ReplayPath gReplayPathPlayed, gReplayPathRecorded;
// The same declared small (an int), so each address is one la (chunks 36c, 37b)
extern int gReplayPathPlayedSmall asm("gReplayPathPlayed");
extern int gReplayPathRecordedSmall asm("gReplayPathRecorded");
extern int gReplayPathPlayedUsers; // how many times constructed

int VecBitParity(Vector3 v);

// ReplayPath's constructor and destructor by their symbols, for the two
// static paths CModuleMr3StaticInit and its fini construct and destroy in
// place (behind their users' counts)
ReplayPath *ReplayPathInit(ReplayPath *o) asm("__10ReplayPath");
void ReplayPathDelete(ReplayPath *o, int flags) asm("_._10ReplayPath");
int ReplayPathHasFrames(int *q);
// A path's m_written cleared (its first word: the callers pass
// gReplayPathPlayedSmall)
void ReplayPathClearWritten(int *q);

// Two blocks of a demo's header (mr3.h's DemoHeader), each copied as one
struct ReplayDemoSeats {
  Seat m_seat[5]; // copied as one
};
struct ReplayDemoWords {
  int m_w[5]; // copied as one
};

#ifdef __cplusplus
}
#endif

#endif
