#ifndef LANGIMG_LOADING_H
#define LANGIMG_LOADING_H

// The game's start-up and its loading screens (chunk_72): the systems set
// up, a picture shown full screen while loading, and the spinner the CD
// audio draws while it waits.

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int gSpinnerSize;       // 0 to 5, back and forth
extern int gSpinnerStep;       // +1 or -1
extern char gDefaultPicture[]; // shown when a picture can't be loaded

// The game started: its state reset (gGameState), the GTE, the CD and its audio
// (the spinner drawn while it waits), the display, MR3.DAT
int GameInit(void);
// The CD and its audio started (CdInit, then the CD audio's); -1 when a step fails
int CdStart(int a);
// 32 lines out from (460, 425), their length swinging with gSpinnerSize
void LoadingSpinnerDraw(void);
// A picture (name, else gDefaultPicture) shown full screen
void ShowPicture(int x, char *name);

#ifdef __cplusplus
}
#endif

#endif
