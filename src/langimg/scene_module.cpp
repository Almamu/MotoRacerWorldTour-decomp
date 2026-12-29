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

#define VCALL(o, i)                                                            \
  ((o)->m_vtable[i].m_func((char *)(o) + (o)->m_vtable[i].m_delta))

/* Its pages' object lists: their trees' tops found, their textures resolved. */
void Scene::ResolveObjects() {
  int i;

  for (i = 0; i < m_pageCount; i++) {
    m_pages[i].m_objects->FindTops();
    ((CobjetList *)m_pages[i].m_objects)->ResolveTextures();
  }
}

// The handler named so, or 0
static inline ScriptFn *Find23(ScriptVars *t, const char *name) {
  ScriptFn *r = 0;

  if (t->m_fns) {
    int i;

    for (i = 0; i < t->m_fnCount; i++) {
      int n = strlen(t->m_fns[i].m_name);

      if (n && !strnicmp(name, t->m_fns[i].m_name, n)) {
        r = &t->m_fns[i];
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

  h = Find23(&m_vars, "PageDLInt");
  h->m_fn = (int (*)(void *, int *, int))ScriptPageDLInt;
  h->m_ctx = this;
  h = Find23(&m_vars, "if");
  h->m_fn = (int (*)(void *, int *, int))ScriptIf;
  h->m_ctx = this;
  h = Find23(&m_vars, "ChangePage");
  h->m_fn = (int (*)(void *, int *, int))ScriptChangePage;
  h->m_ctx = this;
  h = Find23(&m_vars, "CondChangePage");
  h->m_fn = (int (*)(void *, int *, int))ScriptCondChangePage;
  h->m_ctx = this;
  h = Find23(&m_vars, "GoBackPage");
  h->m_fn = (int (*)(void *, int *, int))ScriptGoBackPage;
  h->m_ctx = this;
  h = Find23(&m_vars, gEndMenuName);
  h->m_fn = (int (*)(void *, int *, int))ScriptEndMenu;
  h->m_ctx = this;
  h = Find23(&m_vars, "PlaySnd");
  h->m_fn = (int (*)(void *, int *, int))ScriptPlaySnd;
  h->m_ctx = this;
  h = Find23(&m_vars, "CondPlaySnd");
  h->m_fn = (int (*)(void *, int *, int))ScriptCondPlaySnd;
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

/* The constructor (its vtable gCModuleVtable). */
CModule::CModule() {
  m_vtable = gCModuleVtable;
  m_frames = m_kind = *(int *)this = 0;
  m_life = -1;
  m_display = -1;
  m_padHandlers = 0;
  m_padEvents = 0;
  m_f.m_b7 = 1;
  SetName("CModule");
}

// GCC writes the delete flag's test
CModule::~CModule() { m_vtable = gCModuleVtable; }

int CModule::Create() {
  m_start = gModuleTime;
  m_f.m_b7 = 1;
  return 1;
}

int CModule::Start(int a) { return 1; }

void CModule::Destroy() {}

/* Starts state s, if idle and it exists: the virtual call 18. */
int CModule::SetDisplay(int s) {
  int r = 0;

  if (m_display == -1 && s >= 0 && s < 1 && gDisplayTable.m_items[s]) {
    m_display = s;
    r = VCALL(this, 18);
  }
  return r;
}

/* Stops the state: the virtual call 19. */
int CModule::ClearDisplay() {
  VCALL(this, 19);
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

int CModule::Attach() { return 1; }

int CModule::DisplayOn() { return 1; }

void CModule::Entry17() {}

void CModule::Entry16() {}

void CModule::Entry15() {}

int CModule::Entry14() { return 0; }

int CModule::Entry13() { return 0; }

int CModule::Entry12() { return 1; }

int CModule::Entry11() { return 1; }

int CModule::Entry10() { return 1; }

int CModule::Entry9() { return 1; }

int CModule::Entry8() { return 1; }

void CModule::Stop() {}

int CModule::Frame() {
  m_frames++;
  return 1;
}

int CModule::Draw() { return 1; }

/* CModule's vtable, at the end of its file's data: the original file ends
   here (GCC 2 writes a file's vtables after its other data). From
   GameMenuOptionKey on, the game menu's functions are another file's: chunk_24.
 */

// The entries: the methods' addresses (GCC converts a constant
// pointer-to-member to the function's address); the destructor by its symbol,
// as C++ can't take a destructor's address
void CModuleDeleteVt() asm("_._7CModule");
// clang-format off
#define VT23(fn) {0, 0, (int (*)(void *))fn}
VtEntry gCModuleVtable[25] = {
    {0, 0, 0},
    VT23(CModuleDeleteVt),
    VT23(&CModule::Create),
    VT23(&CModule::Start),
    VT23(&CModule::Draw),
    VT23(&CModule::Frame),
    VT23(&CModule::Stop),
    VT23(&CModule::Destroy),
    VT23(&CModule::Entry8),
    VT23(&CModule::Entry9),
    VT23(&CModule::Entry10),
    VT23(&CModule::Entry11),
    VT23(&CModule::Entry12),
    VT23(&CModule::Entry13),
    VT23(&CModule::Entry14),
    VT23(&CModule::Entry15),
    VT23(&CModule::Entry16),
    VT23(&CModule::Entry17),
    VT23(&CModule::DisplayOn),
    VT23(&CModule::DisplayOff),
    VT23(&CModule::Attach),
    VT23(&CModule::Detach),
    VT23(&CModule::SetActive),
    VT23(&CModule::SetVisible),
    VT23(&CModule::TakeInput),
};
#undef VT23
// clang-format on
