#include "langimg/cdaudio.h"
#include "common.h"
#include "langimg/archive.h"
#include "langimg/sound.h"
#include <libapi.h>
#include <libcd.h>
#include <libetc.h>
#include <stdio.h>

extern "C" {
int CD_sync(int mode, u8 *result); /* libcd's */
}

/* The player's state, this file's .data (0x800B8734): no $gp, so the small
 * globals are .data, in order; the words nobody reads keep placeholders
 * (the first four too: the start of .data, before s_state). */
int D_800B8734 = 0;
int D_800B8738 = 0;
int D_800B873C = 0;
int D_800B8740 = 0;
volatile int CdAudio::s_state = CdAudio::STATE_IDLE;
int D_800B8748 = 0;
int D_800B874C = 0;
int D_800B8750 = 0;
int CdAudio::s_errors = 0;
int CdAudio::s_status = 0;
int D_800B875C = 0; /* compared before and after Wait; nothing writes it */
int D_800B8760 = 0;
int CdAudio::s_shellOpen = 0;
int D_800B8768 = 0;
int D_800B876C = 0;
int D_800B8770 = 0;
int D_800B8774 = 0;
volatile int CdAudio::s_ended = 0;
int CdAudio::s_fadeSteps = CDAUDIO_DEFAULT_FADE;
int CdAudio::s_volume = CDAUDIO_VOLUME_FULL;
int CdAudio::s_on = 0;

/* And its .bss (0x800CC4C8-0x800CC698), in this order (g++ writes them in
 * .data, maspsx_plus.py's --space-to-bss in .bss: psylink's .bss starts with
 * the first), the words nothing reads among them. g++ writes a class's
 * uninitialized static members last declared first: cdaudio.h declares
 * them from the last. */
int CdAudio::s_unread0;
int CdAudio::s_loop;
int CdAudio::s_unread1;
int *CdAudio::s_tracks;
int CdAudio::s_fadeVolume;
int CdAudio::s_waitArg;
void (*CdAudio::s_waitCallback)(int);
int CdAudio::s_unread2;
void (*CdAudio::s_errorCallback)(int);
int CdAudio::s_fadeStep;
int CdAudio::s_trackCount;
int CdAudio::s_unread3;
CdlLOC CdAudio::s_toc[CDAUDIO_TOC_ENTRIES];
int CdAudio::s_track;
int CdAudio::s_tocCount;
int CdAudio::s_unread4;

/* This file saw SndSetCdVolume (the CD volume) with short parameters, the
 * sound engine's with s8 ones: the calls extend the volume to 16 bits. */
inline void CdAudio::SetMixVolume(int volume) {
  ((void (*)(int, short, short))SndSetCdVolume)(0, volume, volume);
}

/* Once a frame: watches the drive and runs the player's states (9: start
 * a track, 10 and 13: fade, 7: fade out and stop, 12 and 15: go on).
 * Each fade's step is subtracted in one statement, before the count goes
 * up: through a variable, or counted first, the registers differ. */
