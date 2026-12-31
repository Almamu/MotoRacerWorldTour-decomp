#ifndef CDAUDIO_H
#define CDAUDIO_H

#include "common.h"
#include <libcd.h>

// The game's CD audio (cdaudio.cpp): the music tracks played from the CD, a
// list of them played, faded and stopped, their volume and mixing, and the
// drive watched and recovered after errors. Built apart from the game: GCC
// 2.91.66, split addresses, no $gp (docs/source_files.md, "The CD audio").
// CdAudio is an invented name (the original's isn't known); the Cd class
// (archive.h) wraps it for the game (Cd::Music*).

#define CDAUDIO_TOC_ENTRIES 101  // CdGetToc's table: the tracks and the end
#define CDAUDIO_WAIT_FRAMES 600  // Wait's longest
#define CDAUDIO_VOLUME_FULL 0x80 // the CD volume (Sound's), and CdMix's
#define CDAUDIO_DEFAULT_FADE 5   // the frames a fade takes, at first
#define CDAUDIO_CD_INTERRUPT 2   // the CD drive's interrupt (InterruptCallback)
#define CDAUDIO_STATUS_ERROR                                                   \
  8 // s_status after a drive error, and what the
    // error callback is told
#define CDAUDIO_STAT_SHELL_OPEN 0x10 // the drive's status bit: its shell open

#define CD_AUDIO_PLAY_LOOP_MASK 0xFF // Play's mode: the loop flag's byte

class CdAudio {
public:
  // The player's state (s_state)
  enum {
    STATE_IDLE = 0,
    STATE_STOP_FADE = 7,  // fading out to stop
    STATE_START = 9,      // a track to start
    STATE_NEXT_FADE = 10, // fading out before the next (STATE_NEXT_START)
    STATE_PLAYING = 11,
    STATE_NEXT_START = 12,
    STATE_PAUSE_FADE = 13, // fading out to pause (STATE_PAUSED)
    STATE_PAUSED = 14,
    STATE_RESUME = 15 // going on after a pause
  };
  // Play's mode: the low byte the loop flag, then the fade bit
  enum {
    PLAY_LOOP = 0x01,
    PLAY_FADE = 0x100 // the playing track faded out first
  };

  // The player's state, its .data (in this order: no $gp, so the small
  // globals are .data)
  static volatile int s_state;
  static int s_errors;    // the drive's errors recovered from (Recover counts)
  static int s_status;    // the drive's status (CDAUDIO_STATUS_ERROR: an error)
  static int s_shellOpen; // the drive's shell was open
  // Set when a track ends or the player stops, cleared when it plays
  static volatile int s_ended;
  static int s_fadeSteps; // the frames a fade takes
  static int s_volume;    // the CD volume
  static int s_on;        // started (Start) and not ended (End)

  // Started: CD audio mixed in stereo, errorCallback told of the drive's
  // errors (CDAUDIO_STATUS_ERROR)
  static void Start(void (*errorCallback)(int));
  // Ended: the drive paused, the CD interrupt's callback removed
  static void End(void);
  // The disc's table of contents read; the number of tracks
  static int ReadToc(void);
  // Once a frame: watches the drive and runs the player's states
  static void Update(void);
  // The drive's ready callback: errors noted; at a track's end, the next (or
  // the first again when looping)
  static void Ready(int status, u8 *result);
  // count tracks of the list played (mode: PLAY_*); 1
  static int Play(int *tracks, int count, int mode);
  // Stopped (faded out), waiting for the drive if wait; 0 if it wasn't
  // playing
  static int Stop(int wait);
  static int Ended(void);                      // s_ended
  static void SetEnded(int ended);             // s_ended set
  static void SetVolume(int volume);           // the CD volume set
  static void SetFadeSteps(int steps);         // s_fadeSteps, at least 1
  static void SetWaitCallback(void (*f)(int)); // called while Wait waits
  // The drive polled: the track restarted after an error, or once its shell
  // opened
  static void Poll(void);
  // Waits, at most CDAUDIO_WAIT_FRAMES, for the player to go idle: the frames
  // left, -1 if an error was recovered from meanwhile
  static int Wait(void);
  // The drive reset and the track restarted after an error
  static void Recover(void);
  static void Mono(void);   // CD audio in mono, each channel to both speakers
  static void Stereo(void); // in stereo, each channel to its own speaker

private:
  // The CD volume to the sound engine (SndEngine::SetCdVolume, both channels)
  static void SetMixVolume(int volume);

  // Its .bss, from its end (g++ writes them in .bss last declared first:
  // cdaudio.cpp), the words nothing reads among them
  static int s_unread4;
  static int s_tocCount;                    // the number of tracks (CdGetToc)
  static int s_track;                       // the track playing, from the first
  static CdlLOC s_toc[CDAUDIO_TOC_ENTRIES]; // the tracks' positions
  static int s_unread3;
  static int s_trackCount;             // the number of tracks to play
  static int s_fadeStep;               // the fade's step
  static void (*s_errorCallback)(int); // told of errors
  static int s_unread2;
  static void (*s_waitCallback)(int); // called while waiting (Wait)
  static int s_waitArg;               // the wait callback's argument
  static int s_fadeVolume;            // the volume, << 16
  static int *s_tracks;               // the tracks to play, indices into s_toc
  static int s_unread1;
  static int s_loop; // loop the tracks
  static int s_unread0;
};

#endif
