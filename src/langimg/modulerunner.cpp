#include "common.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/loading.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/vrm.h"
#include "match.h"
#include <memory.h>
#include <stdarg.h>

/* The module runner's file (docs/source_files.md): what runs the modules
 * (module.h), from ModuleRunner::ModuleRunner (the old chunk_24's tail) to
 * the file's static initializer and finalizer (GCC's): the list of modules,
 * their messages and each frame (ModuleRunner::Frame); written as plain
 * functions on structs (docs/matching/issue-27-langimg-chunk26.md). */

// An int that starts at 0: ModuleRunner::SetSlots' new[] of them (a vector new
// with a constructor, so the count is kept before them)
struct ZeroInt {
  int m_value; // only written, never read

  ZeroInt() { m_value = 0; }
};

/* The constructor: the eight messages' and the slots' (GCC's), then its
 * fields. */
ModuleRunner::ModuleRunner() {
  m_frameTime = -1;
  m_lastTime = -1;
  m_time = -1;
  m_startTime = -1;
  m_nextId = 0;
  m_list = 0;
  m_frames = 0;
}

/* The destructor: every kind's modules removed, then the slots'. */
ModuleRunner::~ModuleRunner() { RemoveKind(CModule::KIND_ANY); }

/* The timer ticked, and the frame's time and the first kept. */
void ModuleRunner::Tick(int a) {
  int t;

  if (a) {
    gTimer.Start();
  } else {
    gTimer.Update();
  }
  t = m_time;
  m_lastTime = t;
  m_time = gTimer.m_now.m_t;
  if (t == -1) {
    m_lastTime = m_time;
  }
  m_frameTime = m_time - m_lastTime;
  if (m_startTime == -1) {
    m_startTime = m_time;
  }
}

ModuleMsg::ModuleMsg() {
  m_moduleFlags = 0;
  m_free = 1;
}

/* The first free item of eight, set up: its values by what it does follow. */
ModuleMsg *ModuleRunner::Post(int a, int b, int what, ...) {
  ModuleMsg *p = m_msgs;
  ModuleMsg *t = 0;
  va_list ap;
  int i = 0;
  int x;

  while (!t) {
    if (i >= ModuleRunner::MSG_COUNT) {
      break;
    }
    if (p->m_free == 1) {
      t = p;
    }
    p++;
    i++;
  }
  va_start(ap, what);
  if (t) {
    t->m_free = 0;
    t->m_what = what;
    t->m_delay = b;
    t->m_pass = a;
    t->m_postTime = gTimer.m_now.m_t;
    switch (what) {
    case ModuleMsg::WHAT_NONE:
      break;
    case ModuleMsg::WHAT_DELETE:
      t->m_module = va_arg(ap, CModule *);
      break;
    case ModuleMsg::WHAT_CREATE:
      t->m_kind = va_arg(ap, int);
      t->m_subKind = va_arg(ap, int);
      t->m_arg = va_arg(ap, int *);
      t->m_moduleFlags = va_arg(ap, int);
      break;
    case ModuleMsg::WHAT_SET_DISPLAY:
    case ModuleMsg::WHAT_SET_SUB:
    case ModuleMsg::WHAT_SET_LIFE:
      t->m_module = va_arg(ap, CModule *);
      t->m_value = va_arg(ap, int);
      break;
    case ModuleMsg::WHAT_SET_SLOTS:
      t->m_slotsOwner = va_arg(ap, ModuleSlotsOwner *);
      t->m_slotCount = 0;
      if (t->m_slotsOwner) {
        int *q = t->m_slotKinds;

      more:
        x = va_arg(ap, int);
        if (x) {
          // the byte offset added to the array's address (matching: q[n]
          // gives the addu its operands the other way round)
          *(int *)((char *)q + (t->m_slotCount++ << 2)) = x;
          goto more;
        }
      }
      break;
    }
  }
  return t;
}

// The word after its jump table, the end of this file's .rodata

/* The messages run, pass by pass, until none is left in a pass; then the
 * values' lists told. */
