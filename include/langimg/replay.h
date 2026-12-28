#ifndef LANGIMG_REPLAY_H
#define LANGIMG_REPLAY_H

// The race's recorders (chunks 45c, 47), each on a bit stream (bitstream.h,
// at their 0x42C and 0x08): ReplayInput, a bike's controls frame by frame
// (each field after a bit saying it's the last frame's) with up to 256 events
// and a check that the bike is where it was (the parity of its position's
// bits); and ReplayPath, a bike's position and angle every third tick, as
// the changes of their second differences, played back between the last two
// frames read. chunk_38 records and plays them (gReplayPathRecorded,
// gReplayPathPlayed). Plain names: no class is known.

#include "common.h"
#include "psyq.h"
#include "langimg/vector.h"
#include "langimg/bitstream.h"

struct CobjetMotoHumain;

#ifdef __cplusplus
extern "C" {
#endif

// An event: three values packed into a word (13 bits: the frame, 5, 14)
struct ReplayEvent {
    u32 m_a : 13;
    u32 m_b : 5;
    u32 m_c : 14;
};

// A frame of the controls (12 bytes)
struct ReplayInputFrame {
    u16 m_00;
    u8 m_02;
    s8 m_03;
    s8 m_04, m_05, m_06; // three bytes compared as one
    s8 m_parity;         // the parity of the bike's position's bits
    s8 m_08, m_09, m_0A;
    u8 m_0B;
};

// The same 12 bytes as words
struct ReplayInputWords {
    int m_00, m_04, m_08;
};

// A bike's controls, as the recorder reads them: controls.h's BikeControls' first 14 bytes, its
// bytes unsigned (chunk_38 passes its BikeControls cast)
struct ReplayControls {
    short m_00;
    u8 m_02[2];
    u8 m_04, m_05, m_06, m_07;
    u8 m_08, m_09, m_0A, m_0B;
    u8 m_0C, m_0D;
};

// The controls' recorder (0x458 bytes)
struct ReplayInput {
    u32 m_recorded; // frames recorded (up to 8000)
    u32 m_played;   // frames played
    int m_08;
    ReplayEvent m_items[0x100]; // 0x0C
    u32 m_cursor;               // the cursor
    u32 m_count;                // the events' count
    ReplayInputFrame m_cur;     // 0x414
    ReplayInputFrame m_prev;    // 0x420, what the next frame is read against
    BitStream m_stream;         // 0x42C
    int m_size;                 // its size
};

// Five values, the newest last, and the differences between them
struct ReplayHist {
    Vector3 m_00;
    Vector3 m_0C;
    Vector3 m_18;
    Vector3 m_24;
    Vector3 m_30;
};

// A path's frame: a value, a position and an angle
struct ReplayPathFrame {
    int m_00;
    Vector3 m_04;
    SVECTOR m_10;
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
    int m_DC;
    int m_E0;
    int m_E4;
    int m_E8;
    int m_EC;
    int m_F0;
    int m_F4[8];
    int m_114;
};

extern int gReplayDesyncs; // the frames played where the bike wasn't where it was
extern ReplayPath gReplayPathPlayed, gReplayPathRecorded;
// The same declared small (an int), so each address is one la (chunks 36c, 37b)
extern int gReplayPathPlayedSmall asm("gReplayPathPlayed");
extern int gReplayPathRecordedSmall asm("gReplayPathRecorded");

int ReplayEventSet(ReplayEvent *out, u32 a, u32 b, u32 c);
ReplayInput *ReplayInputInit(ReplayInput *o);
void ReplayInputDelete(ReplayInput *o, int flags);
int ReplayInputAlloc(ReplayInput *o, int a, int b, int c, int d, int e);
void ReplayInputClear(ReplayInput *t);
void ReplayInputRewind(ReplayInput *t);
ReplayEvent *ReplayInputEvent(ReplayInput *t); // at the cursor, or 0
int ReplayInputAddEvent(ReplayInput *t, u32 b, u32 c);
int ReplayInputSetFrameTime(ReplayInput *t, short ms); // the frame's time, into m_cur
int ReplayInputSetControls(ReplayInput *t, int a, ReplayControls *d);
int ReplayInputRecord(ReplayInput *t);
int ReplayInputWrite(ReplayInput *t);
int ReplayInputRead(ReplayInput *t);
int ReplayInputPlay(ReplayInput *t, ReplayControls *d, u16 *out);
int VecBitParity(Vector3 v);
void ReplayInputSetParity(ReplayInput *t, CobjetMotoHumain *s);  // the bike's, into the frame
int ReplayInputCheckParity(ReplayInput *t, CobjetMotoHumain *s); // 1 if it differs

ReplayPath *ReplayPathInit(ReplayPath *o);
void ReplayPathDelete(ReplayPath *o, int flags);
void ReplayPathAlloc(ReplayPath *o);
void ReplayPathFree(ReplayPath *o);
int ReplayPathHasRoom(ReplayPath *o);
int ReplayPathHasFrames(int *q);
ReplayPath *ReplayPathCopy(ReplayPath *o, ReplayPath *src);
// A path's m_written cleared (its first word: the callers pass gReplayPathPlayedSmall)
void ReplayPathClearWritten(int *q);
void ReplayPathReset(ReplayPath *o, int all);
void ReplayPathClear(ReplayPath *o);
void ReplayPathRewind(ReplayPath *o);
void ReplayPathWriteFrame(ReplayPath *o, ReplayPathFrame *f);
void ReplayPathReadFrame(ReplayPath *o, ReplayPathFrame *f);
void ReplayPathRecord(ReplayPath *o, int dt, Vector3 pos, SVECTOR ang);
int ReplayPathPlay(ReplayPath *o, int dt, Vector3 *pos, SVECTOR *ang);
void ReplayHistFromDiff(ReplayHist *h, Vector3 *v);
void ReplayHistFromValue(ReplayHist *h, Vector3 *v);

#ifdef __cplusplus
}
#endif

#endif
