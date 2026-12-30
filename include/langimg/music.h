#ifndef LANGIMG_MUSIC_H
#define LANGIMG_MUSIC_H

/* The music: the game's wrappers of lib/cdaudio's player (chunk_72d), and on
 * them one CD track played, stopped, and whether it has ended (chunk_74c). */

// count tracks of a list played (mode: 0x100 to loop them); 1
int CdMusicPlay(int *tracks, int count, int mode);
// Stops playing, waiting for the drive if wait; 1 when it was playing
int CdMusicStop(int wait);
// Called with 2 before each play or stop: returns 1, the argument unread (the
// game's version does nothing)
int CdMusicPrepare(int a);
// The player's states run, once a frame
void CdMusicUpdate(void);

// The track list MusicPlay hands CdMusicPlay: one track
extern int gMusicTracks[];
// Track n (the CD's track n + 1) played, looped when loop is set
void MusicPlay(int n, int loop);
// Stops the music, waiting for the drive if wait
void MusicStop(int wait);
// Whether the music has stopped (its end, or a stop); the flag is cleared
int MusicEnded(void);

#endif
