#ifndef LANGIMG_LOADING_H
#define LANGIMG_LOADING_H

// The game's start-up and its loading screens (chunk_72): the systems set
// up, a picture shown full screen while loading, and the spinner the CD
// audio draws while it waits.

#include "common.h"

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
};

// chunk_72's .sbss: 0x108 bytes nothing reads, then gVrmTable. Declared here in
// that order: the C++ front end writes a global without an initializer in the
// order its name is first declared (docs/data_map.md, "Findings").
extern int gUnreadLoadingWords[66];
// The VRAM bank's chunks the game uses, by index (docs/formats/vrm.md): each
// one's descriptor in the bank (vrm.h's gVrmData: a texture's BLKS words, a
// font's FNTS header, a palette's DPAL), found by the hashes of the level's
// list, gVrmTableHashes (SDF root 14), or 0 where the bank has none.
// VrmTableFill fills the first 163 of 292; the fonts are 16-20. Its users read
// an entry as the type it is, so it's declared untyped.
extern void *gVrmTable[];
extern int *gVrmTableHashes; // the hashes of gVrmTable's chunks (163)

// The game started: its state reset (gGameState), the GTE, the CD and its audio
// (the spinner drawn while it waits), the display, MR3.DAT
int GameInit(void);
// Empty: main calls it after GameInit and GameSetup, before its loop
void GameStartHook(void);
// The VRAM bank's chunks found by their ids (chunk_72's gVrmTableHashes) into
// gVrmTable, 0 for those not in the bank
void VrmTableFill(void);

#endif