int ModuleRunner::RunMessages() {
  int made = 0;
  int gone = 0;
  int pass = 0;
  int i = 0;

  do {
    int all;

    do {
      for (i = 0; i < MSG_COUNT; i++) {
        ModuleMsg *m = &((ModuleMsg *)this)[i];

        if (m->m_free || m->m_pass != pass) {
          continue;
        }
        if (m->m_delay != -1 && m->m_postTime + m->m_delay < gTimer.m_now.m_t) {
          continue;
        }
        switch (m->m_what) {
        case ModuleMsg::WHAT_NONE:
          break;
        case ModuleMsg::WHAT_SET_SLOTS:
          SetSlotsV(m->m_slotsOwner, m->m_slotCount, m->m_slotKinds);
          break;
        case ModuleMsg::WHAT_DELETE: {
          int k = -1;

          if (m_slots.m_owner) {
            ModuleSlots *a = &m_slots;
            CModule *x = m->m_module;
            int j;

            for (j = 0; j < a->m_count; j++) {
              if (x == ((CModule **)a->m_modules)[j]) {
                k = j;
                break;
              }
            }
            if (k != -1) {
              x->Stop();
              m->m_what = ModuleMsg::WHAT_SLOT_GONE;
              m->m_module = 0;
            }
          }
          if (m->m_module) {
            m->m_module->ClearDisplay();
            m->m_module->Stop();
            Remove(m->m_module);
          }
          break;
        }
        case ModuleMsg::WHAT_CREATE: {
          CModule *x;
          int k;

          switch (m->m_kind) {
          case CModule::KIND_MR3:
            x = new CModuleMr3;
            break;
          case CModule::KIND_MENU:
            x = new CModuleMenu;
            break;
          case CModule::KIND_GAME_MENU:
            x = new CModuleGameMenu;
            break;
          }
          k = -1;
          if (m_slots.m_owner) {
            ModuleSlots *a = &m_slots;
            int c = m->m_kind;
            int j;

            for (j = 0; j < a->m_count; j++) {
              if (c == a->m_kinds[j]) {
                k = j;
                break;
              }
            }
            if (k >= 0) {
              if (x->Create(m->m_arg)) {
                m_slots.m_modules[k] = x;
                x = 0;
                m_slots.m_args[k] = m->m_arg;
                m_slots.m_passes[k] = m->m_pass;
                m_slots.m_flags[k] = m->m_moduleFlags;
                m->m_what = ModuleMsg::WHAT_SLOT_MADE;
              } else {
                m_slots.m_count--;
                if (!x) {
                  break;
                }
                delete x;
                x = 0;
              }
            }
          }
          if (x) {
            if (x->Create(m->m_arg)) {
              if (gMr3ModuleRunner.Add(x, m->m_subKind, -1, m->m_arg)) {
                if (x->SetDisplay(*m->m_arg)) {
                  x->m_flags = m->m_moduleFlags | 0x80;
                } else {
                  Remove(x);
                  x = 0;
                }
              } else {
                delete x;
                x = 0;
              }
            } else {
              x->Destroy();
            }
          }
          break;
        }
        case ModuleMsg::WHAT_SLOT_MADE:
          made++;
          m->m_what = ModuleMsg::WHAT_NONE;
          break;
        case ModuleMsg::WHAT_SLOT_GONE:
          gone++;
          m->m_what = ModuleMsg::WHAT_NONE;
          break;
        case ModuleMsg::WHAT_SET_DISPLAY:
          m->m_module->SetDisplay(m->m_value);
          break;
        case ModuleMsg::WHAT_SET_SUB:
          m->m_module->m_sub = m->m_value;
          break;
        case ModuleMsg::WHAT_SET_LIFE:
          m->m_module->m_life = m->m_value;
          break;
        }
        if (m->m_what != ModuleMsg::WHAT_SLOT_MADE &&
            m->m_what != ModuleMsg::WHAT_SLOT_GONE) {
          m->m_free = 1;
        }
      }
      {
        ModuleSlotsOwner *l = m_slots.m_owner;
        int ok = 1;

        if (l) {
          if (made == m_slots.m_count) {
            if (l->Load()) {
              int n = 0; // the slots' modules added

              pass = 0;
              for (; pass < PASS_COUNT; pass++) {
                for (i = 0; i < m_slots.m_count; i++) {
                  if (m_slots.m_passes[i] == pass) {
                    CModule *x = m_slots.m_modules[i];

                    if (ok && gMr3ModuleRunner.Add(x, m_slots.m_passes[i], -1,
                                                   m_slots.m_args[i])) {
                      n++;
                      if (x->SetDisplay(*m_slots.m_args[i])) {
                        x->m_flags = m_slots.m_flags[i] | 0x80;
                      } else {
                        Remove(x);
                      }
                    } else if (x) {
                      delete x;
                    }
                  }
                }
              }
              if (n == m_slots.m_count) {
                m_slots.m_owner->Start();
              }
              made = 0;
            }
          } else if (gone == m_slots.m_count) {
            if (l->Stop()) {
              for (i = 0; i < m_slots.m_count; i++) {
                ((CModule *)m_slots.m_modules[i])->ClearDisplay();
                ((CModule *)m_slots.m_modules[i])->Stop();
                Remove((CModule *)m_slots.m_modules[i]);
              }
              gone = 0;
              m_slots.m_owner->End();
              SetSlots(0);
            }
          }
        }
      }
      for (all = 1, i = 0; all; i++) {
        ModuleMsg *m;

        if (i >= MSG_COUNT) {
          break;
        }
        m = &((ModuleMsg *)this)[i];
        all &= m->m_free || m->m_pass != pass;
      }
      i = 0;
    } while (!all);
    pass++;
  } while (pass < PASS_COUNT);
  return 1;
}

