#ifndef LANGIMG_LOADING_H
#define LANGIMG_LOADING_H

// The game's start-up and its loading screens (chunk_72): the systems set
// up, a picture shown full screen while loading, and the spinner the CD
// audio draws while it waits.

#include "common.h"
#include "langimg/vrm.h" // first: Vrm::s_table declared before Loading's

// The loading screens: the spinner the CD audio draws while it waits, a
// picture shown full screen
class Loading {
public:
  static int s_spinnerSize;       // 0 to 5, back and forth
  static int s_spinnerStep;       // +1 or -1
  static char s_defaultPicture[]; // shown when a picture can't be loaded
  // 1 at the start, 2 once a scene's key is pressed (Scene::Press, through
  // SetStartPhase); nothing reads it
  static int s_startPhase;

  // 32 lines out from (460, 425), their length swinging with s_spinnerSize
  static void DrawSpinner(void);
  // A picture (name, else s_defaultPicture) shown full screen
  static void ShowPicture(int x, const char *name);
  // s_startPhase set (chunk_72e; the scene's Scene::Press sets 2)
  static void SetStartPhase(int a);

  // chunk_72's .sbss: 0x108 bytes nothing reads, then Vrm::s_table (GCC 2.91
  // writes uninitialized static members in the reverse of their declarations:
  // this header includes vrm.h first, so this one comes before s_table)
  static int s_unreadWords[66];
};

// The game started: its state reset (gGameState), the GTE, the CD and its audio
// (the spinner drawn while it waits), the display, MR3.DAT
int GameInit(void);
// Empty: main calls it after GameInit and GameSetup, before its loop
void GameStartHook(void);

#endif
