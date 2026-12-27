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
extern int D_800C9F34;         // set by func_800A22F8; nothing reads it

// chunk_72's .sbss: 0x108 bytes nothing reads, then gVrmTable. Declared here in
// that order: the C++ front end writes a global without an initializer in the
// order its name is first declared (docs/data_map.md, "Findings").
extern int D_800CBF28[66];
// The VRAM bank's chunks the game uses, by index (docs/formats/vrm.md): each
// one's descriptor in the bank (vrm.h's gVrmData: a texture's BLKS words, a
// font's FNTS header, a palette's DPAL), found by the hashes of the level's
// list, gVrmTableHashes (SDF root 14), or 0 where the bank has none.
// func_800A1B54 fills the first 163 of 292; the fonts are 16-20. Its users read
// an entry as the type it is, so it's declared untyped. Some read one entry as
// an array of its own, by a second name (chunk_72's D_800CC078, ...): its
// address built where it's read.
extern void *gVrmTable[292];
extern int *gVrmTableHashes; // the hashes of gVrmTable's chunks (163)

// The game started: its state reset (gGameState), the GTE, the CD and its audio
// (the spinner drawn while it waits), the display, MR3.DAT
int GameInit(void);
// The CD and its audio started (CdInit, then the CD audio's); -1 when a step fails
int CdStart(int a);
// 32 lines out from (460, 425), their length swinging with gSpinnerSize
void LoadingSpinnerDraw(void);
// A picture (name, else gDefaultPicture) shown full screen
void ShowPicture(int x, char *name);
// Empty (the main loop calls it)
void func_800A1B4C(void);
// The VRAM bank's chunks found by their ids (chunk_72's gVrmTableHashes) into gVrmTable, 0
// for those not in the bank
void func_800A1B54(void);
// D_800C9F34 set (chunk_72e; the scene's ScenePress sets 2)
void func_800A22F8(int a);

#ifdef __cplusplus
}
#endif

#endif