extern u8 gModuleUnread; // cleared every frame, read nowhere

/* A frame of the named objects: those of the list whose time is up taken out;
 * for every object (m_list) its value at 0x64 from InputPoll while bit 2
 * is set; bit 3 moved to the highest-numbered (0x5C) with bit 4; each other
 * object with bit 3 tested against each one (InputNoneHeld), bit 2 then copied
 * from bit 5 and every bit 4 cleared, the object's bit 2 handled
 * (InputReleaseAll) and cleared; the virtual call at 5 of those with bit 0 (bit
 * 7 cleared); then the display (gDisplayTable's holder 0's) given the objects
 * from the list's last. The flags' tests are signed 1-bit fields compared with
 * 0 (sll, bgez); written as truth values, GCC tests them with andi. */
int ModuleRunner::Frame() {
  int i;
  ModuleNode *n;
  ModuleNode *all;
  CModule *x;
  CModule *best;
  int more;

  gModuleAdding = 0;
  gModuleUnread = 0;
  for (i = 0; i < 1; i++) {
    if (gDisplayTable.m_items[i]) {
      gDisplayTable.m_items[i]->m_used = 0;
    }
  }
  RunMessages();
  Tick(0);
  CanimBase::UpdateClocks();
  if (m_list) {
    // A node variable of its own: through n, used by the later loops too, the
    // node and the -1 took each other's saved registers.
    ModuleNode *l = m_list;

    do {
      x = l->m_obj;
      if (x->m_life != -1 && m_time - x->m_start >= x->m_life) {
        x->ClearDisplay();
        Remove(x);
      }
    } while ((l = l->m_next));
  }
  all = gMr3ModuleRunner.m_list;
  if (all) {
    n = all;
    do {
      x = n ? n->m_obj : 0;
      if (x) {
        gModuleAdding = x;
        if (x->m_f.m_input < 0 && x->m_padHandlers) {
          x->m_padEvents = InputPoll(x->m_padHandlers, x);
        } else {
          x->m_padEvents = 0;
        }
        gModuleAdding = 0;
      }
    } while ((n = n->m_next));
    best = 0;
    n = all;
    do {
      x = n ? n->m_obj : 0;
      if (x) {
        if (x->m_f.m_inputAsked < 0 && (!best || best->m_id < x->m_id)) {
          best = x;
        }
        x->m_f.m_inputLatest = 0;
      }
    } while ((n = n->m_next));
    if (best) {
      best->m_f.m_inputLatest = 1;
    }
    more = 1; // never cleared, but tested at the end of each pass as the
              // original does
    n = all;
    do {
      x = n ? n->m_obj : 0;
      if (x) {
        ModuleNode *m;

        gModuleAdding = x;
        m = all;
        do {
          CModule *y = m ? m->m_obj : 0;

          if (y != x && y->m_f.m_inputLatest < 0) {
            if (InputNoneHeld()) {
              ModuleNode *k;

              y->m_f.m_input = y->m_f.m_inputOn;
              k = all;
              do {
                (k ? k->m_obj : 0)->m_f.m_inputAsked = 0;
              } while ((k = k->m_next));
              gMr3ModuleRunner.m_nextId = 0;
            }
            if (x->m_f.m_input < 0) {
              InputReleaseAll(x->m_padHandlers, x);
              x->m_f.m_input = 0;
            }
          }
        } while ((m = m->m_next));
        gModuleAdding = 0;
      }
      if (!more) {
        break;
      }
    } while ((n = n->m_next));
    n = all;
    do {
      x = n ? n->m_obj : 0;
      if (x) {
        int b;

        gModuleAdding = x;
        b = x->m_f.m_active; // read into a local: andi, negu, beqz
        if (b) {
          x->Frame();
          x->m_f.m_firstFrame = 0;
        }
        gModuleAdding = 0;
      }
    } while ((n = n->m_next));
  }
  i = 0;
  Sfx::Update();
  {
    ModuleNode *last = Last();
    DisplayHolder *sc = gDisplayTable.m_items[i];

    if (sc) {
      Display *v = sc->m_display;

      gDisplay = v;
      if (v && v->m_ready) {
        ModuleNode *k = last;
        int r = 0;

        v->BeginFrame();
        for (; k; k = k->m_prev) {
          x = k->m_obj;
          gModuleAdding = x;
          if (x->m_display == i && !v->m_lost && x->m_f.m_visible < 0) {
            r = x->Draw();
          }
        }
        v->EndFrame();
        if (r) {
          v->Render();
        }
        v->m_unused20 = 0;
        v->Flip();
      }
      Game::FrameEndHook(0);
    }
  }
  m_frames++;
  return 1;
}

