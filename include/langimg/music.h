#ifndef LANGIMG_MUSIC_H
#define LANGIMG_MUSIC_H

/* The music: one CD track played, stopped, and whether it has ended
 * (chunk_74c), on the game's wrappers of cdaudio.cpp's player (Cd::Music*,
 * archive.h). */

class Music {
public:
  // The track list Play hands Cd::MusicPlay: one track
  static int s_tracks[];
  // Track index (the CD's track index + 1) played, looped when loop is set
  static void Play(int track, int loop);
  // Stops the music, waiting for the drive if wait
  static void Stop(int wait);
  // Whether the music has stopped (its end, or a stop); the flag is cleared
  static int Ended(void);
};

#endif
