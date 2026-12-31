#include "common.h"
#include "langimg/cobjet.h"
#include "langimg/display.h"
#include "langimg/module.h"
#include <stdarg.h>

/* CModuleKeep (chunk_24's end, docs/source_files.md): the modules' class that
 * keeps its own copies of five globals. A file of its own: its data, the game
 * menu's pad handlers then its vtable, is between the game menu's vtable and
 * the module runner's, and GCC writes a file's vtables together at its end, so
 * the game menu's file ends before it. Its destructor, which it doesn't
 * declare, is GCC's: written after its other functions, it ends the file's
 * code. */

// The game menu's pad handlers (CModuleGameMenu::CModuleGameMenu's
// m_padHandlers): zero, set by the scene
int gGameMenuPadHandlers[76] = {0};

// The five globals set from the object's copies (file-local functions: an
// inline method would be written out of line here, where the vtable is)
static inline void RestoreKeptGlobals(CModuleKeep *k) {
  gCobjetAnims = k->m_anims;
  gFarScaledObjects = k->m_objects;
  gModels = k->m_models;
  gLevelRoot3 = k->m_levelRoot3;
  gLevelRoot4 = k->m_levelRoot4;
}

// The five globals cleared
static inline void ClearKeptGlobals(void) {
  gCobjetAnims = 0;
  gFarScaledObjects = 0;
  gModels = 0;
  gLevelRoot3 = 0;
  gLevelRoot4 = 0;
}

CModuleKeep::CModuleKeep() {
  m_anims = 0;
  m_objects = 0;
  m_models = 0;
  m_levelRoot3 = 0;
  m_levelRoot4 = 0;
}

int CModuleKeep::Start(int *args) {
  ClearKeptGlobals();
  CobjetAngles::Clear();
  return CModule::Start(args);
}

int CModuleKeep::Create(int *args) {
  ClearKeptGlobals();
  return CModule::Create(args);
}

int CModuleKeep::Draw() {
  RestoreKeptGlobals(this);
  return 1;
}

int CModuleKeep::Frame() {
  RestoreKeptGlobals(this);
  if ((m_flagsByte >> CMODULE_FIRST_FRAME_SHIFT) && m_objects) {
    m_objects->FindTops();
  }
  m_frames++;
  return 1;
}

void CModuleKeep::Stop() { RestoreKeptGlobals(this); }

void CModuleKeep::Destroy() {
  RestoreKeptGlobals(this);
  CModule::Destroy();
}

int CModuleKeep::Detach() { return 1; }

int CModuleKeep::SetLayoutV(int force, int mode, va_list ap) {
  return (gDisplayTable.GetDisplay(m_display))->SetLayout(force, mode, ap);
}

int CModuleKeep::SetLayout(int force, int mode, ...) {
  va_list ap;

  va_start(ap, mode);
  return SetLayoutV(force, mode, ap);
}
