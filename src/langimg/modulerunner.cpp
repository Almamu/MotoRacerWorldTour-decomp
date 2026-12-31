#include "common.h"
#include "langimg/display.h"
#include "langimg/font.h"
#include "langimg/loading.h"
#include "langimg/mr3.h"
#include "langimg/scene.h"
#include "langimg/sfx.h"
#include "langimg/timer.h"
#include "langimg/vrm.h"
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
  m_frameTime = MODULE_RUNNER_TIME_UNSET;
  m_lastTime = MODULE_RUNNER_TIME_UNSET;
  m_time = MODULE_RUNNER_TIME_UNSET;
  m_startTime = MODULE_RUNNER_TIME_UNSET;
  m_nextId = 0;
  m_list = 0;
  m_frames = 0;
}

/* The destructor: every kind's modules removed, then the slots'. */
ModuleRunner::~ModuleRunner() { RemoveKind(CModule::KIND_ANY); }

/* The timer ticked, and the frame's time and the first kept. */
void ModuleRunner::Tick(int start) {
  int lastTime;

  if (start) {
    gTimer.Start();
  } else {
    gTimer.Update();
  }
  lastTime = m_time;
  m_lastTime = lastTime;
  m_time = gTimer.m_now.m_t;
  if (lastTime == MODULE_RUNNER_TIME_UNSET) {
    m_lastTime = m_time;
  }
  m_frameTime = m_time - m_lastTime;
  if (m_startTime == MODULE_RUNNER_TIME_UNSET) {
    m_startTime = m_time;
  }
}

ModuleMsg::ModuleMsg() {
  m_moduleFlags = 0;
  m_free = 1;
}