void CdAudio::Update(void) {
  u8 param[8];
  u8 result[8];
  int status;

  if (!s_on || s_state == STATE_PLAYING || !s_state) {
    return;
  }
  status = CD_sync(1, 0); /* 1: its status, without waiting */
  if (status == CdlDiskError) {
    s_status = CDAUDIO_STATUS_ERROR;
    if (Cd::ShellOpen()) {
      s_shellOpen = 1;
      if (s_state == STATE_PLAYING) {
        s_state = STATE_START;
      }
    } else {
      s_shellOpen = 0;
    }
    return;
  }
  if (status != CdlComplete) {
    return;
  }
  if (s_state == STATE_START) {
    SetMixVolume(s_volume);
    param[0] = CdlModeDA | CdlModeAP;
    CdControlB(CdlSetmode, param, result);
    CdControlF(CdlPlay, (u8 *)&s_toc[s_tracks[s_track]]);
    s_state = STATE_PLAYING;
  }
  if (s_state == STATE_NEXT_FADE) {
    SetMixVolume(s_fadeVolume >> 16);
    if (!(s_fadeStep < s_fadeSteps)) {
      CdControlF(CdlPause, 0);
      s_state = STATE_NEXT_START;
    }
    s_fadeVolume -= (s_volume << 16) / s_fadeSteps;
    s_fadeStep++;
  } else if (s_state == STATE_NEXT_START) {
    SetMixVolume(s_volume);
    param[0] = CdlModeDA | CdlModeAP;
    CdControlB(CdlSetmode, param, result);
    CdControlF(CdlPlay, (u8 *)&s_toc[s_tracks[s_track]]);
    s_state = STATE_PLAYING;
  }
  if (s_state == STATE_STOP_FADE) {
    if (s_volume) {
      SetMixVolume(s_fadeVolume >> 16);
    }
    if (!(s_fadeStep < s_fadeSteps) || !s_volume) {
      param[0] = CdlModeSpeed;
      CdControlB(CdlSetmode, param, result);
      CdControlF(CdlPause, 0);
      s_state = STATE_IDLE;
    }
    s_fadeVolume -= (s_volume << 16) / s_fadeSteps;
    s_fadeStep++;
  }
  if (s_state == STATE_PAUSE_FADE) {
    SetMixVolume(s_fadeVolume >> 16);
    if (!(s_fadeStep < s_fadeSteps)) {
      CdControlF(CdlPause, 0);
      s_state = STATE_PAUSED;
    }
    s_fadeVolume -= (s_volume << 16) / s_fadeSteps;
    s_fadeStep++;
  }
  if (s_state == STATE_RESUME) {
    SetMixVolume(s_volume);
    CdControlF(CdlPlay, 0);
    s_state = STATE_PLAYING;
  }
}

/* The drive's callback: notes errors and, at the end of a track, goes on
 * to the next one (or back to the first when looping). */
void CdAudio::Ready(int status, u8 *result) {
  if (status == CdlDiskError) {
    s_status = CDAUDIO_STATUS_ERROR;
    if (result[0] & CDAUDIO_STAT_SHELL_OPEN) {
      s_shellOpen = 1;
      if (s_state == STATE_PLAYING) {
        s_state = STATE_START;
      }
    } else {
      s_shellOpen = 0;
    }
  }
  if (status == CdlDataEnd && s_state == STATE_PLAYING) {
    s_ended = 1;
    CdControlF(CdlPause, 0);
    if (s_track < s_trackCount - 1) {
      s_track++;
      s_state = STATE_START;
    } else {
      s_track = 0;
      if (s_loop) {
        s_state = STATE_START;
      } else {
        s_state = STATE_IDLE;
      }
    }
  }
}

int CdAudio::Ended(void) { return s_ended; }

/* The store stays out of the return's delay slot: the variable is
 * volatile. */
void CdAudio::SetEnded(int ended) { s_ended = ended; }

/* Plays count tracks of a list. */
int CdAudio::Play(int *tracks, int count, int mode) {
  s_tracks = tracks;
  s_trackCount = count;
  s_track = 0;
  s_loop = mode & PLAY_LOOP_MASK;
  EnterCriticalSection();
  CdReadyCallback(Ready);
  s_fadeStep = 0;
  s_fadeVolume = s_volume << 16;
  printf("Play DA\n");
  s_ended = 0;
  if (mode & PLAY_FADE) {
    if (s_state == STATE_PLAYING) {
      s_state = STATE_NEXT_FADE;
    } else {
      s_state = STATE_START;
    }
  } else {
    s_state = STATE_START;
  }
  ExitCriticalSection();
  return 1;
}

/* Stops playing, waiting for the drive if wait. */
int CdAudio::Stop(int wait) {
  if (s_state == STATE_START || s_state == STATE_NEXT_FADE ||
      s_state == STATE_PLAYING || s_state == STATE_NEXT_START ||
      s_state == STATE_PAUSED || s_state == STATE_PAUSE_FADE ||
      s_state == STATE_RESUME) {
    s_fadeStep = 0;
    s_state = STATE_STOP_FADE;
    s_fadeVolume = s_volume << 16;
    printf("Stop Play\n");
    if (wait) {
      printf("Stop Play W:%d\n", Wait());
    }
    s_ended = 1;
    EnterCriticalSection();
    CdReadyCallback(0);
    ExitCriticalSection();
    return 1;
  }
  printf("Stop Play E:\n");
  return 0;
}

/* Strings nothing in the executable uses (code compiled out, or in
 * another file): spelled out where they are. */
extern const char gCdDaPausePlayMessage[] = "Pause Play\n";
extern const char gCdDaUnpausePlayMessage[] = "UnPause Play\n";

