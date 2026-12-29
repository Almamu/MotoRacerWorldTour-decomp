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
  ScriptFn *r = 0;

  if (m_fns) {
    int i;

    for (i = 0; i < m_fnCount; i++) {
      int n = strlen(m_fns[i].m_name);

      if (n && !strnicmp(name, m_fns[i].m_name, n)) {
        r = &m_fns[i];
        break;
      }
    }
  }
  return r;
}

/* Eight of the script's handlers, found by name, given their functions and
 * the scene; then Scene::ResolveObjects, Scene::BindPages, chunk_22's
 * Scene::KeysInit and Scene::SetLayer with two of the view's values. */
void Scene::BindScript() {
  ScriptFn *h;

  h = m_vars.FindFn("PageDLInt");
  h->m_fn = ScriptPageDLInt;
  h->m_ctx = this;
  h = m_vars.FindFn("if");
  h->m_fn = ScriptIf;
  h->m_ctx = this;
  h = m_vars.FindFn("ChangePage");
  h->m_fn = ScriptChangePage;
  h->m_ctx = this;
  h = m_vars.FindFn("CondChangePage");
  h->m_fn = ScriptCondChangePage;
  h->m_ctx = this;
  h = m_vars.FindFn("GoBackPage");
  h->m_fn = ScriptGoBackPage;
  h->m_ctx = this;
  h = m_vars.FindFn(gEndMenuName);
  h->m_fn = ScriptEndMenu;
  h->m_ctx = this;
  h = m_vars.FindFn("PlaySnd");
  h->m_fn = ScriptPlaySnd;
  h->m_ctx = this;
  h = m_vars.FindFn("CondPlaySnd");
  h->m_fn = ScriptCondPlaySnd;
  h->m_ctx = this;
  ResolveObjects();
  BindPages();
  KeysInit();
  SetLayer(m_page->m_layer, m_page->m_layerSet);
}

/* A sound from the first table by j, or from the second by i when j is -1,
 * played unless -1. */
void Scene::PlaySound(int i, int j) {
  int *a = m_sounds;
  int *b;
  int s;

  if (!a || !(b = m_eventSounds)) {
    return;
  }
  int none = -1;
  if (j == none) {
    s = b[i];
  } else if (j) {
    s = a[j];
  } else {
    return;
  }
  // A workaround: the do { } while (0) counts as a loop for the register
  // priorities, and puts -1 in $v1 and the first table in $a3 as in the
  // original (the permuter's find).
  do {
    if (s != none) {
      SfxPlay(s, 0x7F);
    }
  } while (0);
}

/* The constructor (GCC stores the vtable pointer first). */
CModule::CModule() {
  m_frames = m_kind = *(int *)this = 0;
  m_life = -1;
  m_display = -1;
  m_padHandlers = 0;
  m_padEvents = 0;
  m_f.m_b7 = 1;
  SetName("CModule");
}

// GCC writes the delete flag's test
CModule::~CModule() {}

int CModule::Create(int *args) {
  m_start = gModuleTime;
  m_f.m_b7 = 1;
  return 1;
}

int CModule::Start(int *args) { return 1; }

void CModule::Destroy() {}

/* Put on display s, if on none and it exists: DisplayOn. */
int CModule::SetDisplay(int s) {
  int r = 0;

  if (m_display == -1 && s >= 0 && s < 1 && gDisplayTable.m_items[s]) {
    m_display = s;
    r = DisplayOn();
  }
  return r;
}

/* Taken off its display: DisplayOff. */
int CModule::ClearDisplay() {
  DisplayOff();
  m_display = -1;
  return 1;
}

int CModule::DisplayOff() {
  m_display = -1;
  return 1;
}

void CModule::SetName(const char *name) {
  strncpy(m_name, name, 0x3F);
  m_name[0x3F] = 0;
}

void CModule::SetActive(int on) { m_f.m_active = on; }

/* Asks for the input (when on): chunk_26 hands it to the latest asker once
 * no button is held (module.h, CModuleFlags). */
void CModule::TakeInput(int on) {
  if (on) {
    m_f.m_inputAsked = 1;
    m_f.m_inputOn = on;
    m_id = gModuleNextId++;
  }
}

void CModule::SetVisible(int on) { m_f.m_visible = on; }

int CModule::Detach() { return 1; }

int CModule::Attach(int f) { return 1; }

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
   file ends here. From GameMenuOptionKey on, the game menu's functions are
   another file's: chunk_24. */
