#ifndef CDAUDIO_H
#define CDAUDIO_H

#include "common.h"

/* The game's CD audio (cdaudio.cpp): the music tracks played from the CD, a
 * list of them played, faded and stopped, their volume and mixing, and the
 * drive watched and recovered after errors. Built apart from the game:
 * GCC 2.91.66, split addresses, no $gp (docs/source_files.md). Plain names,
 * with C linkage. */

// The player's state: 0 idle; 9 a track to start, 11 playing; 10 and 13 fading
// out before the next (12, 14), 7 fading out to stop, 15 going on after a pause
extern volatile int gCdDaState;
extern int
    gCdDaErrors; // the drive's errors recovered from (CdDaRecover counts)
extern int gCdDaStatus; // the drive's status (8: an error)
extern int D_800B875C;  // compared before and after CdDaWait; nothing writes it
extern int gCdDaShellOpen; // the drive's shell was open
// Set when a track ends or the player stops, cleared when it plays (CdDaEnded)
extern volatile int gCdDaEndedFlag;
extern int gCdDaFadeSteps; // the frames a fade takes
extern int gCdDaVolume;    // the CD volume
extern int gCdDaOn;        // started (CdDaStart) and not ended (CdDaEnd)

// Started: CD audio mixed in stereo, f told of the drive's errors (8)
void CdDaStart(void (*f)(int));
// Ended: the drive paused, the CD interrupt's callback removed
void CdDaEnd(void);
// The disc's table of contents read; the number of tracks
int CdDaReadToc(void);
// Once a frame: watches the drive and runs the player's states
void CdDaUpdate(void);
// The drive's ready callback: errors noted; at a track's end, the next (or the
// first again when looping)
void CdDaReady(int status, u8 *result);
// CdDaPlay's mode: the low byte the loop flag, then the fade bit
enum {
  CDDA_LOOP = 0x01,
  CDDA_LOOP_MASK = 0xFF,
  CDDA_FADE = 0x100 // the playing track faded out first
};

// count tracks of the list played (mode: CDDA_*); 1
int CdDaPlay(int *tracks, int count, int mode);
// Stopped (faded out), waiting for the drive if wait; 0 if it wasn't playing
int CdDaStop(int wait);
int CdDaEnded(void);                      // gCdDaEndedFlag
void CdDaSetEnded(int x);                 // gCdDaEndedFlag set
void CdDaSetVolume(int vol);              // the CD volume set (0x80 full)
void CdDaSetFadeSteps(int n);             // gCdDaFadeSteps set, at least 1
void CdDaSetWaitCallback(void (*f)(int)); // called while CdDaWait waits
// The drive polled: the track restarted after an error, or once its shell
// opened
void CdDaPoll(void);
// Waits, at most 600 frames, for the player to go idle: the frames left, -1 if
// an error was recovered from meanwhile
int CdDaWait(void);
// The drive reset and the track restarted after an error
void CdDaRecover(void);
void CdDaMono(void);   // CD audio in mono, each channel to both speakers
void CdDaStereo(void); // in stereo, each channel to its own speaker

#endif