/* The first free item of eight, set up: its values by what it does follow. */
ModuleMsg *ModuleRunner::Post(int pass, int delay, int what, ...) {
  ModuleMsg *msg = m_msgs;
  ModuleMsg *found = 0;
  va_list ap;
  int i = 0;
  int kind;

  while (!found) {
    if (i >= MODULE_RUNNER_MSG_COUNT) {
      break;
    }
    if (msg->m_free == 1) {
      found = msg;
    }
    msg++;
    i++;
  }
  va_start(ap, what);
  if (found) {
    found->m_free = 0;
    found->m_what = what;
    found->m_delay = delay;
    found->m_pass = pass;
    found->m_postTime = gTimer.m_now.m_t;
    switch (what) {
    case ModuleMsg::WHAT_NONE:
      break;
    case ModuleMsg::WHAT_DELETE:
      found->m_module = va_arg(ap, CModule *);
      break;
    case ModuleMsg::WHAT_CREATE:
      found->m_kind = va_arg(ap, int);
      found->m_subKind = va_arg(ap, int);
      found->m_arg = va_arg(ap, int *);
      found->m_moduleFlags = va_arg(ap, int);
      break;
    case ModuleMsg::WHAT_SET_DISPLAY:
    case ModuleMsg::WHAT_SET_SUB:
    case ModuleMsg::WHAT_SET_LIFE:
      found->m_module = va_arg(ap, CModule *);
      found->m_value = va_arg(ap, int);
      break;
    case ModuleMsg::WHAT_SET_SLOTS:
      found->m_slotsOwner = va_arg(ap, ModuleSlotsOwner *);
      found->m_slotCount = 0;
      if (found->m_slotsOwner) {
        int *kinds = found->m_slotKinds;

      more:
        kind = va_arg(ap, int);
        if (kind) {
          // the byte offset added to the array's address (matching: kinds[n]
          // gives the addu its operands the other way round)
          *(int *)((char *)kinds + (found->m_slotCount++ << 2)) = kind;
          goto more;
        }
      }
      break;
    }
  }
  return found;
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
      for (i = 0; i < MODULE_RUNNER_MSG_COUNT; i++) {
        ModuleMsg *msg = &((ModuleMsg *)this)[i];

        if (msg->m_free || msg->m_pass != pass) {
          continue;
        }
        if (msg->m_delay != MODULE_MSG_NO_DELAY &&
            msg->m_postTime + msg->m_delay < gTimer.m_now.m_t) {
          continue;
        }
        switch (msg->m_what) {
        case ModuleMsg::WHAT_NONE:
          break;
        case ModuleMsg::WHAT_SET_SLOTS:
          SetSlotsV(msg->m_slotsOwner, msg->m_slotCount, msg->m_slotKinds);
          break;
        case ModuleMsg::WHAT_DELETE: {
          int slotIndex = -1;

          if (m_slots.m_owner) {
            ModuleSlots *slots = &m_slots;
            CModule *module = msg->m_module;
            int j;

            for (j = 0; j < slots->m_count; j++) {
              if (module == ((CModule **)slots->m_modules)[j]) {
                slotIndex = j;
                break;
              }
            }
            if (slotIndex != -1) {
              module->Stop();
              msg->m_what = ModuleMsg::WHAT_SLOT_GONE;
              msg->m_module = 0;
            }
          }
          if (msg->m_module) {
            msg->m_module->ClearDisplay();
            msg->m_module->Stop();
            Remove(msg->m_module);
          }
          break;
        }
        case ModuleMsg::WHAT_CREATE: {
          CModule *module;
          int slotIndex;

          switch (msg->m_kind) {
          case CModule::KIND_MR3:
            module = new CModuleMr3;
            break;
          case CModule::KIND_MENU:
            module = new CModuleMenu;
            break;
          case CModule::KIND_GAME_MENU:
            module = new CModuleGameMenu;
            break;
          }
          slotIndex = -1;
          if (m_slots.m_owner) {
            ModuleSlots *slots = &m_slots;
            int kind = msg->m_kind;
            int j;

            for (j = 0; j < slots->m_count; j++) {
              if (kind == slots->m_kinds[j]) {
                slotIndex = j;
                break;
              }
            }
            if (slotIndex >= 0) {
              if (module->Create(msg->m_arg)) {
                m_slots.m_modules[slotIndex] = module;
                module = 0;
                m_slots.m_args[slotIndex] = msg->m_arg;
                m_slots.m_passes[slotIndex] = msg->m_pass;
                m_slots.m_flags[slotIndex] = msg->m_moduleFlags;
                msg->m_what = ModuleMsg::WHAT_SLOT_MADE;
              } else {
                m_slots.m_count--;
                if (!module) {
                  break;
                }
                delete module;
                module = 0;
              }
            }
          }
          if (module) {
            if (module->Create(msg->m_arg)) {
              if (gMr3ModuleRunner.Add(module, msg->m_subKind,
                                       MODULE_LIFE_FOREVER, msg->m_arg)) {
                if (module->SetDisplay(*msg->m_arg)) {
                  module->m_flags =
                      msg->m_moduleFlags | CModule::FLAG_FIRST_FRAME;
                } else {
                  Remove(module);
                  module = 0;
                }
              } else {
                delete module;
                module = 0;
              }
            } else {
              module->Destroy();
            }
          }
          break;
        }
        case ModuleMsg::WHAT_SLOT_MADE:
          made++;
          msg->m_what = ModuleMsg::WHAT_NONE;
          break;
        case ModuleMsg::WHAT_SLOT_GONE:
          gone++;
          msg->m_what = ModuleMsg::WHAT_NONE;
          break;
        case ModuleMsg::WHAT_SET_DISPLAY:
          msg->m_module->SetDisplay(msg->m_value);
          break;
        case ModuleMsg::WHAT_SET_SUB:
          msg->m_module->m_sub = msg->m_value;
          break;
        case ModuleMsg::WHAT_SET_LIFE:
          msg->m_module->m_life = msg->m_value;
          break;
        }
        if (msg->m_what != ModuleMsg::WHAT_SLOT_MADE &&
            msg->m_what != ModuleMsg::WHAT_SLOT_GONE) {
          msg->m_free = 1;
        }
      }
      {
        ModuleSlotsOwner *owner = m_slots.m_owner;
        int adding = 1;

        if (owner) {
          if (made == m_slots.m_count) {
            if (owner->Load()) {
              int added = 0; // the slots' modules added

              pass = 0;
              for (; pass < MODULE_RUNNER_PASS_COUNT; pass++) {
                for (i = 0; i < m_slots.m_count; i++) {
                  if (m_slots.m_passes[i] == pass) {
                    CModule *module = m_slots.m_modules[i];

                    if (adding && gMr3ModuleRunner.Add(
                                      module, m_slots.m_passes[i],
                                      MODULE_LIFE_FOREVER, m_slots.m_args[i])) {
                      added++;
                      if (module->SetDisplay(*m_slots.m_args[i])) {
                        module->m_flags =
                            m_slots.m_flags[i] | CModule::FLAG_FIRST_FRAME;
                      } else {
                        Remove(module);
                      }
                    } else if (module) {
                      delete module;
                    }
                  }
                }
              }
              if (added == m_slots.m_count) {
                m_slots.m_owner->Start();
              }
              made = 0;
            }
          } else if (gone == m_slots.m_count) {
            if (owner->Stop()) {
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
        ModuleMsg *msg;

        if (i >= MODULE_RUNNER_MSG_COUNT) {
          break;
        }
        msg = &((ModuleMsg *)this)[i];
        all &= msg->m_free || msg->m_pass != pass;
      }
      i = 0;
    } while (!all);
    pass++;
  } while (pass < MODULE_RUNNER_PASS_COUNT);
  return 1;
}

extern u8 gModuleUnread; // cleared every frame, read nowhere

/* A frame of the named objects: those of the list whose time is up taken out;
 * for every object (m_list) its value at 0x64 from InputEvents::Poll while bit
 * 2 is set; bit 3 moved to the highest-numbered (0x5C) with bit 4; each other
 * object with bit 3 tested against each one (InputEvents::NoneHeld), bit 2 then
 * copied from bit 5 and every bit 4 cleared, the object's bit 2 handled
 * (InputEvents::ReleaseAll) and cleared; the virtual call at 5 of those with
 * bit 0 (bit 7 cleared); then the display (gDisplayTable's holder 0's) given
 * the objects from the list's last. The flags' tests are signed 1-bit fields
 * compared with 0 (sll, bgez); written as truth values, GCC tests them with
 * andi. */
int ModuleRunner::Frame() {
  int i;
  ModuleNode *node;
  ModuleNode *all;
  CModule *module;
  CModule *best;
  int more;

  gModuleAdding = 0;
  gModuleUnread = 0;
  for (i = 0; i < 1; i++) { // the first display only
    if (gDisplayTable.m_items[i]) {
      gDisplayTable.m_items[i]->m_used = 0;
    }
  }
  RunMessages();
  Tick(0);
  CanimBase::UpdateClocks();
  if (m_list) {
    // A node variable of its own: through node, used by the later loops too,
    // the node and the -1 took each other's saved registers.
    ModuleNode *listNode = m_list;

    do {
      module = listNode->m_obj;
      if (module->m_life != MODULE_LIFE_FOREVER &&
          m_time - module->m_start >= module->m_life) {
        module->ClearDisplay();
        Remove(module);
      }
    } while ((listNode = listNode->m_next));
  }
  all = gMr3ModuleRunner.m_list;
  if (all) {
    node = all;
    do {
      module = node ? node->m_obj : 0;
      if (module) {
        gModuleAdding = module;
        if (module->m_f.m_input < 0 && module->m_padHandlers) {
          module->m_padEvents =
              InputEvents::Poll(module->m_padHandlers, module);
        } else {
          module->m_padEvents = 0;
        }
        gModuleAdding = 0;
      }
    } while ((node = node->m_next));
    best = 0;
    node = all;
    do {
      module = node ? node->m_obj : 0;
      if (module) {
        if (module->m_f.m_inputAsked < 0 &&
            (!best || best->m_id < module->m_id)) {
          best = module;
        }
        module->m_f.m_inputLatest = 0;
      }
    } while ((node = node->m_next));
    if (best) {
      best->m_f.m_inputLatest = 1;
    }
    more = 1; // never cleared, but tested at the end of each pass as the
              // original does
    node = all;
    do {
      module = node ? node->m_obj : 0;
      if (module) {
        ModuleNode *other;

        gModuleAdding = module;
        other = all;
        do {
          CModule *otherModule = other ? other->m_obj : 0;

          if (otherModule != module && otherModule->m_f.m_inputLatest < 0) {
            if (InputEvents::NoneHeld()) {
              ModuleNode *drawNode;

              otherModule->m_f.m_input = otherModule->m_f.m_inputOn;
              drawNode = all;
              do {
                (drawNode ? drawNode->m_obj : 0)->m_f.m_inputAsked = 0;
              } while ((drawNode = drawNode->m_next));
              gMr3ModuleRunner.m_nextId = 0;
            }
            if (module->m_f.m_input < 0) {
              InputEvents::ReleaseAll(module->m_padHandlers, module);
              module->m_f.m_input = 0;
            }
          }
        } while ((other = other->m_next));
        gModuleAdding = 0;
      }
      if (!more) {
        break;
      }
    } while ((node = node->m_next));
    node = all;
    do {
      module = node ? node->m_obj : 0;
      if (module) {
        int active;

        gModuleAdding = module;
        active = module->m_f.m_active; // read into a local: andi, negu, beqz
        if (active) {
          module->Frame();
          module->m_f.m_firstFrame = 0;
        }
        gModuleAdding = 0;
      }
    } while ((node = node->m_next));
  }
  i = 0;
  Sfx::Update();
  {
    ModuleNode *last = Last();
    DisplayHolder *holder = gDisplayTable.m_items[i];

    if (holder) {
      Display *display = holder->m_display;

      gDisplay = display;
      if (display && display->m_ready) {
        ModuleNode *drawNode = last;
        int drawn = 0;

        display->BeginFrame();
        for (; drawNode; drawNode = drawNode->m_prev) {
          module = drawNode->m_obj;
          gModuleAdding = module;
          if (module->m_display == i && !display->m_lost &&
              module->m_f.m_visible < 0) {
            drawn = module->Draw();
          }
        }
        display->EndFrame();
        if (drawn) {
          display->Render();
        }
        display->m_unused20 = 0;
        display->Flip();
      }
      Game::FrameEndHook(0);
    }
  }
  m_frames++;
  return 1;
}

/* An object added to the list, before the first of its sub-kind or
 * higher. */
int ModuleRunner::Add(CModule *module, int sub, int life, int *args) {
  int added;

  gModuleAdding = module;
  added = Start(module, life, args);
  if (added) {
    int found = 0;
    int head;
    ModuleNode *node;
    ModuleNode *newNode;
    ModuleNode *first;
    ModuleNode *prev;

    if (sub == MODULE_SUB_ANY) {
      sub = MODULE_SUB_LAST;
    }
    module->m_sub = sub;
    node = m_list;
    head = 0;
    first = node;
    if (node) {
      while (!found && node) {
        if (node->m_obj->m_sub >= sub) {
          found = 1;
          if (node == first) {
            head = 1;
          }
        } else {
          prev = node;
          node = node->m_next;
        }
      }
      if (found) {
        newNode = new ModuleNode;
        if (newNode) {
          ModuleNode *before;

          newNode->m_obj = module;
          before = node->m_prev;
          newNode->m_next = node;
          newNode->m_prev = before;
          if (before) {
            before->m_next = newNode;
          }
          node->m_prev = newNode;
          if (head) {
            m_list = newNode;
          }
        }
      } else {
        newNode = new ModuleNode;
        if (newNode) {
          newNode->m_obj = module;
          newNode->m_prev = prev;
          newNode->m_next = 0;
          prev->m_next = newNode;
        } else {
          added = 0;
        }
      }
    } else {
      newNode = new ModuleNode;
      if (newNode) {
        m_list = newNode;
        newNode->m_obj = module;
        newNode->m_prev = 0;
        newNode->m_next = 0;
      } else {
        added = 0;
      }
    }
  }
  gModuleAdding = 0;
  return added;
}

/* The first in the list of a kind (KIND_ANY: any) and a sub-kind
 * (MODULE_SUB_ANY: any). */
CModule *ModuleRunner::Find(int kind, int sub) {
  CModule *found = 0;
  ModuleNode *node = m_list;

  while (node && !found) {
    CModule *module = node->m_obj;

    if ((kind == CModule::KIND_ANY || module->m_kind == kind) &&
        (sub == MODULE_SUB_ANY || module->m_sub == sub)) {
      found = module;
    } else {
      node = node->m_next;
    }
  }
  return found;
}

/* The last in the list. */
ModuleNode *ModuleRunner::Last() {
  ModuleNode *node = m_list;

  if (node) {
    while (node->m_next) {
      node = node->m_next;
    }
  }
  return node;
}

/* An object taken out of the list and deleted. */
int ModuleRunner::Remove(CModule *module) {
  ModuleNode *node = m_list;

  if (module && node) {
    if (module == node->m_obj) {
      ModuleNode *next = node->m_next;

      m_list = next;
      if (next) {
        next->m_prev = 0;
      }
    } else {
      int found = 0;

      node = node->m_next;
      while (!found && node) {
        ModuleNode *next = node->m_next;

        if (module == node->m_obj) {
          ModuleNode *prev = node->m_prev;

          found = 1;
          if (prev) {
            prev->m_next = next;
          }
          if (next) {
            next->m_prev = prev;
          }
        } else {
          node = next;
        }
      }
    }
    node->m_obj = 0;
    module->Destroy();
    if (node) {
      delete node;
    }
    if (module) {
      delete module;
    }
  }
  return 1;
}

/* The list's objects of a kind (KIND_ANY: all) stopped and deleted. */
int ModuleRunner::RemoveKind(int kind) {
  ModuleNode *node = m_list;

  while (node) {
    ModuleNode *next = node->m_next;

    if (kind == CModule::KIND_ANY || node->m_obj->m_kind == kind) {
      node->m_obj->ClearDisplay();
      node->m_obj->Stop();
      Remove(node->m_obj);
    }
    node = next;
  }
  m_list = 0;
  return 1;
}

int ModuleRunner::Start(CModule *module, int life, int *args) {
  int started = 0;

  if (module) {
    started = module->Start(args);
    if (!started) {
      module->Stop();
      module = 0;
    }
    if (life != MODULE_LIFE_FOREVER) {
      module->m_life = life;
    }
  }
  return started;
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
    delete[] m_kinds;
    m_kinds = 0;
  }
  if (m_modules) {
    delete[] m_modules;
    m_modules = 0;
  }
  if (m_args) {
    delete[] m_args;
    m_args = 0;
  }
  if (m_passes) {
    delete[] m_passes;
    m_passes = 0;
  }
  if (m_flags) {
    delete[] m_flags;
    m_flags = 0;
  }
  m_count = 0;
}

