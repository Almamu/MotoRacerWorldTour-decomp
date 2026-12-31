#ifndef LANGIMG_LOADING_H
#define LANGIMG_LOADING_H

// The game's start-up and its loading screens (chunk_72): the systems set
// up, a picture shown full screen while loading, and the spinner the CD
// audio draws while it waits.

#include "common.h"
#include "langimg/vrm.h" // first: Vrm::s_table declared before Loading's

// ShowPicture's decoding buffer
#define LOADING_PICTURE_WORK_SIZE 0x7000

#define LOADING_SPINNER_X 460 // the spinner's centre on the screen
#define LOADING_SPINNER_Y 425
#define LOADING_SPINNER_RADIUS 16   // its triangles' length, less s_spinnerSize
#define LOADING_SPINNER_SWING 5     // s_spinnerSize's largest
#define LOADING_SPINNER_SEGMENTS 32 // its triangles, around the turn

// The loading screens: the spinner the CD audio draws while it waits, a
// picture shown full screen
class Loading {
public:
  static int s_spinnerSize;       // 0 to LOADING_SPINNER_SWING, back and forth
  static int s_spinnerStep;       // +1 or -1
  static char s_defaultPicture[]; // shown when a picture can't be loaded
  // 1 at the start, 2 once a scene's key is pressed (Scene::Press, through
  // SetStartPhase); nothing reads it
  static int s_startPhase;

  // LOADING_SPINNER_SEGMENTS triangles out from (LOADING_SPINNER_X,
  // LOADING_SPINNER_Y), their length swinging with s_spinnerSize
  static void DrawSpinner(void);
  // A picture (name, else s_defaultPicture) shown full screen
  static void ShowPicture(int unused, const char *name);
  // s_startPhase set (chunk_72e; the scene's Scene::Press sets 2)
  static void SetStartPhase(int phase);

  // chunk_72's .sbss: 0x108 bytes nothing reads, then Vrm::s_table (GCC 2.91
  // writes uninitialized static members in the reverse of their declarations:
  // this header includes vrm.h first, so this one comes before s_table)
  static int s_unreadWords[66];
};

// The game's start-up and frame hooks, main's and the module runner's
class Game {
public:
  // The game started: its state reset (gGameState), the GTE, the CD and its
  // audio (the spinner drawn while it waits), the display, MR3.DAT
  static int Init(void);
  // The menus' data loaded and the settings applied (cardpages.cpp)
  static int Setup(void);
  // Empty: main calls it after Init and Setup, before its loop
  static void StartHook(void);
  // Empty (vecmath.cpp): Init calls it first
  static void InitHook(void);
  // Empty (sdf.cpp); ModuleRunner::Frame calls it with 0 at the frame's end
  static void FrameEndHook(int unused);

  static s8 s_initDone; // set to 1 by Init; nothing reads it (cardpages.cpp)
};

#endif
