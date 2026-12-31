#include "common.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/menupages.h"
#include "langimg/module.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "langimg/screen.h"
#include "langimg/sfx.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/units.h"
#include <string.h>
/* The scene's script bindings and CModule, the modules' base (module.h): one
 * file of the original, ending with CModule's vtable. The game menu's module
 * that followed it is chunk_24's (docs/data_map.md;
 * docs/matching/issue-24-langimg-chunk23.md). */

/* Its pages' object lists: their trees' tops found, their textures resolved. */
void Scene::ResolveObjects() {
  int i;

  for (i = 0; i < m_pageCount; i++) {
    m_pages[i].m_objects->FindTops();
    ((CobjetList *)m_pages[i].m_objects)->ResolveTextures();
  }
}

// The handler named so, or 0
inline ScriptFn *ScriptVars::FindFn(const char *name) {
  ScriptFn *found = 0;

  if (m_fns) {
    int i;

    for (i = 0; i < m_fnCount; i++) {
      int nameLength = strlen(m_fns[i].m_name);

      if (nameLength && !strnicmp(name, m_fns[i].m_name, nameLength)) {
        found = &m_fns[i];
        break;
      }
    }
  }
  return found;
}

/* Eight of the script's handlers, found by name, given their functions and
 * the scene; then Scene::ResolveObjects, Scene::BindPages, chunk_22's
 * Scene::KeysInit and Scene::SetLayer with two of the view's values. */
void Scene::BindScript() {
  ScriptFn *handler;

  handler = m_vars.FindFn("PageDLInt");
  handler->m_fn = ScriptPageDLInt;
  handler->m_ctx = this;
  handler = m_vars.FindFn("if");
  handler->m_fn = ScriptIf;
  handler->m_ctx = this;
  handler = m_vars.FindFn("ChangePage");
  handler->m_fn = ScriptChangePage;
  handler->m_ctx = this;
  handler = m_vars.FindFn("CondChangePage");
  handler->m_fn = ScriptCondChangePage;
  handler->m_ctx = this;
  handler = m_vars.FindFn("GoBackPage");
  handler->m_fn = ScriptGoBackPage;
  handler->m_ctx = this;
  handler = m_vars.FindFn(gEndMenuName);
  handler->m_fn = ScriptEndMenu;
  handler->m_ctx = this;
  handler = m_vars.FindFn("PlaySnd");
  handler->m_fn = ScriptPlaySnd;
  handler->m_ctx = this;
  handler = m_vars.FindFn("CondPlaySnd");
  handler->m_fn = ScriptCondPlaySnd;
  handler->m_ctx = this;
  ResolveObjects();
  BindPages();
  KeysInit();
  SetLayer(m_page->m_layer, m_page->m_layerSet);
}

/* A widget's sound from the first table, or the event's from the second when
 * the widget's is SCENE_SOUND_OF_EVENT, played unless SCENE_SOUND_NONE. */
void Scene::PlaySound(int event, int sound) {
  int *sounds = m_sounds;
  int *eventSounds;
  int id;

  if (!sounds || !(eventSounds = m_eventSounds)) {
    return;
  }
  if (sound == SCENE_SOUND_OF_EVENT) {
    id = eventSounds[event];
    if (id != SCENE_SOUND_NONE) {
      Sfx::Play(id, VOLUME(100));
    }
  } else if (sound) {
    id = sounds[sound];
    if (id != SCENE_SOUND_NONE) {
      Sfx::Play(id, VOLUME(100));
    }
  }
}

/* The constructor (GCC stores the vtable pointer first). */
CModule::CModule() {
  m_frames = m_kind = m_flags = 0;
  m_life = MODULE_LIFE_FOREVER;
  m_display = MODULE_NO_DISPLAY;
  m_padHandlers = 0;
  m_padEvents = 0;
  m_f.m_firstFrame = 1;
  SetName("CModule");
}

// GCC writes the delete flag's test
CModule::~CModule() {}

int CModule::Create(int *args) {
  m_start = gMr3ModuleRunner.m_time;
  m_f.m_firstFrame = 1;
  return 1;
}

int CModule::Start(int *args) { return 1; }

void CModule::Destroy() {}

/* Put on the display, if on none and it exists (gDisplayTable has one slot):
 * DisplayOn. */
int CModule::SetDisplay(int display) {
  int shown = 0;

  if (m_display == MODULE_NO_DISPLAY && display >= 0 && display < 1 &&
      gDisplayTable.m_items[display]) {
    m_display = display;
    shown = DisplayOn();
  }
  return shown;
}

/* Taken off its display: DisplayOff. */
int CModule::ClearDisplay() {
  DisplayOff();
  m_display = MODULE_NO_DISPLAY;
  return 1;
}

int CModule::DisplayOff() {
  m_display = MODULE_NO_DISPLAY;
  return 1;
}

void CModule::SetName(const char *name) {
  strncpy(m_name, name, MODULE_NAME_LENGTH - 1);
  m_name[MODULE_NAME_LENGTH - 1] = 0;
}

void CModule::SetActive(int on) { m_f.m_active = on; }

/* Asks for the input (when on): chunk_26 hands it to the latest asker once
 * no button is held (module.h, CModuleFlags). */
void CModule::TakeInput(int on) {
  if (on) {
    m_f.m_inputAsked = 1;
    m_f.m_inputOn = on;
    m_id = gMr3ModuleRunner.m_nextId++;
  }
}

void CModule::SetVisible(int on) { m_f.m_visible = on; }

int CModule::Detach() { return 1; }

int CModule::Attach(int newLayout) { return 1; }

int CModule::DisplayOn() { return 1; }

void CModule::Pass() {}

void CModule::Skip() {}

void CModule::Ignore() {}

int CModule::Busy() { return 0; }

int CModule::IsGameMenu() { return 0; }

int CModule::Enabled() { return 1; }

int CModule::Valid() { return 1; }

int CModule::Accepted() { return 1; }

int CModule::Allowed() { return 1; }

int CModule::Ready() { return 1; }

void CModule::Stop() {}

int CModule::Frame() {
  m_frames++;
  return 1;
}

int CModule::Draw() { return 1; }

/* GCC writes CModule's vtable at the end of the file's data: the original
   file ends here. From CModuleGameMenu::OptionKey on, the game menu's functions
   are another file's: chunk_24. */