/* An object added to the list, before the first of its sub-kind or
 * higher. */
int ModuleRunner::Add(CModule *x, int sub, int s, int *args) {
  int r;

  gModuleAdding = x;
  r = Start(x, s, args);
  if (r) {
    int found = 0;
    int head;
    ModuleNode *n;
    ModuleNode *m;
    ModuleNode *first;
    ModuleNode *prev;

    if (sub == CModule::SUB_ANY) {
      sub = CModule::SUB_LAST;
    }
    x->m_sub = sub;
    n = m_list;
    head = 0;
    first = n;
    if (n) {
      while (!found && n) {
        if (n->m_obj->m_sub >= sub) {
          found = 1;
          if (n == first) {
            head = 1;
          }
        } else {
          prev = n;
          n = n->m_next;
        }
      }
      if (found) {
        m = (ModuleNode *)__builtin_new(sizeof(ModuleNode));
        if (m) {
          ModuleNode *p;

          m->m_obj = x;
          p = n->m_prev;
          m->m_next = n;
          m->m_prev = p;
          if (p) {
            p->m_next = m;
          }
          n->m_prev = m;
          if (head) {
            m_list = m;
          }
        }
      } else {
        m = (ModuleNode *)__builtin_new(sizeof(ModuleNode));
        if (m) {
          m->m_obj = x;
          m->m_prev = prev;
          m->m_next = 0;
          prev->m_next = m;
        } else {
          r = 0;
        }
      }
    } else {
      m = (ModuleNode *)__builtin_new(sizeof(ModuleNode));
      if (m) {
        m_list = m;
        m->m_obj = x;
        m->m_prev = 0;
        m->m_next = 0;
      } else {
        r = 0;
      }
    }
  }
  gModuleAdding = 0;
  return r;
}

/* The first in the list of a kind (KIND_ANY: any) and a sub-kind (SUB_ANY:
 * any). */
CModule *ModuleRunner::Find(int kind, int sub) {
  CModule *r = 0;
  ModuleNode *n = m_list;

  while (n && !r) {
    CModule *x = n->m_obj;

    if ((kind == CModule::KIND_ANY || x->m_kind == kind) &&
        (sub == CModule::SUB_ANY || x->m_sub == sub)) {
      r = x;
    } else {
      n = n->m_next;
    }
  }
  return r;
}

/* The last in the list. */
ModuleNode *ModuleRunner::Last() {
  ModuleNode *n = m_list;

  if (n) {
    while (n->m_next) {
      n = n->m_next;
    }
  }
  return n;
}

/* An object taken out of the list and deleted. */
int ModuleRunner::Remove(CModule *x) {
  ModuleNode *n = m_list;

  if (x && n) {
    if (x == n->m_obj) {
      ModuleNode *next = n->m_next;

      m_list = next;
      if (next) {
        next->m_prev = 0;
      }
    } else {
      int found = 0;

      n = n->m_next;
      while (!found && n) {
        ModuleNode *next = n->m_next;

        if (x == n->m_obj) {
          ModuleNode *prev = n->m_prev;

          found = 1;
          if (prev) {
            prev->m_next = next;
          }
          if (next) {
            next->m_prev = prev;
          }
        } else {
          n = next;
        }
      }
    }
    n->m_obj = 0;
    x->Destroy();
    if (n) {
      __builtin_delete(n);
    }
    if (x) {
      delete x;
    }
  }
  return 1;
}

/* The list's objects of a kind (KIND_ANY: all) stopped and deleted. */
int ModuleRunner::RemoveKind(int kind) {
  ModuleNode *n = m_list;

  while (n) {
    ModuleNode *next = n->m_next;

    if (kind == CModule::KIND_ANY || n->m_obj->m_kind == kind) {
      n->m_obj->ClearDisplay();
      n->m_obj->Stop();
      Remove(n->m_obj);
    }
    n = next;
  }
  m_list = 0;
  return 1;
}