/* Sets the CD volume. */
void CdAudio::SetVolume(int volume) {
  SetMixVolume(volume);
  s_volume = volume;
}

void CdAudio::SetFadeSteps(int steps) {
  if (steps > 0) {
    s_fadeSteps = steps;
  } else {
    s_fadeSteps = 1;
  }
}

/* Polls the drive: restarts the track after an error, or once when it
 * reports it stopped. */
void CdAudio::Poll(void) {
  if (s_status == CDAUDIO_STATUS_ERROR) {
    Recover();
  } else if (Cd::ShellOpen() && s_shellOpen != 1) {
    Recover();
    s_shellOpen = 1;
  } else {
    s_shellOpen = 0;
  }
}

/* Waits, at most 600 frames, for the player to go idle; returns the
 * frames left, or -1 if a track changed meanwhile. */
int CdAudio::Wait(void) {
  int errorsBefore;
  int unwrittenBefore;
  int framesLeft;

  EnterCriticalSection();
  errorsBefore = s_errors;
  unwrittenBefore = D_800B875C;
  ExitCriticalSection();
  framesLeft = CDAUDIO_WAIT_FRAMES;
  while (s_state) {
    framesLeft--;
    Poll();
    if (s_waitCallback) {
      s_waitCallback(s_waitArg);
    }
    VSync(0);
    if (framesLeft <= 0) {
      break;
    }
  }
  if (errorsBefore != s_errors || unwrittenBefore != D_800B875C) {
    return -1;
  }
  return framesLeft;
}

/* Recovers from a drive error: resets it and restarts the track. */
void CdAudio::Recover(void) {
  printf("Error CD\n");
  CdInit();
  EnterCriticalSection();
  Start(s_errorCallback);
  ExitCriticalSection();
  ReadToc();
  if (s_errorCallback) {
    s_errorCallback(CDAUDIO_STATUS_ERROR);
  }
  s_status = 0;
  s_errors++;
}

/* Strings nothing in the executable uses (code compiled out, or in
 * another file): spelled out where they are. */
extern const char gCdDaSetmodeErrorMessage[] = "CdlSetmode Error\n";
extern const char gCdDaReadNErrorMessage[] = "CdlReadN Error\n";
extern const char gCdDaReadyErrorMessage[] = "CdReady Error\n";
extern const char gCdDaGetSectorErrorFormat[] = "CdGetSector Error %d/%d\n";
extern const char gCdDaPauseErrorMessage[] = "CdlPause Error\n";

/* Reads the disc's table of contents. */
int CdAudio::ReadToc(void) { return s_tocCount = CdGetToc(s_toc); }

/* Sets the function called while waiting. */
void CdAudio::SetWaitCallback(void (*f)(int)) { s_waitCallback = f; }

/* Starts playing, in stereo. */
void CdAudio::Start(void (*errorCallback)(int)) {
  CdlATV mix;

  mix.val0 = CDAUDIO_VOLUME_FULL;
  mix.val1 = 0;
  mix.val2 = CDAUDIO_VOLUME_FULL;
  mix.val3 = 0;
  CdMix(&mix);
  s_errorCallback = errorCallback;
  s_on = 1;
  s_waitCallback = 0;
}

/* Stops: pauses the drive and removes the CD interrupt's callback. */
void CdAudio::End(void) {
  s_on = 0;
  s_errorCallback = 0;
  CdControlB(CdlPause, 0, 0);
  EnterCriticalSection();
  InterruptCallback(CDAUDIO_CD_INTERRUPT, 0);
  ExitCriticalSection();
}

/* CD audio in mono: each channel to both speakers. */
void CdAudio::Mono(void) {
  CdlATV mix;

  mix.val0 = CDAUDIO_VOLUME_FULL;
  mix.val1 = CDAUDIO_VOLUME_FULL;
  mix.val2 = CDAUDIO_VOLUME_FULL;
  mix.val3 = CDAUDIO_VOLUME_FULL;
  CdMix(&mix);
}

/* CD audio in stereo: each channel to its own speaker. */
void CdAudio::Stereo(void) {
  CdlATV mix;

  mix.val0 = CDAUDIO_VOLUME_FULL;
  mix.val1 = 0;
  mix.val2 = CDAUDIO_VOLUME_FULL;
  mix.val3 = 0;
  CdMix(&mix);
}