/* The arguments up to a 0 (and it) passed on as an array. */
void ModuleRunner::SetSlots(ModuleSlotsOwner *owner, ...) {
  int kinds[8];
  int count;
  int kind;
  int *next;
  va_list ap;

  if (!owner) {
    SetSlotsV(0, 0, 0);
    return;
  }
  va_start(ap, owner);
  count = 0;
  next = kinds;
  do {
    kind = va_arg(ap, int);
    count++;
    *next++ = kind;
  } while (kind);
  SetSlotsV(owner, count, kinds);
}

/* The values' arrays freed (no lists) or made for n values. */
void ModuleRunner::SetSlotsV(ModuleSlotsOwner *owner, int count, int *kinds) {
  m_slots.m_owner = owner;
  if (!owner) {
    if (m_slots.m_kinds) {
      delete[] m_slots.m_kinds;
      m_slots.m_kinds = 0;
    }
    if (m_slots.m_modules) {
      delete[] m_slots.m_modules;
      m_slots.m_modules = 0;
    }
    if (m_slots.m_args) {
      delete[] m_slots.m_args;
      m_slots.m_args = 0;
    }
    if (m_slots.m_passes) {
      delete[] m_slots.m_passes;
      m_slots.m_passes = 0;
    }
    if (m_slots.m_flags) {
      delete[] m_slots.m_flags;
      m_slots.m_flags = 0;
    }
    m_slots.m_count = 0;
  } else {
    int size = count * sizeof(int);
    int i;
    int *flags;

    m_slots.m_kinds = new int[count];
    m_slots.m_modules = new CModule *[count];
    memset(m_slots.m_modules, 0, size);
    m_slots.m_args = new int *[count];
    memset(m_slots.m_args, 0, size);
    m_slots.m_passes = new int[count];
    memset(m_slots.m_passes, 0, size);
    flags = (int *)new ZeroInt[count];
    m_slots.m_flags = flags;
    memset(flags, 0, size);
    m_slots.m_owner->m_count = count;
    m_slots.m_owner->m_args = m_slots.m_args;
    m_slots.m_owner->m_modules = m_slots.m_modules;
    m_slots.m_count = count;
    for (i = 0; i < count; i++) {
      m_slots.m_kinds[i] = kinds[i];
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