int ModuleRunner::Start(CModule *x, int s, int *args) {
  int r = 0;

  if (x) {
    r = x->Start(args);
    if (!r) {
      x->Stop();
      x = 0;
    }
    if (s != -1) {
      x->m_life = s;
    }
  }
  return r;
}

ModuleSlots::ModuleSlots() {
  m_owner = 0;
  m_kinds = 0;
  m_modules = 0;
  m_args = 0;
  m_passes = 0;
  m_flags = 0;
  m_count = 0;
}

ModuleSlots::~ModuleSlots() {
  if (m_kinds) {
    __builtin_vec_delete(m_kinds);
    m_kinds = 0;
  }
  if (m_modules) {
    __builtin_vec_delete(m_modules);
    m_modules = 0;
  }
  if (m_args) {
    __builtin_vec_delete(m_args);
    m_args = 0;
  }
  if (m_passes) {
    __builtin_vec_delete(m_passes);
    m_passes = 0;
  }
  if (m_flags) {
    __builtin_vec_delete(m_flags);
    m_flags = 0;
  }
  m_count = 0;
}

/* The arguments up to a 0 (and it) passed on as an array. */
void ModuleRunner::SetSlots(ModuleSlotsOwner *first, ...) {
  int rest[8];
  int n;
  int v;
  int *p;
  va_list ap;

  if (!first) {
    SetSlotsV(0, 0, 0);
    return;
  }
  va_start(ap, first);
  n = 0;
  p = rest;
  do {
    v = va_arg(ap, int);
    n++;
    *p++ = v;
  } while (v);
  SetSlotsV(first, n, rest);
}

/* The values' arrays freed (no lists) or made for n values. */
void ModuleRunner::SetSlotsV(ModuleSlotsOwner *first, int n, int *rest) {
  m_slots.m_owner = first;
  if (!first) {
    if (m_slots.m_kinds) {
      __builtin_vec_delete(m_slots.m_kinds);
      m_slots.m_kinds = 0;
    }
    if (m_slots.m_modules) {
      __builtin_vec_delete(m_slots.m_modules);
      m_slots.m_modules = 0;
    }
    if (m_slots.m_args) {
      __builtin_vec_delete(m_slots.m_args);
      m_slots.m_args = 0;
    }
    if (m_slots.m_passes) {
      __builtin_vec_delete(m_slots.m_passes);
      m_slots.m_passes = 0;
    }
    if (m_slots.m_flags) {
      __builtin_vec_delete(m_slots.m_flags);
      m_slots.m_flags = 0;
    }
    m_slots.m_count = 0;
  } else {
    int sz = n * 4;
    int i;
    int *q;

    m_slots.m_kinds = (int *)__builtin_vec_new(sz);
    m_slots.m_modules = (CModule **)__builtin_vec_new(sz);
    memset(m_slots.m_modules, 0, sz);
    m_slots.m_args = (int **)__builtin_vec_new(sz);
    memset(m_slots.m_args, 0, sz);
    m_slots.m_passes = (int *)__builtin_vec_new(sz);
    memset(m_slots.m_passes, 0, sz);
    q = (int *)new ZeroInt[n];
    m_slots.m_flags = q;
    memset(q, 0, sz);
    m_slots.m_owner->m_count = n;
    m_slots.m_owner->m_args = m_slots.m_args;
    m_slots.m_owner->m_modules = m_slots.m_modules;
    m_slots.m_count = n;
    for (i = 0; i < n; i++) {
      m_slots.m_kinds[i] = rest[i];
    }
  }
}

/* The module runner's .sbss (0x800CABC0-0x800CAE90; docs/data_map.md, ".bss"):
 * the file is built with -fconserve-space (the Makefile), so each is a common
 * symbol, the runner built by GCC's static initializer under its sentry
 * (__sngMr3ModuleRunner) and destroyed by its finalizer; psylink allocated them
 * in the order of their names (maspsx_plus.py, "Commons"). 8 bytes nothing
 * reads follow the runner; gModuleUnread, cleared every frame, is read
 * nowhere. The runner is small data to ASPSX here (the Makefile's _SMALL): its
 * m_nextId and m_list are read through $gp, as the original's (its address is
 * one la: ASPSX never makes an la $gp-relative). */
ModuleRunner gMr3ModuleRunner;
int gModuleUnusedPair[2];
CModule *gModuleAdding;
u8 gModuleUnread;
