#include "common.h"
#include "input.h"
#include "langimg/camera.h"
#include "langimg/cobjet.h"
#include "langimg/cobjetmotion.h"
#include "langimg/display.h"
#include "langimg/envmap.h"
#include "langimg/font.h"
#include "langimg/frame.h"
#include "langimg/frustum.h"
#include "langimg/loading.h"
#include "langimg/menu.h"
#include "langimg/mesh.h"
#include "langimg/picture.h"
#include "langimg/screen.h"
#include "langimg/script.h"
#include "langimg/seq.h"
#include "langimg/sprite.h"
#include "langimg/strutil.h"
#include "langimg/timer.h"
#include "langimg/vecmath.h"
#include "langimg/vrm.h"
#include "match.h"
#include <libgpu.h>
#include <libgte.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The scene's file (docs/source_files.md), up to its records: the controls,
 * the widgets, the pages and the scene, from WidgetControl::ListStep (after
 * MatRotationSV (0x800372E8), which ends the file before) to Scene::GetKey.
 * Each family runs across the old 8 KB cuts
 * (WidgetControl::ListStep/Widget::ControlsPress, WidgetList::FocusNext/Prev,
 * Scene::Begin/Scene::SetState, Scene::BackKey/Scene::Disp,
 * Scene::GetKey/Scene::BindPages), and nothing marks a file's end before
 * CModule's vtable (chunk_23). Its other objects, for their flags: chunk_22b
 * (the records, -fno-gcse) and chunk_23. GCC 2.91.66, split addresses,
 * -fmove-all-movables -fwritable-strings
 * (docs/matching/issue-19-langimg-chunk18.md). */

void WidgetControl::ListStep(ScenePage *s, int dir, Widget *it) {
  int wrapped = 0;
  int back = 0;

  if (dir) {
    SceneList *p = s->FindList(m_name);

    if (p) {
      if (m_own) {
        m_index = it->m_index;
      } else if (dir > 0) {
        int last;

        m_index++;
        m_scroll++;
        switch (m_listWrap) {
        case WidgetList::WRAP_ROUND:
          if (m_scroll >= p->m_n.m_count) {
            m_scroll = 0;
          }
          break;
        case WidgetList::WRAP_STOP:
        case WidgetList::WRAP_HOLD:
          if (p->m_n.m_count < m_scroll) {
            m_scroll = p->m_n.m_count;
          }
          break;
        }
        if (m_scrollIsIndex) {
          int d = m_prevIndex;

          if (d != -1 && m_backwards) {
            m_index = d;
          }
        }
        m_backwards = 0;
        last = p->m_n.m_count - 1;
        if (last < m_index) {
          if (m_listWrap != WidgetList::WRAP_ROUND) {
            if (m_listWrap > 0) {
              switch (m_listWrap) {
              case WidgetList::WRAP_STOP:
                m_index = last;
                wrapped = 1;
                break;
              case WidgetList::WRAP_HOLD:
                m_index = last;
                break;
              }
            }
          } else {
            m_index = 0;
          }
        }
      } else if (dir < 0) {
        m_index--;
        m_scroll--;
        if (m_scroll < 0) {
          switch (m_listWrap) {
          case WidgetList::WRAP_ROUND:
            m_scroll = p->m_n.m_count - 1;
            break;
          case WidgetList::WRAP_STOP:
          case WidgetList::WRAP_HOLD:
            m_scroll = 0;
            break;
          }
        }
        if (m_scrollIsIndex) {
          int d = m_prevIndex;

          back = 1;
          if (d != -1 && !m_backwards) {
            m_index = d;
          }
        }
        m_backwards = 1;
        if (m_index < 0) {
          switch (m_listWrap) {
          // An empty case for the compare tree: WRAP_ROUND first, then
          // WRAP_STOP and WRAP_HOLD
          case WidgetList::WRAP_FIXED:
            break;
          case WidgetList::WRAP_ROUND:
            m_index = p->m_n.m_count - 1;
            break;
          case WidgetList::WRAP_STOP:
            m_index = 0;
            wrapped = 1;
            break;
          case WidgetList::WRAP_HOLD:
            m_index = 0;
            break;
          }
        }
      }
      if (!wrapped) {
        PageEvent *e = s->FindEventSeq(p->m_names[m_index]);
        int f;

        if (!back) {
          f = e->m_back;
        } else {
          f = !e->m_back;
        }
        if (e) {
          e->m_seq->Start(e->m_cont, f, -1);
        }
      }
    }
  }
  m_prevIndex = m_index;
}

/* The old chunk_19, from Widget::ControlsPress: the widgets
 * (docs/matching/issue-20-langimg- chunk19.md). */

// A menu's items for the player: a kind 5 item steps into the group it names,
// passing the group itself on as the reference (as Widget::ControlsFocus does).
void Widget::ControlsPress(ScenePage *x, WidgetList *r, int a) {
  WidgetControl *it;

  for (it = m_controls; it; it = it->m_next) {
    if (it->m_trigger != WidgetControl::TRIGGER_PRESS) {
      continue;
    }
    switch (it->m_type) {
    case WidgetControl::TYPE_COLOUR:
      if (m_object->m_flags & 0x40) {
        ((CobjetVFonts *)m_object)->m_colour = it->m_col.m_value;
      }
      break;
    case WidgetControl::TYPE_CURSOR: {
      Cobjet *h = x->m_objects->Find(it->m_name, strlen(it->m_name));

      x->m_objects->RemoveInterface((CobjetInterface *)h);
      x->m_objects->InsertInterface((CobjetInterface *)h, m_object);
      h->RestartAnims(-1);
      break;
    }
    case WidgetControl::TYPE_LIST:
      it->ListStep(x, a, this);
      break;
    case WidgetControl::TYPE_FORWARD: {
      WidgetList *g = x->m_groups[it->m_forward[1]].m_lists;

      if (g) {
        WidgetList *e = &g[it->m_forward[0]];

        e->m_widgets[r->m_focus]->ControlsPress(x, e, a);
      }
      break;
    }
    default:
      if (m_object->m_flags & 0x40) {
        ((CobjetVFonts *)m_object)->m_colour = 0xFF0000;
      }
      break;
    }
  }
}

int Widget::ControlsFocus(ScenePage *x, WidgetList *r, int a, int b) {
  int found = 0;
  WidgetControl *it = m_controls;

  if (!b && a) {
    x->m_scene->PlaySound(0, m_sounds[0]);
  }
  for (; it; it = it->m_next) {
    if (it->m_trigger != WidgetControl::TRIGGER_FOCUS) {
      continue;
    }
    switch (it->m_type) {
    case WidgetControl::TYPE_COLOUR: {
      int nm;
      int xm;
      int c;
      Cobjet *sl;

      if (b) {
        found = 1;
        break;
      }
      nm = ((WidgetWord *)this)->m_greyed;
      c = it->m_col.m_value;
      if (nm) {
        c = m_grey;
      }
      xm = x->m_flat;
      sl = m_object;
      if (xm) {
        if (!(sl->m_flags & 0x41)) {
          break;
        }
        ((Cobjet2dVFonts *)sl)->m_colour = c;
        ((Cobjet2dVFonts *)sl)->m_text->m_bits.m_page = it->m_col.m_page;
      } else {
        if (!(sl->m_flags & 0x40)) {
          break;
        }
        ((CobjetVFonts *)sl)->m_colour = c;
        ((CobjetVFonts *)m_object)->m_text->m_bits.m_page = it->m_col.m_page;
      }
      break;
    }
    case WidgetControl::TYPE_CURSOR: {
      Cobjet *h;

      if (b) {
        found = 1;
        break;
      }
      h = x->m_objects->Find(it->m_name, strlen(it->m_name));
      x->m_objects->RemoveInterface((CobjetInterface *)h);
      x->m_objects->InsertInterface((CobjetInterface *)h, m_object);
      h->RestartAnims(-1);
      break;
    }
    case WidgetControl::TYPE_LIST:
      if (b) {
        found = 1;
        break;
      }
      it->ListStep(x, a, this);
      if (a) {
        x->m_scene->PlaySound(1, m_sounds[1]);
      }
      break;
    case WidgetControl::TYPE_VALUE:
      if (b) {
        found = 1;
        break;
      }
      if (!a) {
        if (it->m_num.m_script) {
          x->GroupShow(it->m_num.m_row, 1, 0, 1, -1, 1);
          x->m_groups[it->m_num.m_row].m_value = it->m_num.m_script->Eval();
          x->GroupShow(it->m_num.m_row, 0, 0, 1, -1, 1);
        }
      } else {
        int v = x->m_groups[it->m_num.m_row].m_value;
        WidgetList *e;

        if (it->m_num.m_lo == it->m_num.m_hi) {
          v = it->m_num.m_lo;
        } else if (a > 0) {
          v++;
          if (it->m_num.m_hi < v) {
            switch (it->m_num.m_wrap) {
            case WidgetList::WRAP_ROUND:
              v = it->m_num.m_lo;
              break;
            case WidgetList::WRAP_STOP:
            case WidgetList::WRAP_HOLD:
              v = it->m_num.m_hi;
              break;
            }
          }
        } else {
          v--;
          if (v < it->m_num.m_lo) {
            switch (it->m_num.m_wrap) {
            case WidgetList::WRAP_ROUND:
              v = it->m_num.m_hi;
              break;
            case WidgetList::WRAP_STOP:
            case WidgetList::WRAP_HOLD:
              v = it->m_num.m_lo;
              break;
            }
          }
        }
        e = x->GroupShow(it->m_num.m_row, 1, it->m_num.m_keepFocused, 0, -1, 1);
        x->m_groups[it->m_num.m_row].m_value = v;
        x->RunRules(PageRule::PHASE_LIST_CHANGED);
        x->GroupShow(it->m_num.m_row, 0, 0, !it->m_num.m_carryFocus, e->m_focus,
                     1);
        x->m_scene->PlaySound(5, m_sounds[5]);
      }
      break;
    case WidgetControl::TYPE_FORWARD:
      if (b) {
        found = 1;
        break;
      } else {
        WidgetList *g = x->m_groups[it->m_num.m_row].m_lists;

        if (g) {
          WidgetList *e = &g[it->m_col.m_value];

          e->m_focus = r->m_focus;
          e->m_widgets[r->m_focus]->ControlsFocus(x, e, a, 0);
        }
      }
      break;
    }
  }
  return found;
}

int Widget::Selected() {
  int r = 0;
  WidgetControl *p;

  for (p = m_controls; p; p = p->m_next) {
    if (p->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        p->m_type == WidgetControl::TYPE_LIST) {
      if (p->m_scrollIsIndex) {
        r = p->m_scroll;
      } else {
        r = p->m_index;
      }
      break;
    }
  }
  return r;
}

int Widget::Unselected() {
  int r = 0;
  WidgetControl *p;

  for (p = m_controls; p; p = p->m_next) {
    if (p->m_trigger == WidgetControl::TRIGGER_LEAVE &&
        p->m_type == WidgetControl::TYPE_LIST) {
      r = p->m_index;
      break;
    }
  }
  return r;
}

int Widget::SetSelected(int v) {
  WidgetControl *p = m_controls;
  int r = 0;

  for (; p; p = p->m_next) {
    if (p->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        p->m_type == WidgetControl::TYPE_LIST) {
      if (p->m_scrollIsIndex) {
        p->m_scroll = v;
      } else {
        p->m_index = v;
      }
      r = 1;
      break;
    }
  }
  return r;
}

char *Widget::SelectedName(ScenePage *v) {
  char *r = 0;
  WidgetControl *p;

  for (p = m_controls; p; p = p->m_next) {
    if (p->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        p->m_type == WidgetControl::TYPE_LIST) {
      SceneList *x = v->FindList(p->m_name);

      if (x) {
        r = x->m_names[p->m_index];
        break;
      }
    }
  }
  return r;
}

void Widget::ControlsLeave(ScenePage *x, WidgetList *r, int a) {
  WidgetControl *it = m_controls;

  if (it) {
    WidgetControl *head = it;
    WidgetControl *first = 0;

    for (; it; it = it->m_next) {
      if (it->m_trigger == WidgetControl::TRIGGER_FOCUS &&
          it->m_type == WidgetControl::TYPE_LIST) {
        first = it;
        break;
      }
    }
    for (it = head; it; it = it->m_next) {
      if (it->m_trigger != WidgetControl::TRIGGER_LEAVE) {
        continue;
      }
      switch (it->m_type) {
      case WidgetControl::TYPE_COLOUR: {
        int nm;
        int xm;
        int c;
        Cobjet *sl;

        nm = ((WidgetWord *)this)->m_greyed;
        c = it->m_col.m_value;
        if (nm) {
          c = m_grey;
        }
        xm = x->m_flat;
        sl = m_object;
        if (xm) {
          if (!(sl->m_flags & 0x41)) {
            break;
          }
          ((Cobjet2dVFonts *)sl)->m_colour = c;
          ((Cobjet2dVFonts *)sl)->m_text->m_bits.m_page = it->m_col.m_page;
        } else {
          if (!(sl->m_flags & 0x40)) {
            break;
          }
          ((CobjetVFonts *)sl)->m_colour = c;
          ((CobjetVFonts *)m_object)->m_text->m_bits.m_page = it->m_col.m_page;
        }
        break;
      }
      case WidgetControl::TYPE_CURSOR:
        if (a) {
          Cobjet *h = x->m_objects->Find(it->m_name, strlen(it->m_name));

          x->m_objects->RemoveInterface((CobjetInterface *)h);
        }
        break;
      case WidgetControl::TYPE_LIST:
        if (!first) {
          break;
        }
        if (it->m_own) {
          it->ListStep(x, a, this);
        } else {
          SceneList *pg = x->FindList(it->m_name);

          if (pg && first->m_index != -1) {
            PageEvent *e = x->FindEventSeq(pg->m_names[first->m_index]);

            if (e) {
              x->m_seqs.Start(e->m_seq, e->m_cont, e->m_back, -1);
            }
          }
        }
        break;
      case WidgetControl::TYPE_FORWARD: {
        WidgetList *g = x->m_groups[it->m_num.m_row].m_lists;

        if (g) {
          WidgetList *e = &g[it->m_col.m_value];

          e->m_widgets[r->m_focus]->ControlsLeave(x, e, a);
        }
        break;
      }
      }
    }
  }
}

void Widget::SelectInit(int k) {
  WidgetControl *p;

  for (p = m_controls; p; p = p->m_next) {
    if (p->m_trigger == k && p->m_type == WidgetControl::TYPE_LIST) {
      if (!p->m_init) {
        return;
      }
      if (p->m_scrollIsIndex) {
        int v = p->m_init->Eval();

        p->m_scroll = v;
        p->m_index = v;
        p->m_backwards = 1;
      } else {
        p->m_index = p->m_init->Eval();
      }
      return;
    }
  }
}

/* The letter stepped up, from 'A' to 'g'. */
void Widget::LetterUp() {
  Cobjet *s = m_object;
  CobjetText *c;

  if (s->m_flags & 1) {
    c = ((Cobjet2dVFonts *)s)->m_text;
  } else {
    c = ((CobjetVFonts *)s)->m_text;
  }
  if ((c->m_flags & 0x40007) == 1) {
    if (++c->m_letter >= 0x68) {
      c->m_letter = 0x41;
    }
  }
}

/* The letter stepped down. */
void Widget::LetterDown() {
  Cobjet *s = m_object;
  CobjetText *c;

  if (s->m_flags & 1) {
    c = ((Cobjet2dVFonts *)s)->m_text;
  } else {
    c = ((CobjetVFonts *)s)->m_text;
  }
  if ((c->m_flags & 0x40007) == 1) {
    if (--c->m_letter < 0x41) {
      c->m_letter = 0x67;
    }
  }
}

void WidgetText::Next(Scene *a) {
  m_which++;
  a->PlaySound(2, m_sounds[2]);
  {
    int i = m_which;

    if (i >= m_count) {
      i = -1;
    }
    Select(i, a, 0);
  }
}

void WidgetText::Prev(Scene *a) {
  if (--m_which >= 0) {
    Select(m_which, a, 0);
    a->PlaySound(3, m_sounds[3]);
  } else {
    m_which = 0;
  }
}

/* Choice i of the menu shown (or none, for -1). */
void WidgetText::Select(int i, Scene *g, ScenePage *it) {
  Cobjet *s = m_object;
  CobjetText *c;

  if (s->m_flags & 1) {
    c = ((Cobjet2dVFonts *)s)->m_text;
  } else {
    c = ((CobjetVFonts *)s)->m_text;
  }
  if (i != -1) {
    if (!g) {
      return;
    }
    if (g->m_state != Scene::STATE_SHOWN &&
        g->m_state != Scene::STATE_OPENING &&
        g->m_state != Scene::STATE_TYPING) {
      return;
    }
    m_which = i;
    if (it) {
      it->m_state = Scene::STATE_TYPING;
    } else {
      g->m_page->m_state = Scene::STATE_TYPING;
    }
    c->m_flags |= 0x800000;
    c->m_which = i;
    c->m_typingFontMode = m_firstLetter;
    c->m_letter = Font::ToSymbol(c->m_letters[i]);
  } else if (c->m_flags & 0x800000) {
    if (it) {
      it->m_state = Scene::STATE_SHOWN;
    } else if (g) {
      g->m_page->m_state = Scene::STATE_SHOWN;
    }
    c->m_flags &= ~0x800000;
    c->m_which = 0;
    c->m_lastWhich = 0;
    m_which = -1;
  }
}

/* The slider's value written into its character's letters, and its
 * view's sequence (its name and the slider's suffix) started at the
 * value's place along it. */
void WidgetStepper::Show(Scene *g) {
  ScenePage *v;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  if (g->m_state != Scene::STATE_SHOWN) {
    return;
  }
  if (m_object->m_flags & 0x40) {
    Cobjet *s = m_object;
    CobjetText *c;

    if ((int)(v->Bits() << 6) >> 30) {
      if (s->m_flags & 0x41) {
        c = ((Cobjet2dVFonts *)s)->m_text;
      }
    } else {
      c = ((CobjetVFonts *)s)->m_text;
    }
    if (!(c->m_flags & 0x40000) && c->m_letters) {
      sprintf(c->m_letters, "%d", *m_var);
    }
  }
  if (m_seq[0]) {
    char buf[0x100];
    PageEvent *r;

    v = g->View();
    sprintf(buf, "%s_%s", v->m_name, (char *)m_seq);
    r = v->FindEventSeq(buf);
    if (r) {
      Seq *q = r->m_seq;

      v->m_seqs.Start(r->m_seq, 1, r->m_back,
                      q->m_duration * (*m_var - m_min) / (m_max + 1 - m_min));
      q->Step();
      q->ResetLinks(-1);
    }
  }
}

inline void SceneBindings::FindAction(const char *name, SceneAction **f) {
  int j;

  for (j = 0; j < m_actionCount; j++) {
    if (!stricmp(m_actions[j].m_name, name)) {
      *f = &m_actions[j];
      break;
    }
  }
}

/* The slider stepped up: past its highest, back to its lowest (mode 0),
 * stopped there (1, nothing else done) or held (2); then the sound and the
 * entry's handler called with 3. */
void WidgetStepper::Up(Scene *g, int mode) {
  int stop = 0;
  int *v = m_var;

  if (v) {
    int x = *v + m_step;
    int hi = m_max;

    if (hi < x) {
      switch (mode) {
      case WidgetList::WRAP_ROUND:
        x = m_min;
        break;
      case WidgetList::WRAP_STOP:
        stop = 1;
      case WidgetList::WRAP_HOLD:
        x = hi;
        break;
      }
    }
    *v = x;
    if (!stop) {
      SceneAction *f;

      g->PlaySound(0, m_sounds[0]);
      f = 0;
      g->m_bindings->FindAction(m_fn, &f);
      if (f && f->m_fn) {
        f->m_fn(g, SceneAction::WHY_STEPPED, this);
      }
    }
  }
}

/* The slider stepped down, as WidgetStepper::Up. */
void WidgetStepper::Down(Scene *g, int mode) {
  int stop = 0;
  int *v = m_var;

  if (v) {
    int x = *v - m_step;
    int lo = m_min;

    if (x < lo) {
      switch (mode) {
      case WidgetList::WRAP_ROUND:
        x = m_max;
        break;
      case WidgetList::WRAP_STOP:
        stop = 1;
      case WidgetList::WRAP_HOLD:
        x = lo;
        break;
      }
    }
    *v = x;
    if (!stop) {
      SceneAction *f;

      g->PlaySound(0, m_sounds[0]);
      f = 0;
      g->m_bindings->FindAction(m_fn, &f);
      if (f && f->m_fn) {
        f->m_fn(g, SceneAction::WHY_STEPPED, this);
      }
    }
  }
}

/* How many of the table's enabled entries are active: those
 * Widget::ControlsFocus says are, of kind 4, or letter entries (kind 5, only
 * with flag) whose character has bit 22 and a value at 0x50. */
int WidgetList::Active(int flag) {
  int i;
  int n = 0;

  for (i = 0; i < m_count; i++) {
    Widget *e = m_widgets[i];

    if (e->m_flags & Widget::STATE_BITS &&
        e->m_object->m_flags & Cobjet::FLAG_SHOWN) {
      int ok = 1;
      CobjetText *c;

      if (e->m_action == Widget::ACTION_TEXT) {
        if (e->m_object->m_flags & Cobjet::FLAG_FLAT) {
          c = ((Cobjet2dVFonts *)e->m_object)->m_text;
        } else {
          c = ((CobjetVFonts *)e->m_object)->m_text;
        }
        if (!flag) {
          ok = 0;
        }
      }
      if (e->ControlsFocus(0, 0, 0, 1) || e->m_action == Widget::ACTION_STEP ||
          (e->m_action == Widget::ACTION_TEXT &&
           c->m_flags & CobjetText::FLAG_TYPED &&
           ((WidgetText *)e)->m_which != -1)) {
        if (ok) {
          n++;
        }
      }
    }
  }
  return n;
}

void WidgetList::ShowSteppers(Scene *a) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *e = m_widgets[i];

    if (e->m_action == Widget::ACTION_STEP) {
      ((WidgetStepper *)e)->Show(a);
    }
  }
}

void WidgetList::TextNext(Scene *g) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *e = m_widgets[i];

    if (e->m_flags & Widget::STATE_BITS && e->m_action == Widget::ACTION_TEXT) {
      Cobjet *s = e->m_object;
      CobjetText *c;

      if (s->m_flags & 1) {
        c = ((Cobjet2dVFonts *)s)->m_text;
      } else {
        c = ((CobjetVFonts *)s)->m_text;
      }
      if (e->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          c->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)e)->m_which != -1) {
        ((WidgetText *)e)->Next(g);
      }
    }
  }
}

void WidgetList::TextPrev(Scene *g) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *e = m_widgets[i];

    if (e->m_flags & Widget::STATE_BITS && e->m_action == Widget::ACTION_TEXT) {
      Cobjet *s = e->m_object;
      CobjetText *c;

      if (s->m_flags & 1) {
        c = ((Cobjet2dVFonts *)s)->m_text;
      } else {
        c = ((CobjetVFonts *)s)->m_text;
      }
      if (e->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          c->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)e)->m_which != -1) {
        ((WidgetText *)e)->Prev(g);
      }
    }
  }
}

/* The table's letter entries (kind 5, flagged): each one's letter stepped
 * up, then the sound Scene::PlaySound(g, -1, 8). */
void WidgetList::LetterUp(Scene *g) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *e = m_widgets[i];

    if (e->m_flags & Widget::STATE_BITS && e->m_action == Widget::ACTION_TEXT) {
      Cobjet *s = e->m_object;
      CobjetText *c;

      if (s->m_flags & 1) {
        c = ((Cobjet2dVFonts *)s)->m_text;
      } else {
        c = ((CobjetVFonts *)s)->m_text;
      }
      if (e->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          c->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)e)->m_which != -1) {
        e->Widget::LetterUp();
        g->PlaySound(-1, 8);
      }
    }
  }
}

/* The same, stepped down. */
void WidgetList::LetterDown(Scene *g) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *e = m_widgets[i];

    if (e->m_flags & Widget::STATE_BITS && e->m_action == Widget::ACTION_TEXT) {
      Cobjet *s = e->m_object;
      CobjetText *c;

      if (s->m_flags & 1) {
        c = ((Cobjet2dVFonts *)s)->m_text;
      } else {
        c = ((CobjetVFonts *)s)->m_text;
      }
      if (e->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          c->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)e)->m_which != -1) {
        e->Widget::LetterDown();
        g->PlaySound(-1, 8);
      }
    }
  }
}

/* The group's cursor moved on to the next menu that can be chosen (as its
 * mode says at the end); then the old menu's handler called with 1 and it
 * drawn unchosen, the new one's with 0 and it drawn chosen. A slider then
 * chosen is stepped up. */
void WidgetList::FocusNext(Scene *g) {
  ScenePage *v = g->View();
  int stop = 0;
  int n = 0;
  short old = m_focus;
  SceneAction *f;

  if (!m_count) {
    return;
  }
  for (;;) {
    if (m_wrap != WRAP_FIXED) {
      m_focus++;
    }
    if (m_focus > m_count - 1) {
      switch (m_wrap) {
      case WRAP_ROUND:
        m_focus = 0;
        break;
      case WRAP_STOP:
        stop = 1;
        m_focus = m_count - 1;
        break;
      case WRAP_HOLD:
        m_focus = m_count - 1;
        break;
      }
    }
    if (m_count < n) {
      stop = 1;
    }
    if (stop) {
      break;
    }
    Cobjet *sl = m_widgets[m_focus]->m_object;
    int fl = sl->m_flags;
    short st;

    if (fl & 1) {
      st = 0;
    } else {
      st = *sl->m_lods;
    }
    n++;
    if (m_widgets[m_focus]->m_flags & Widget::STATE_BITS &&
        (fl & 2 || st == -1)) {
      break;
    }
  }
  if (!stop) {
    Widget **items;
    short cur;

    g->PlaySound(7, m_widgets[m_focus]->m_sounds[7]);
    f = 0;
    g->m_bindings->FindAction(m_widgets[old]->m_name, &f);
    if (f && f->m_fn) {
      f->m_fn(g, SceneAction::WHY_LEFT, m_widgets[old]);
    }
    if (old != m_focus) {
      m_widgets[old]->SelectInit(0);
    }
    cur = m_focus;
    m_focus = old;
    m_widgets[old]->ControlsLeave(v, this, 1);
    m_focus = cur;
    items = m_widgets;
    f = 0;
    g->m_bindings->FindAction(items[cur]->m_name, &f);
    if (f && f->m_fn) {
      f->m_fn(g, SceneAction::WHY_FOCUSED, m_widgets[m_focus]);
    }
    if (old != m_focus) {
      m_widgets[m_focus]->SelectInit(0);
    }
    m_widgets[m_focus]->ControlsFocus(v, this, 1, 0);
  }
  if (m_widgets[m_focus]->m_action == Widget::ACTION_STEP) {
    ((WidgetStepper *)m_widgets[m_focus])->Up(g, m_wrap);
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gWidgetsRodataPad __attribute__((section(".rodata"))) = 0;

/* The old chunk_20, from WidgetList::FocusPrev: the widget lists, the pages and
 * the scene's first functions. (docs/matching/issue-21-langimg-chunk20.md) */

/* The group's cursor moved back to the previous menu that can be chosen (as its
 * mode says at the start); the old menu's handler called with 1, the new one's
 * with 0. Matched in group 3ai by porting chunk_19's WidgetList::FocusNext (the
 * cursor moved on): the slot's flags read into a local, the state a short, the
 * old menu unchosen before the cursor's copy, the table read once for the new
 * menu's name. */

void WidgetList::FocusPrev(Scene *s) {
  ScenePage *x = s->View();
  int done = 0;
  int n = 0;
  short start = m_focus;
  SceneAction *f;

  if (!m_count) {
    return;
  }
  for (;;) {
    if (m_wrap != WRAP_FIXED) {
      m_focus--;
    }
    if (m_focus < 0) {
      switch (m_wrap) {
      case WRAP_ROUND:
        m_focus = m_count - 1;
        break;
      case WRAP_STOP:
        m_focus = 0;
        done = 1;
        break;
      case WRAP_HOLD:
        m_focus = 0;
        break;
      }
    }
    if (m_count < n) {
      done = 1;
    }
    if (done) {
      break;
    }
    Cobjet *e = m_widgets[m_focus]->m_object;
    int fl = e->m_flags;
    short v;

    if (fl & 1) {
      v = 0;
    } else {
      v = *e->m_lods;
    }
    n++;
    if (m_widgets[m_focus]->m_flags & Widget::STATE_BITS &&
        (fl & 2 || v == -1)) {
      break;
    }
  }
  if (!done) {
    Widget **items;
    short cur;

    s->PlaySound(7, m_widgets[m_focus]->m_sounds[7]);
    f = 0;
    s->m_bindings->FindAction(m_widgets[start]->m_name, &f);
    if (f && f->m_fn) {
      f->m_fn(s, SceneAction::WHY_LEFT, m_widgets[start]);
    }
    if (start != m_focus) {
      m_widgets[start]->SelectInit(1);
    }
    cur = m_focus;
    m_focus = start;
    m_widgets[start]->ControlsLeave(x, this, -1);
    m_focus = cur;
    items = m_widgets;
    f = 0;
    s->m_bindings->FindAction(items[cur]->m_name, &f);
    if (f && f->m_fn) {
      f->m_fn(s, SceneAction::WHY_FOCUSED, m_widgets[m_focus]);
    }
    if (start != m_focus) {
      m_widgets[m_focus]->SelectInit(0);
    }
    m_widgets[m_focus]->ControlsFocus(x, this, -1, 0);
  }
  if (m_widgets[m_focus]->m_action == Widget::ACTION_STEP) {
    ((WidgetStepper *)m_widgets[m_focus])->Down(s, m_wrap);
  }
}

void WidgetList::Show(ScenePage *s, int a, int b, int c, int d, int e) {
  int i;

  if ((m_flags & 0x800) && !e) {
    return;
  }
  if (!c && d != -1) {
    m_focus = d;
  }
  for (i = 0; i < m_count; i++) {
    Widget *o;

    if (m_widgets[i]->m_action == Widget::ACTION_TEXT) {
      ((WidgetText *)m_widgets[i])
          ->Select(((WidgetText *)m_widgets[i])->m_saved, s->m_scene, 0);
    }
    o = m_widgets[i];
    if (o->m_action == Widget::ACTION_STEP) {
      SceneAction *f = 0;

      s->m_scene->m_bindings->FindAction(((WidgetStepper *)o)->m_fn, &f);
      if (f && f->m_fn) {
        f->m_fn(s->m_scene, SceneAction::WHY_STEPPED, o);
      }
    }
    if (i == m_focus && !b) {
      if (a == 0 || a == 3) {
        m_widgets[i]->SelectInit(0);
        m_widgets[i]->ControlsFocus(s, this, 0, 0);
      }
    } else if (a == 1 || a == 3) {
      short cur = m_focus;

      m_focus = i;
      m_widgets[i]->SelectInit(1);
      m_widgets[i]->ControlsLeave(s, this, 0);
      m_focus = cur;
    }
  }
  if (!e) {
    m_flags |= 0x800;
  }
}

void ScenePage::ShowSteppers(Scene *a) {
  int i;
  int j;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    for (j = 0; j < m_groups[i].m_count; j++) {
      if (m_groups[i].m_lists) {
        m_groups[i].m_lists[j].WidgetList::ShowSteppers(a);
      }
    }
  }
}

CobjetText *ScenePage::ObjectText(const char *name) {
  CobjetText *r = 0;

  if (name) {
    Cobjet *e = m_objects->Find(name, -1);

    if (e->m_flags & 0x40) {
      if (e->m_flags & 1) {
        r = ((Cobjet2dVFonts *)e)->m_text;
      } else {
        r = ((CobjetVFonts *)e)->m_text;
      }
    }
  }
  return r;
}

void ScenePage::RuleRotate(PageRule *d, Cobjet *x) {
  int v;

  if (this) {
    SceneList *l = FindList((char *)d->m_arg);
    int k = d->m_value->Eval();

    if (!(l->m_word & 0x3000000)) {
      v = l->m_words[k];
    } else {
      v = atoi(l->m_names[k]);
    }
  } else if (d->m_arg[0]) {
    v = atoi((char *)d->m_arg);
  } else {
    v = d->m_value->Eval();
  }
  v = (v << 12) / 360;
  if (d->m_sub == 9) {
    x->RotateX(v);
  } else if (d->m_sub == 10) {
    x->RotateY(v);
  } else {
    x->RotateZ(v);
  }
}

// An entry's picture: by the scene's bits 24-25, the one at 0x10 (flags f &
// 0x41) or at 0x58 (g, its flag 0x40), else unset. The caller takes both from
// the flags before its switch (the original's andi before the first case test;
// tested here as f & 0x40, it's four instructions short).
inline CobjetText *ScenePage::TextOf(Cobjet *e, u32 f, u32 g) {
  CobjetText *t;

  if ((int)(Bits() << 6) >> 30) {
    if (f & 0x41) {
      t = ((Cobjet2dVFonts *)e)->m_text;
    }
  } else if (g) {
    t = ((CobjetVFonts *)e)->m_text;
  }
  return t;
}

inline int *ScriptVars::Find(const char *name) {
  int *r = 0;
  int i;

  for (i = 0; i < m_count; i++) {
    if (m_slots[i].m_name && !stricmp(name, m_slots[i].m_name)) {
      r = &m_values[i];
      break;
    }
  }
  return r;
}

// The scene's rules for event a: each whose condition holds sets an entry's
// flags, picture or value, an object's fields, a variable, or starts a sequence
void ScenePage::RunRules(int a) {
  int i;

  if (m_rules) {
    for (i = 0; i < m_ruleCount; i++) {
      PageRule *d = &m_rules[i];

      if (d->m_phase != a || (d->m_cond && !d->m_cond->Eval())) {
        continue;
      }
      switch (d->m_kind) {
      case PageRule::KIND_VISIBILITY: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));

        switch (d->m_sub) {
        case 0:
          e->m_lods[0] = -1;
          e->m_flags =
              (e->m_flags | Cobjet::FLAG_SHOWN) & ~Cobjet::FLAG_NO_MODEL;
          break;
        case 3:
          e->m_flags &= ~Cobjet::FLAG_SHOWN;
          break;
        case 4:
          e->m_flags |= Cobjet::FLAG_SHOWN;
          break;
        case 5:
          if (m_rules[i].m_value->Eval()) {
            e->m_flags |= Cobjet::FLAG_SHOWN;
          } else {
            e->m_flags &= ~Cobjet::FLAG_SHOWN;
          }
          break;
        case 9:
          ((ScenePage *)0)->RuleRotate(d, e); // no page: its own value
          break;
        case 10:
          ((ScenePage *)0)->RuleRotate(d, e); // no page: its own value
          break;
        case 11:
          ((ScenePage *)0)->RuleRotate(d, e); // no page: its own value
          break;
        }
        break;
      }
      case PageRule::KIND_VISIBILITY_LIST: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));

        switch (d->m_sub) {
        case 0:
          FindList((char *)d->m_arg);
          d->m_value->Eval();
          e->m_lods[0] = -1;
          e->m_flags =
              (e->m_flags | Cobjet::FLAG_SHOWN) & ~Cobjet::FLAG_NO_MODEL;
          break;
        case 3:
          e->m_flags &= ~Cobjet::FLAG_SHOWN;
          break;
        case 4:
          e->m_flags |= Cobjet::FLAG_SHOWN;
          break;
        case 9:
        case 10:
        case 11:
          RuleRotate(d, e);
          break;
        }
        break;
      }
      case PageRule::KIND_SEQUENCE:
        if (d->m_sub == 1) {
          PageEvent *el = FindEventSeq((char *)d->m_arg);

          if (el) {
            el->m_seq->Start(el->m_cont, el->m_back, -1);
          }
        }
        break;
      case PageRule::KIND_SEQUENCE_LIST:
        if (d->m_sub == 1) {
          SceneList *l = FindList((char *)d->m_arg);
          PageEvent *el = FindEventSeq(l->m_names[d->m_value->Eval()]);

          if (el) {
            el->m_seq->Start(el->m_cont, el->m_back, -1);
          }
        }
        break;
      case PageRule::KIND_WIDGET_STATE: {
        Widget *o = FindWidget(d->m_object);

        switch (d->m_sub) {
        case 0:
          break;
        case 2: {
          int *p = m_scene->m_vars.Find((char *)d->m_arg);

          m_scene->m_vars.SlotOf(p)->m_set = 1;
          *p = o->Selected();
          break;
        }
        case 3:
          ((WidgetWord *)o)->m_state = 0;
          break;
        case 4:
          ((WidgetWord *)o)->m_state = Widget::STATE_PRESSABLE;
          break;
        case 6:
          ((WidgetWord *)o)->m_greyed = 1;
          break;
        case 7:
          ((WidgetWord *)o)->m_greyed = 0;
          break;
        case 8: {
          u32 w = (*(u32 *)o & 0xFFCFFFFF) |
                  ((m_rules[i].m_value->Eval() & 3) << 20);

          *(u32 *)o = w;
          if ((int)(this->Bits() << 6) >> 30) {
            if (o->m_object->m_flags & 0x41) {
              if ((int)(w << 10) >> 30) {
                ((Cobjet2dVFonts *)o->m_object)->m_colour = o->m_grey;
              } else {
                ((Cobjet2dVFonts *)o->m_object)->m_colour = 0xFFFFFF;
              }
            }
          } else if (o->m_object->m_flags & 0x40) {
            if ((int)(w << 10) >> 30) {
              ((CobjetVFonts *)o->m_object)->m_colour = o->m_grey;
            } else {
              ((CobjetVFonts *)o->m_object)->m_colour = 0xFFFFFF;
            }
          }
          break;
        }
        }
        break;
      }
      case PageRule::KIND_SCRIPT:
        d->m_value->Eval();
        break;
      case PageRule::KIND_MODEL: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));
        u32 f = e->m_flags;
        u32 g = f & 0x40;

        switch (d->m_sub) {
        case 0:
          TextOf(e, f, g)->m_model = d->m_argi;
          break;
        case 3:
          e->m_flags = f & ~2;
          break;
        case 4:
          e->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_MODEL_LIST: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));
        u32 f = e->m_flags;
        u32 g = f & 0x40;

        switch (d->m_sub) {
        case 0: {
          CobjetText *t = TextOf(e, f, g);
          SceneList *l = FindList((char *)d->m_arg);

          t->m_model = l->m_words[d->m_value->Eval()];
          break;
        }
        case 3:
          e->m_flags = f & ~2;
          break;
        case 4:
          e->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_TEXT: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));
        u32 f = e->m_flags;
        u32 g = f & 0x40;

        switch (d->m_sub) {
        case 0:
          TextOf(e, f, g)->m_letters = (char *)d->m_arg;
          break;
        case 3:
          e->m_flags = f & ~2;
          break;
        case 4:
          e->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_TEXT_LIST: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));
        u32 f = e->m_flags;
        u32 g = f & 0x40;

        switch (d->m_sub) {
        case 0: {
          CobjetText *t = TextOf(e, f, g);
          SceneList *l = FindList((char *)d->m_arg);

          t->m_letters = l->m_names[d->m_value->Eval()];
          break;
        }
        case 3:
          e->m_flags = f & ~2;
          break;
        case 4:
          e->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_VALUE: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));

        if (d->m_sub == 0) {
          ((CobjetVFonts *)e)->m_colour = d->m_value->Eval();
        }
        break;
      }
      case PageRule::KIND_VALUE_LIST: {
        Cobjet *e = m_objects->Find(d->m_object, strlen(d->m_object));

        if (d->m_sub == 0) {
          SceneList *l = FindList((char *)d->m_arg);

          ((CobjetVFonts *)e)->m_colour = l->m_words[d->m_value->Eval()];
        }
        break;
      }
      case PageRule::KIND_SPRITE:
        if (d->m_sub == 0) {
          SetSpriteNamed(d->m_object, d->m_argi);
        }
        break;
      case PageRule::KIND_SPRITE_LIST:
        if (d->m_sub == 0) {
          SceneList *l = FindList((char *)d->m_arg);

          SetSpriteNamed(d->m_object, l->m_words[d->m_value->Eval()]);
        }
        break;
      }
    }
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gScenePagesRodataPad __attribute__((section(".rodata"))) = 0;

void ScenePage::SetSprite(Cobjet *e, int id) {
  CobjetText *t;
  VrmChunk *b;

  if (e) {
    t = 0;
    if ((int)(this->Bits() << 6) >> 30) {
      if (e->m_flags & 0x41) {
        t = ((Cobjet2dVFonts *)e)->m_text;
      }
    } else if (e->m_flags & 0x40) {
      t = ((CobjetVFonts *)e)->m_text;
    }
    b = Vrm::FindChunk(id);
    if (b && b->m_tag == VRM_TAG_BLKS) {
      t->m_sprite = (int)(gVrmData + b->m_offset);
    }
  }
}

void ScenePage::SetSpriteNamed(const char *name, int id) {
  SetSprite(m_objects->Find(name, strlen(name)), id);
}

Widget *ScenePage::FindWidget(const char *name) {
  int i;
  int j;
  int k;
  Widget *r = 0;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (r) {
      break;
    }
    for (j = 0; j < m_groups[i].m_count; j++) {
      if (m_groups[i].m_lists) {
        WidgetList *t = &m_groups[i].m_lists[j];

        for (k = 0; k < t->m_count; k++) {
          if (!stricmp(t->m_widgets[k]->m_name, name)) {
            r = t->m_widgets[k];
            break;
          }
        }
      }
    }
  }
  return r;
}

int ScenePage::WidgetTextSelect(const char *name, int a, int b) {
  int r = 0;
  Widget *p = FindWidget(name);

  if (p && p->m_action == Widget::ACTION_TEXT) {
    int v = 0;

    if (!a) {
      v = -1;
    }
    ((WidgetText *)p)->Select(v, m_scene, this);
    if (b) {
      ((WidgetText *)p)->m_saved = v;
    }
    r = 1;
  }
  return r;
}

SceneList *ScenePage::FindList(const char *name) {
  SceneList *r = 0;
  SceneList *l;

  for (l = m_lists; l; l = l->m_next) {
    if (!stricmp(l->m_name, name)) {
      r = l;
      break;
    }
  }
  if (!r) {
    r = m_scene->FindList(name);
  }
  return r;
}

WidgetList *ScenePage::GroupShow(int g, int a, int b, int c, int d, int e) {
  WidgetList *p = GroupList(g, 0);
  int j;

  for (j = 0; j < m_groups[g].m_count; j++) {
    if (c) {
      m_groups[g].m_lists[j].m_focus = m_groups[g].m_lists[j].m_init.Eval();
    }
    if (m_groups[g].m_lists && p == &m_groups[g].m_lists[j]) {
      p->Show(this, a, b, c, d, e);
    }
  }
  return p;
}

void ScenePage::GroupsInit() {
  int i;
  int j;
  int k;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    m_groups[i].m_value = 0;
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *t = &m_groups[i].m_lists[j];

        if (t) {
          for (k = 0; k < t->m_count; k++) {
            short cur = t->m_focus;

            t->m_focus = k;
            t->m_widgets[k]->ControlsLeave(this, t, 0);
            t->m_focus = cur;
          }
        }
      }
    }
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *t = &m_groups[i].m_lists[j];
        int one = 1;
        int none = -1;

        if (t && (t->m_flags & 0x400)) {
          m_groups[i].m_value = j;
          t->m_focus = t->m_init.Eval();
          t->Show(this, 0, 0, one, none, 0);
        }
      }
    }
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    GroupShow(i, 0, 0, 1, -1, 0);
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *t = &m_groups[i].m_lists[j];

        if (t) {
          t->m_flags &= ~0x800;
        }
      }
    }
  }
}

WidgetList *ScenePage::GroupList(int g, int a) {
  WidgetList *r = 0;
  int k = (int)(this->Bits() << 2) >> 30;
  int i;
  int j;

  a--;
  if (!k) {
    a = -1;
  }
  if (a >= 0) {
    g += a * 3;
  }
  if (m_groups[g].m_lists) {
    if (m_groups[g].m_value >= 0) {
      for (i = 0; i < (k + 1) * 3; i++) {
        int any;
        int same;

        if (i == g) {
          continue;
        }
        any = 0;
        same = 0;
        if (m_groups[i].m_lists && m_groups[i].m_value >= 0) {
          for (j = 0; j < m_groups[g].m_count; j++) {
            if (m_groups[g].m_lists[j].m_forFocus != -1 &&
                m_groups[g].m_lists[j].m_forValue == m_groups[i].m_value) {
              any = 1;
              if (m_groups[g].m_lists[j].m_forFocus ==
                  m_groups[i]
                      .m_lists[m_groups[g].m_lists[j].m_forValue]
                      .m_focus) {
                same = 1;
                break;
              }
            }
          }
        }
        if (!any) {
          r = &m_groups[g].m_lists[m_groups[g].m_value];
        } else if (same) {
          r = &m_groups[g].m_lists[j];
        }
      }
    }
  }
  return r;
}

PageEvent *ScenePage::FindEvent(int kind, const s8 *name) {
  PageEvent *r = 0;
  int i;

  if (name) {
    if (kind != PageEvent::TYPE_LIST) {
      if (!name[0]) {
        for (i = 0; i < m_eventCount; i++) {
          if (!m_events[i].m_name[0] && m_events[i].m_type == kind &&
              m_events[i].m_cond && m_events[i].m_cond->Eval()) {
            r = &m_events[i];
            break;
          }
        }
      }
      if (!r) {
        for (i = 0; i < m_eventCount; i++) {
          if (!stricmp((char *)m_events[i].m_name, (const char *)name) &&
              m_events[i].m_type == kind) {
            r = &m_events[i];
            break;
          }
        }
      }
    } else {
      r = FindEventSeq((const char *)name);
    }
  }
  return r;
}

PageEvent *ScenePage::FindEventSeq(const char *name) {
  int i;
  PageEvent *r = 0;

  for (i = 0; i < m_eventCount; i++) {
    if (m_events[i].m_seq && !stricmp(m_events[i].m_seq->Get(), name)) {
      r = &m_events[i];
      break;
    }
  }
  return r;
}

void Scene::SetupEnd() {}

void Scene::Init(SceneKeys *keys, SceneBindings *b, int *src, unsigned int size,
                 int reuse) {
  m_keys = keys;
  m_bindings = b;
  m_sharedSrc = src;
  SetState(src, size, 0, reuse, 0);
  m_frustum = new Frustum;
  m_frustum->Setup(0, 0, m_fog, m_fog, 0, 0x50, 0, 0, 0, 0);
}

void Scene::Begin(int *src, unsigned int size, int c) {
  int i;

  if (src) {
    SetState(src, size, (u32)-1, 1, 1);
  }
  if (c) {
    for (i = 0; i < m_startCount; i++) {
      if (m_starts[i].m_cond->Eval()) {
        m_page = m_starts[i].m_page;
        // memcpy called as void, as Scene::Begin was built (its result unused)
        ((void (*)(void *, const void *, size_t))memcpy)(
            m_history, m_starts[i].m_history, m_starts[i].m_depth * 4 - 1);
        m_depth = m_starts[i].m_depth - 1;
        return;
      }
    }
  }
}

/* The old chunk_21, from Scene::SetState. */
/* A scene (chunk_23's named object with its items): the items' history,
 * found by name, and its buffers (docs/matching/issue-22-langimg-chunk21.md).
 */

extern char gCurALSelectName[], gCurALUnSelectName[];
extern char gPageCallerFormat[];

extern char gCamMotionName[];
extern int gSceneOverlayOn;
extern int gBlinkTime;

void Scene::SetState(int *src, unsigned int size, unsigned int size2, int reuse,
                     int copy) {
  int n;

  if (size2 != (u32)-1 && !reuse) {
    m_localWords = size2 >> 2;
  }
  m_sharedWords = size >> 2;
  n = m_sharedWords + m_localWords + 2;
  if (!reuse) {
    m_varBuf = new u8[n * 4];
    memset(m_varBuf, 0, (m_sharedWords + m_localWords + 2) * 4);
    m_varSaved = new u8[n * 4];
    memset(m_varSaved, 0, (m_sharedWords + m_localWords + 2) * 4);
  }
  m_shared = (int *)(m_varBuf + (m_localWords + 2) * 4);
  if (!reuse || copy) {
    memcpy(m_shared, src, m_sharedWords * 4);
  }
  memcpy(m_varSaved + ((m_localWords + 2) << 2), m_shared, m_sharedWords << 2);
}

void Scene::Free(int a, int copy) {
  if (!(m_flags & FLAG_FREED)) {
    m_flags |= FLAG_FREED;
    if (copy) {
      SaveState();
    }
    if (m_colours) {
      delete[] m_colours;
      m_colours = 0;
    }
    if (m_frustum) {
      delete m_frustum;
      m_frustum = 0;
    }
  }
}

void Scene::SaveState() { memcpy(m_sharedSrc, m_shared, m_sharedWords * 4); }

SceneList *Scene::FindList(const char *name) {
  SceneList *r = 0;
  SceneList *l;

  for (l = m_lists; l; l = l->m_next) {
    if (!stricmp(l->m_name, name)) {
      r = l;
      break;
    }
  }
  return r;
}

// The file's data, each piece before the first function that reads it. The
// strings are named: Scene::Frame reads "" and "NULL" twice each, and the data
// has them once (the file's literals aren't merged). The extern declarations
// above come first, so GCC doesn't take the short ones for small data.
int gSceneOverlayOn = 1;
char gCamMotionName[] = "CamMotion";

void Scene::Draw(int state) {
  Display *ot;

  if (m_flags & FLAG_FREED) {
    return;
  }
  ot = gDisplayTable.GetDisplay(state);
  if (ot) {
    Screen *cam = (Screen *)gDisplay->SelectScreen(m_screen);
    Camera *v = cam->m_camera;
    ScenePage *it;

    if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
      it = m_prev;
    } else {
      it = m_page;
    }
    if (it && v) {
      CobjetCameraMotion *p =
          (CobjetCameraMotion *)it->m_objects->Find(gCamMotionName, 9);
      Cobjet *q;
      CobjetList *l;
      Vector3 *fp;
      int d;

      m_frustum->SetLens(&cam->m_lens);
      q = p;
      m_frustum->SetView(m_fog << 12, p->m_lensAngle * 326 / 4096, 0x800, 0);
      cam->UpdateLens();
      if (p->m_matp) {
        Vector3 t;

        v->m_matrix = *p->m_matp;
        {
          Matrix *mp = p->m_matp;
          int x = mp->t[0];
          int y = mp->t[1];
          int z = mp->t[2];

          t.vx = x;
          t.vy = y;
          t.vz = z;
        }
        fp = &v->m_pos;
        fp->Set(t);
      } else {
        SVector r;
        Vector3 t;

        q->GetAngles(&r);
        v->m_matrix.RotationYXZ(&r);
        t = (q)->m_pos;
        fp = &v->m_pos;
        fp->Set(t);
      }
      v->SetView();
      v->SetLook();
      {
        Matrix m = v->m_inverse;

        ((Vector3 *)m.t)->Set(v->m_pos);
        m_frustum->Transform(&m);
      }
      if (it->m_onDraw) {
        it->m_onDraw(this);
      }
      gDisplay->SelectScreen(m_screen);
      l = it->m_objects;
      d = it->m_flat;
      if (d) {
        int n = (l)->m_count;
        Cobjet **o = (l)->m_items;

        if (n > 0) {
          do {
            if (*o && ((*o)->m_flags & 0x41)) {
              ((Cobjet2dVFonts *)*o)->Draw();
            }
            n--;
            o++;
          } while (n);
        }
      }
      if ((m_page)->m_fog >= 0) {
        int n = (l)->m_count;
        Cobjet **oo = (l)->m_items;

        if (n > 0) {
          do {
            Cobjet *o = *oo;

            if (o && !(o->m_flags & 1)) {
              Model *e = o->GetModel();

              if (e) {
                ModelMesh *m = e->m_mesh;

                if (m) {
                  Vector3 pos = o->m_pos;
                  int depth;

                  if (!m_frustum->Frustum::Contains(&pos, m->m_radius,
                                                    m_fog << 12, &depth)) {
                    o->m_flags &= ~0x10;
                    goto next;
                  }
                }
                o->m_flags |= 0x10;
              }
            }
          next:
            n--;
            oo++;
          } while (n);
        }
      } else {
        l->SetFlags(0x10, 0, 0, 0x10000);
      }
      l->Draw(0, (l)->m_count);
      if (it->m_onEndDraw) {
        it->m_onEndDraw(this);
      }
      if (m_overlay && gSceneOverlayOn && m_overlay->m_count) {
        m_overlay->SetFlags(0x10, 0, 0, 0x10000);
        m_overlay->Draw(0, m_overlay->m_count);
      }
    }
  }
  m_layer.Draw();
  ot->SelectScreen(0);
  DrawButtons();
  gBlinkTime += gTimer.m_elapsed;
}

/* The colour zone off (0), set from the table (1) or fading (2, 3). */
void Scene::SetLayer(int mode, SceneLayerSet *p) {
  SceneLayer *k;

  switch (mode) {
  case SceneLayer::MODE_OFF:
    m_layer.m_mode = SceneLayer::MODE_OFF;
    break;
  case SceneLayer::MODE_TILES:
    if (m_colours) {
      int a = 0;
      int b = 0;
      int c = 0;
      int d = 0;

      if (p->m_colour0 >= 0 && p->m_colour0 < m_colourCount) {
        a = m_colours[p->m_colour0];
      }
      if (p->m_colour1 >= 0 && p->m_colour1 < m_colourCount) {
        b = m_colours[p->m_colour1];
      }
      if (p->m_colour2 >= 0 && p->m_colour2 < m_colourCount) {
        c = m_colours[p->m_colour2];
      }
      if (p->m_colour3 >= 0 && p->m_colour3 < m_colourCount) {
        d = m_colours[p->m_colour3];
      }
      k = &m_layer;
      k->SetTiles(a, b, c, d);
      {
        int x = p->m_speedX;
        int y = p->m_speedY;

        k->m_speedX = x;
        k->m_speedY = y;
      }
    }
    break;
  case SceneLayer::MODE_COLOURS:
  case SceneLayer::MODE_COLOURS_UNDRAWN: {
    int v[4];

    v[0] = p->m_colour0;
    v[1] = p->m_colour1;
    v[2] = p->m_colour2;
    v[3] = p->m_colour3;
    k = &m_layer;
    k->SetColours(mode, &v[0], &v[1], &v[2], &v[3]);
    {
      int a = p->m_speedX;
      int b = p->m_speedY;

      k->m_speedX = a;
      k->m_speedY = b;
      {
        int x = p->m_cellW;
        int y = p->m_cellH;

        k->m_cellW = x;
        k->m_cellH = y;
      }
    }
    break;
  }
  }
}
// and item in each other's registers.
extern int
    gSceneKeyTaken[2]; // by player: its press or back key handled this frame
extern char gLightMotionName[];   // "LightMotion"
extern char gHookCloseFormat[];   // "%sCLOSE"
extern s8 gEmptyName[];           // ""
extern char gNullSeqName[];       // "NULL"
extern char gHookPreOpenFormat[]; // "%sPREOPEN"
extern char gHookOpenFormat[];    // "%sOPEN"
extern char gHookStartFormat[];   // "%sSTART"

inline void SceneBindings::FindHook(const char *name, SceneHook **out) {
  int i;

  for (i = 0; i < m_hookCount; i++) {
    if (!stricmp(m_hooks[i].m_name, name)) {
      *out = &m_hooks[i];
      break;
    }
  }
}

// A hook's name: an item's and its step's (in the inline's frame, used by the
// statements after; returned through a copy, as -Wall warns about returning the
// array's own address)
static inline char *HookName(const char *fmt, const char *item) {
  char name[0x40];
  char *p = name;

  sprintf(name, fmt, item);
  return p;
}

// The scene's frame: the light's motion, then the items' change (close the
// next, open the current, start it) and the current item's hooks and sequences
int gSceneKeyTaken[2] = {0, 0};
char gLightMotionName[] = "LightMotion";
char gHookCloseFormat[] = "%sCLOSE";
s8 gEmptyName[] = "";
char gNullSeqName[] = "NULL";
char gHookPreOpenFormat[] = "%sPREOPEN";
char gHookOpenFormat[] = "%sOPEN";
char gHookStartFormat[] = "%sSTART";

void Scene::Frame() {
  ScenePage *it;
  SceneLayer *k;
  ScenePage *cur;
  int started;
  int opened;

  if (m_flags & FLAG_FREED) {
    return;
  }
  if (m_state == STATE_CLOSING) {
    it = this->m_prev;
  } else {
    it = this->m_page;
  }
  if (m_state == STATE_SHOWN) {
    m_page->RunRules(PageRule::PHASE_FRAME);
  }
  m_page->ScenePage::ShowSteppers(this);
  gSceneKeyTaken[0] = 0;
  gSceneKeyTaken[1] = 0;
  if (*m_sharedSrc != *m_shared) {
    *m_sharedSrc = *m_shared;
  }
  k = &m_layer;
  k->SceneLayer::Update();
  Font::BlinkUpdate();
  switch (m_state) {
  case STATE_SHOWN:
  case STATE_TYPING:
    if (m_page == m_prev) {
      m_state = it->m_state;
    }
    break;
  case STATE_LEFT:
  case STATE_TIMED_OUT:
    break;
  }
  if (m_timeLimit != -1) {
    if (m_inputEvents == 0) {
      m_time += gTimer.m_elapsed;
    } else {
      m_time = 0;
    }
    if (m_time > m_timeLimit) {
      m_flags |= FLAG_TIMED_OUT;
    }
  }
  if (m_light != -1) {
    Cobjet *e = it->m_objects->Find(gLightMotionName, 11);
    Vector3 p;

    {
      int i = m_light;

      gEnvMap.m_index = i;
      gEnvMap.m_texture = (VrmTexture *)Vrm::s_table[i];
    }
    p = e->m_pos;
    gEnvMap.m_light.Set(p);
  }
  cur = m_page;
  if (cur != m_prev || (m_flags & (FLAG_TIMED_OUT | FLAG_LEAVE))) {
    switch (m_state) {
    case STATE_SHOWN: {
      m_state = STATE_CLOSING;
      cur->RunRules(PageRule::PHASE_CHANGE);
      started = 0;
      if (m_prev) {
        int kind;
        const s8 *name;
        PageEvent *el;

        ((&this->m_prev->m_seqs)->Find(this->m_prev->m_name))->ResetLinks(-1);
        char n[0x40];
        SceneHook *h;

        sprintf(n, gHookCloseFormat, this->m_prev->m_name);
        h = 0;
        m_bindings->FindHook(n, &h);
        if (h && h->m_fn) {
          h->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
        if ((m_flags & FLAG_BACK_ONE) == 0) {
          kind = PageEvent::TYPE_CLOSE_FORWARD;
          name = this->m_prev->m_caller;
        } else {
          kind = PageEvent::TYPE_CLOSE_BACK;
          name = this->m_prev->m_caller;
        }
        el = m_prev->FindEvent(kind, name);
        if (!el) {
          el = m_prev->FindEvent(kind, gEmptyName);
        }
        m_flags &= ~FLAG_OPEN_SEQ;
        if (el && stricmp(el->m_seq->Get(), gNullSeqName)) {
          (&this->m_prev->m_seqs)->Start(el->m_seq, el->m_cont, el->m_back, -1);
          started = 1;
          el->m_seq->Step();
          m_flags |= FLAG_OPEN_SEQ;
        }
        if ((u32)(this->m_prev->m_layer - 2) < 2 && el) {
          int a, b, c, d;

          k->m_fadeTime = el->m_seq->m_duration;
          k->m_fade = 0;
          a = this->m_prev->m_layerSet->m_colour0;
          b = this->m_prev->m_layerSet->m_colour1;
          c = this->m_prev->m_layerSet->m_colour2;
          d = this->m_prev->m_layerSet->m_colour3;
          k->FadeTo(&a, &b, &c, &d);
        }
        if (m_prev && !m_prev->Layer()) {
          SetLayer(0, this->m_prev->m_layerSet);
        }
        m_page->RunRules(PageRule::PHASE_CLOSING);
        if ((m_flags & FLAG_BACK_ONE) == 0) {
          m_page->RunRules(PageRule::PHASE_CLOSING_FORWARD);
        } else {
          m_page->RunRules(PageRule::PHASE_CLOSING_BACK);
        }
        if (started) {
          break;
        }
      } else {
        SetLayer(0, 0);
      }
    }
    case STATE_CLOSING: {
      PageEvent *el;
      SceneHook *h;

      if (m_prev && this->m_prev->m_seqs.m_results) {
        break;
      }
      opened = 0;
      if (this->m_page->m_fog) {
        m_fog = this->m_page->m_fog;
      } else {
        m_fog = 0xBE;
      }
      m_state = STATE_OPENING;
      if (!(m_flags & FLAG_LEAVE)) {
        m_page->GroupsInit();
      }
      if (m_prev && this->m_prev->m_seqName) {
        Seq *q = m_seqs.Find(this->m_prev->m_seqName);

        q->TurnLinks(1, -1);
        q->FlagObjects(0x180000, 0);
      }
      CobjetAngles::Clear();
      {
        char *n = HookName(gHookPreOpenFormat, this->m_page->m_name);

        h = 0;
        m_bindings->FindHook(n, &h);
        if (h && h->m_fn) {
          h->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
      }
      if (this->m_page->m_seqName) {
        m_seqs.StartNamed(this->m_page->m_seqName, 0, 0, -1);
      }
      el = 0;
      if (!(m_flags & FLAG_LEAVE)) {
        const s8 *name = 0;
        int kind;

        if ((m_flags & FLAG_BACK_ONE) == 0) {
          kind = PageEvent::TYPE_OPEN_FORWARD;
          if (m_prev) {
            name = this->m_prev->m_caller;
          }
        } else {
          kind = PageEvent::TYPE_OPEN_BACK;
          name = this->m_page->m_caller;
        }
        if (m_page) {
          el = m_page->FindEvent(kind, name);
        }
        if (!el) {
          el = m_page->FindEvent(kind, gEmptyName);
        }
        m_flags &= ~FLAG_OPEN_SEQ;
        if (el && stricmp(el->m_seq->Get(), gNullSeqName)) {
          (&this->m_page->m_seqs)->Start(el->m_seq, el->m_cont, el->m_back, -1);
          opened = 1;
          el->m_seq->Step();
          m_flags |= FLAG_OPEN_SEQ;
        }
      }
      m_page->RunRules(PageRule::PHASE_OPENING);
      // The layer's mode SceneLayer::MODE_COLOURS or MODE_COLOURS_UNDRAWN
      // (the two compares, or a range test, build differently)
      if (m_page && (u32)(this->m_page->m_layer - 2) < 2 && el) {
        int a, b, c, d;

        k->m_fadeTime = el->m_seq->m_duration;
        k->m_fade = 0;
        a = this->m_page->m_layerSet->m_colour0;
        b = this->m_page->m_layerSet->m_colour1;
        c = this->m_page->m_layerSet->m_colour2;
        d = this->m_page->m_layerSet->m_colour3;
        k->FadeTo(&a, &b, &c, &d);
      }
      if (!m_page->Layer()) {
        SetLayer(SceneLayer::MODE_OFF, this->m_page->m_layerSet);
      }
      if ((m_flags & FLAG_BACK_ONE) == 0) {
        m_page->RunRules(PageRule::PHASE_OPENING_FORWARD);
      } else {
        m_page->RunRules(PageRule::PHASE_OPENING_BACK);
      }
      {
        char *n = HookName(gHookOpenFormat, this->m_page->m_name);

        h = 0;
        m_bindings->FindHook(n, &h);
        if (h && h->m_fn) {
          h->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
      }
      if (opened) {
        break;
      }
    }
    case STATE_OPENING:
      if (!this->m_page->m_seqs.m_results) {
        m_state = STATE_OPEN_DONE;
      }
      break;
    case STATE_OPENED:
      m_prev = cur;
      if (m_flags & FLAG_LEAVE) {
        m_state = STATE_LEFT;
      } else if (m_flags & FLAG_TIMED_OUT) {
        m_state = STATE_TIMED_OUT;
      } else {
        m_state = STATE_SHOWN;
      }
      SetLayer(this->m_page->m_layer, this->m_page->m_layerSet);
      (&this->m_page->m_seqs)
          ->Start((&this->m_page->m_seqs)->Find(this->m_page->m_name), 1, 0,
                  -1);
      if ((m_flags & FLAG_BACK_ONE) == 0) {
        PushHistory();
        memcpy(m_varSaved, m_varBuf, (m_sharedWords + m_localWords + 2) * 4);
      } else {
        memcpy(m_varBuf, m_varSaved, (m_sharedWords + m_localWords + 2) * 4);
      }
      m_flags = (m_flags & ~FLAG_NO_BACK) | (this->m_page->m_noBack << 9);
      {
        char *n = HookName(gHookStartFormat, this->m_page->m_name);
        SceneHook *h;

        h = 0;
        m_bindings->FindHook(n, &h);
        if (h && h->m_fn) {
          h->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
      }
      m_flags &= ~FLAG_TIMED_OUT;
      m_flags &= ~FLAG_LEAVE;
      m_flags &= ~FLAG_BACK_JUMP;
      m_flags &= ~FLAG_BACK_ONE;
      break;
    }
  }
  {
    ScenePage *t;

    if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
      t = this->m_prev;
    } else {
      t = this->m_page;
    }
    if (t && t->m_onHandle) {
      t->m_onHandle(this);
    }
  }
  if (m_state == STATE_CLOSING) {
    it = this->m_prev;
  } else {
    it = this->m_page;
  }
  if (it) {
    it->m_seqs.Step();
  }
  m_seqs.Step();
}

ScenePage *Scene::FindPage(const char *name) {
  int i = 0;
  ScenePage *it = m_pages;

  do {
    if (!stricmp(it->m_name, name)) {
      return it;
    }
    i++;
    it++;
  } while (i < m_pageCount);
  return 0;
}

/* An item made current by name; two names go back instead. */
char gEndMenuName[] = "EndMenu"; // chunk_23's too
char gGoBackName[] = "GoBack";

ScenePage *Scene::OpenPage(const char *name, int dec) {
  ScenePage *r = 0;

  if (!stricmp(name, gEndMenuName)) {
    m_flags |= FLAG_LEAVE;
  } else if (!stricmp(name, gGoBackName)) {
    Back(1);
  } else {
    r = FindPage(name);
    if (dec) {
      m_depth--;
    }
    if (r) {
      PlaySound(4, m_pageSound);
      m_pageSound = -1;
      m_page = r;
    }
  }
  return r;
}

ScenePage *Scene::SetPage(ScenePage *it, int dec) {
  if (dec) {
    m_depth--;
  }
  m_page = it;
  return it;
}

/* Back n items in the history. */
void Scene::Back(int n) {
  if (!(m_flags & FLAG_BACK_JUMP)) {
    PlaySound(6, m_backSound);
    m_backSound = -1;
    m_depth -= n;
    if (m_depth > 0) {
      m_page = m_history[m_depth - 1];
      m_flags = (m_flags & ~FLAG_BACK_ONE) | FLAG_BACK_JUMP;
    } else {
      m_depth = 1;
    }
  }
}

void Scene::ClearHistory() { m_depth = 0; }

/* The current item kept in the history. */
void Scene::PushHistory() {
  if (!(m_flags & FLAG_BACK_JUMP) && m_depth < m_pageCount + 1) {
    m_history[m_depth++] = m_page;
  }
}

/* Back one item. */
void Scene::BackOne() {
  if (m_flags & FLAG_BACK_ONE) {
    return;
  }
  if (--m_depth > 0) {
    m_page = m_history[m_depth - 1];
    m_flags = (m_flags | FLAG_BACK_ONE) & ~FLAG_BACK_JUMP;
  } else {
    m_depth = 1;
  }
}

// The value named name, or 0
char gCurALSelectName[] = "_CurALSelect";
char gCurALUnSelectName[] = "_CurALUnSelect";
char gPageCallerFormat[] = "%s@%s";

void Scene::Press(WidgetList *e) {
  ScenePage *cur;
  Widget *m;
  int *p;
  int i;

  if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
    cur = m_prev;
  } else {
    cur = m_page;
  }
  Loading::SetStartPhase(2);
  if (!e || !e->m_count) {
    return;
  }
  m = e->m_widgets[e->m_focus];
  if ((m->m_flags & Widget::STATE_BITS) != Widget::STATE_PRESSABLE) {
    return;
  }
  m_pageSound = m->m_sounds[4];
  m_backSound = m->m_sounds[6];
  m->ControlsPress(cur, e, 1);
  p = m_vars.Find(gCurALSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = m->Selected();
  p = m_vars.Find(gCurALUnSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = m->Unselected();
  m_flags &= ~FLAG_PAGE_ASKED;
  if (m->m_scripts) {
    for (i = 0; i < m->m_scriptCount; i++) {
      m->m_scripts[i].Eval();
    }
  }
  {
    SceneAction *h = 0;

    m_bindings->FindAction(m->m_name, &h);
    if (h && h->m_fn) {
      h->m_fn(this, SceneAction::WHY_PRESSED, m);
    }
  }
  if (m->m_action != Widget::ACTION_SCRIPTS &&
      m->m_action != Widget::ACTION_STEP) {
    PlaySound(2, m->m_sounds[2]);
  }
  switch (m->m_action) {
  case Widget::ACTION_PAGE:
    if (!cur->m_callerFromList) {
      strcpy((char *)cur->m_caller, m->m_name);
    } else {
      strcpy((char *)cur->m_caller, m->SelectedName(cur));
    }
    if (((WidgetPage *)m)->m_suffix) {
      char buf[0x40];

      for (i = 0; (u32)i < strlen((char *)cur->m_caller); i++) {
        if (cur->m_caller[i] == '_') {
          break;
        }
      }
      sprintf(buf, gPageCallerFormat, ((WidgetPage *)m)->m_page,
              cur->m_caller + i + 1);
      OpenPage(buf, ((WidgetPage *)m)->m_replace);
    } else {
      OpenPage(((WidgetPage *)m)->m_page, ((WidgetPage *)m)->m_replace);
    }
    break;
  case Widget::ACTION_SET:
    cur->GroupShow(((WidgetSet *)m)->m_shownGroup, 1, 0, 1, -1, 1);
    cur->RunRules(PageRule::PHASE_LIST_CHANGED);
    cur->m_groups[((WidgetSet *)m)->m_groupIndex].m_value =
        ((WidgetSet *)m)->m_groupIndex;
    cur->GroupShow(((WidgetSet *)m)->m_shownGroup, 0, 0, 1, -1, 1);
    PlaySound(5, m->m_sounds[5]);
    break;
  case Widget::ACTION_BACK:
    Back(((WidgetBack *)m)->m_count);
    break;
  case Widget::ACTION_LEAVE:
    m_flags |= FLAG_LEAVE;
    break;
  }
}

void Scene::BackKey(WidgetList *e) {
  ScenePage *cur;
  Widget *m;
  int *p;

  if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
    cur = m_prev;
  } else {
    cur = m_page;
  }
  if (!e || !e->m_count || !(m = e->m_widgets[e->m_focus])) {
    return;
  }
  if (m_depth >= 2) {
    PlaySound(3, m->m_sounds[3]);
  }
  p = m_vars.Find(gCurALSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = m->Selected();
  p = m_vars.Find(gCurALUnSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = m->Unselected();
  switch (m->m_action) {
  case Widget::ACTION_SCRIPTS:
  case Widget::ACTION_PAGE:
  case Widget::ACTION_BACK:
  case Widget::ACTION_LEAVE:
    BackOne();
    if (!cur->m_callerFromList) {
      strcpy((char *)cur->m_caller, m->m_name);
    } else {
      strcpy((char *)cur->m_caller, m->SelectedName(cur));
    }
    break;
  case Widget::ACTION_SET:
    break;
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gSceneRodataPad __attribute__((section(".rodata"))) = 0;

/* The old chunk_22, from Scene::Disp, to the scene's records (chunk_22b,
 * -fno-gcse) (docs/matching/issue-23-langimg-chunk22.md). */
extern int gSceneKeyTakenUnsized[] asm(
    "gSceneKeyTaken"); // gSceneKeyTaken without its size, not small data:
                       // Scene::KeyClear builds its address with lui

int Scene::Disp(Scene *g) {
  if (g) {
    ScenePage *v;

    if (g->m_state == Scene::STATE_CLOSING ||
        g->m_state == Scene::STATE_OPEN_DONE) {
      v = g->m_prev;
    } else {
      v = g->m_page;
    }
    if (v && v->m_onDisp) {
      v->m_onDisp(g);
    }
  }
  return 1;
}

/* An entry of a named list, by number. */
int Scene::ScriptPageDLInt(void *ctx, int *sp, int) {
  Scene *g = (Scene *)ctx;
  int r = 0;
  ScenePage *v;
  int i;
  char buf[24];
  SceneList *it;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  i = sp[-1];
  sprintf(buf, "TabInt%02d", sp[-2]);
  it = v->FindList(buf);
  if (it) {
    r = it->m_words[i];
  }
  return r;
}

int Scene::ScriptIf(void *, int *sp, int) { return sp[-3] ? sp[-2] : sp[-1]; }

// Read twice, stored once: a named string, not two literals, defined after
// its readers (with -G1024, defined before them, its 9 bytes would make it
// small data to them and its address one la; the original's lui is apart)
extern char gPageListName[];

int Scene::ScriptChangePage(void *ctx, int *sp, int) {
  Scene *g = (Scene *)ctx;
  ScenePage *v;
  int f;
  int a;
  int i;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  f = g->m_flags;
  a = sp[-2];
  i = sp[-1];
  if (!(f & Scene::FLAG_PAGE_ASKED) && a) {
    g->m_flags = f | Scene::FLAG_PAGE_ASKED;
    if (i == -1) {
      g->m_flags = f | (Scene::FLAG_PAGE_ASKED | Scene::FLAG_LEAVE);
    } else {
      SceneList *it = v->FindList(gPageListName);

      if (it) {
        g->OpenPage(it->m_names[i], 0);
      }
    }
  }
  return 0;
}

int Scene::ScriptCondChangePage(void *ctx, int *sp, int) {
  Scene *g = (Scene *)ctx;
  ScenePage *v;
  int f;
  int c;
  int i;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  f = g->m_flags;
  c = sp[-3];
  if (!(f & Scene::FLAG_PAGE_ASKED)) {
    g->m_flags = f | Scene::FLAG_PAGE_ASKED;
    if (c) {
      i = sp[-2];
    } else {
      i = sp[-1];
    }
    if (i == -1) {
      g->m_flags |= Scene::FLAG_LEAVE;
    } else {
      SceneList *it = v->FindList(gPageListName);

      if (it) {
        g->OpenPage(it->m_names[i], 0);
      }
    }
  }
  return 0;
}

char gPageListName[] = "PAGELIST";

int Scene::ScriptGoBackPage(void *ctx, int *sp, int) {
  Scene *g = (Scene *)ctx;
  int f = g->m_flags;
  int r = sp[-1];

  if (!(f & Scene::FLAG_PAGE_ASKED) && r) {
    g->m_flags = f | Scene::FLAG_PAGE_ASKED;
    g->Back(1);
  }
  return r;
}

int Scene::ScriptEndMenu(void *ctx, int *sp, int) {
  Scene *g = (Scene *)ctx;
  int r = sp[-1];
  int f = g->m_flags;

  if (!(f & Scene::FLAG_PAGE_ASKED) && r) {
    g->m_flags = f | (Scene::FLAG_PAGE_ASKED | Scene::FLAG_LEAVE);
  }
  return r;
}

int Scene::ScriptPlaySnd(void *ctx, int *sp, int) {
  Scene *g = (Scene *)ctx;
  int r = sp[-2];

  if (r) {
    g->PlaySound(-1, g->m_sounds[sp[-1]]);
  }
  return r;
}

int Scene::ScriptCondPlaySnd(void *ctx, int *sp, int) {
  Scene *g = (Scene *)ctx;
  int r = sp[-3];

  if (r) {
    g->PlaySound(-1, g->m_sounds[sp[-2]]);
  } else {
    g->PlaySound(-1, g->m_sounds[sp[-1]]);
  }
  return r;
}

void Scene::KeyClear(Ev *ev, CModule *module, ScenePlayer *p) {
  int i = p->m_bit;

  // A workaround (docs/decomp.md, "Loop-note workarounds"): the load before the
  // table's address, as the original's, behind an empty do-while (0)'s loop
  // notes
  do {
  } while (0);
  gSceneKeyTakenUnsized[i - 1] = 0;
}

/* Once per player (gSceneKeyTaken): with the key 0xFF in mode 5, the view's
 * three entries' letters stepped up; in mode 0, the entries whose number
 * is the key started. */
void Scene::KeyPress(Ev *ev, CModule *module, ScenePlayer *c) {
  ScenePlayer *cc = c;
  Scene *g = cc->m_scene;
  ScenePage *v;
  int i;
  int f;
  int k;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  i = 0;
  if (gSceneKeyTaken[cc->m_bit - 1]) {
    return;
  }
  f = g->m_flags;
  k = ev->val;
  if (f & Scene::FLAG_WAIT_RELEASE) {
    if (k) {
      return;
    }
    g->m_flags = f & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (g->m_state == Scene::STATE_TYPING && k == 0xFF) {
    for (; i < 3; i++) {
      WidgetList *o = v->GroupList(i, cc->m_bit);

      if (o) {
        if (!(o->m_key.m_players & cc->m_bit)) {
          return;
        }
        o->TextNext(g);
      }
    }
  } else {
    if (g->m_state != Scene::STATE_SHOWN) {
      return;
    }
    for (i = 0; i < 3; i++) {
      WidgetList *o = v->GroupList(i, cc->m_bit);

      if (o) {
        if (!(o->m_key.m_players & cc->m_bit)) {
          return;
        }
        if (k == (int)o->m_key.m_key) {
          g->Press(o);
        }
      }
    }
  }
  g->SetButtonImage();
  gSceneKeyTaken[cc->m_bit - 1] = 1;
}

/* As Scene::KeyPress, unless the flag 0x200 is set: the letters stepped
 * down, or Scene::BackKey for each entry and again for those whose number
 * (0xFE for 0xFF) is the key. */
void Scene::KeyBack(Ev *ev, CModule *module, ScenePlayer *c) {
  Scene *g = c->m_scene;
  ScenePage *v;
  int i;
  int f;
  int k;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  i = 0;
  f = g->m_flags;
  k = ev->val;
  if (f & Scene::FLAG_NO_BACK) {
    return;
  }
  if (gSceneKeyTaken[c->m_bit - 1]) {
    return;
  }
  if (f & Scene::FLAG_WAIT_RELEASE) {
    if (k) {
      return;
    }
    g->m_flags = f & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (g->m_state == Scene::STATE_TYPING && k == 0xFF) {
    for (; i < 3; i++) {
      WidgetList *o = v->GroupList(i, c->m_bit);

      if (o) {
        if (!(o->m_key.m_players & c->m_bit)) {
          return;
        }
        o->TextPrev(g);
      }
    }
  } else {
    if (g->m_state != Scene::STATE_SHOWN) {
      return;
    }
    for (i = 0; i < 3; i++) {
      WidgetList *o = v->GroupList(i, c->m_bit);

      if (o) {
        int n;

        if (!(o->m_key.m_players & c->m_bit)) {
          return;
        }
        g->BackKey(o);
        n = o->m_key.m_key;
        if (n == 0xFE) {
          n = 0xFF;
        }
        if (k == n) {
          g->BackKey(o);
        }
      }
    }
  }
  g->SetButtonImage();
  gSceneKeyTaken[c->m_bit - 1] = 1;
}

void Scene::KeyLeft(Ev *ev, CModule *module, ScenePlayer *c) {
  Scene *g = c->m_scene;
  ScenePage *v;
  int f;
  int k;
  WidgetList *o;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  f = g->m_flags;
  k = ev->val;
  if (f & Scene::FLAG_WAIT_RELEASE) {
    if (k) {
      return;
    }
    g->m_flags = f & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (g->m_state == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (g->m_state != Scene::STATE_SHOWN) {
    return;
  }
  o = v->GroupList(0, c->m_bit);
  if (o) {
    int n;

    if (!(o->m_key.m_players & c->m_bit)) {
      return;
    }
    n = o->m_key.m_key;
    if (!n) {
      n = 0xFF;
    }
    if (k == n) {
      o->FocusPrev(g);
    }
  }
  g->SetButtonImage();
}

void Scene::KeyRight(Ev *ev, CModule *module, ScenePlayer *c) {
  Scene *g = c->m_scene;
  ScenePage *v;
  int f;
  int k;
  WidgetList *o;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  f = g->m_flags;
  k = ev->val;
  if (f & Scene::FLAG_WAIT_RELEASE) {
    if (k) {
      return;
    }
    g->m_flags = f & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (g->m_state == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (g->m_state != Scene::STATE_SHOWN) {
    return;
  }
  o = v->GroupList(0, c->m_bit);
  if (o) {
    int n;

    if (!(o->m_key.m_players & c->m_bit)) {
      return;
    }
    n = o->m_key.m_key;
    if (!n) {
      n = 0xFF;
    }
    if (k == n) {
      o->FocusNext(g);
    }
  }
  g->SetButtonImage();
}

void Scene::KeyUp(Ev *ev, CModule *module, ScenePlayer *c) {
  ScenePlayer *cc = c;
  Scene *g = cc->m_scene;
  ScenePage *v;
  int f;
  int k;
  int mode;
  WidgetList *o;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  f = g->m_flags;
  k = ev->val;
  if (f & Scene::FLAG_WAIT_RELEASE) {
    if (k) {
      return;
    }
    g->m_flags = f & ~Scene::FLAG_WAIT_RELEASE;
  }
  mode = g->m_state;
  if (mode == Scene::STATE_TYPING) {
    o = v->GroupList(1, cc->m_bit);
    if (o) {
      int go;

      if (!(o->m_key.m_players & cc->m_bit)) {
        return;
      }
      go = 0;
      switch (k) {
      case 0xFF:
        go = 1;
        g->m_holdTime = gTimer.m_elapsed;
        break;
      case 0xFE:
        if (!g->m_holdTime || g->m_holdTime > 800) {
          int t = g->m_repeatTime;

          if (t > 100) {
            g->m_repeatTime = 0;
            go = 1;
            t = 0;
          }
          {
            int n = t + gTimer.m_elapsed;

            g->m_holdTime = 0;
            g->m_repeatTime = n;
          }
        } else {
          g->m_holdTime += gTimer.m_elapsed;
        }
        break;
      case 0:
        g->m_holdTime = 0;
        break;
      }
      if (go) {
        o->WidgetList::LetterUp(g);
        g->SetButtonImage();
      }
    }
  }
  if (mode == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (mode != 0) {
    return;
  }
  o = v->GroupList(1, cc->m_bit);
  if (o) {
    int n;

    if (!(o->m_key.m_players & cc->m_bit)) {
      return;
    }
    n = o->m_key.m_key;
    if (!n) {
      n = 0xFF;
    }
    if (k == n) {
      o->FocusPrev(g);
    }
  }
  g->SetButtonImage();
}

void Scene::KeyDown(Ev *ev, CModule *module, ScenePlayer *c) {
  ScenePlayer *cc = c;
  Scene *g = cc->m_scene;
  ScenePage *v;
  int f;
  int k;
  int mode;
  WidgetList *o;

  if (g->m_state == Scene::STATE_CLOSING ||
      g->m_state == Scene::STATE_OPEN_DONE) {
    v = g->m_prev;
  } else {
    v = g->m_page;
  }
  f = g->m_flags;
  k = ev->val;
  if (f & Scene::FLAG_WAIT_RELEASE) {
    if (k) {
      return;
    }
    g->m_flags = f & ~Scene::FLAG_WAIT_RELEASE;
  }
  mode = g->m_state;
  if (mode == Scene::STATE_TYPING) {
    o = v->GroupList(1, cc->m_bit);
    if (o) {
      int go;

      if (!(o->m_key.m_players & cc->m_bit)) {
        return;
      }
      go = 0;
      switch (k) {
      case 0xFF:
        go = 1;
        g->m_holdTime = gTimer.m_elapsed;
        break;
      case 0xFE:
        if (!g->m_holdTime || g->m_holdTime > 800) {
          int t = g->m_repeatTime;

          if (t > 100) {
            g->m_repeatTime = 0;
            go = 1;
            t = 0;
          }
          {
            int n = t + gTimer.m_elapsed;

            g->m_holdTime = 0;
            g->m_repeatTime = n;
          }
        } else {
          g->m_holdTime += gTimer.m_elapsed;
        }
        break;
      case 0:
        g->m_holdTime = 0;
        break;
      }
      if (go) {
        o->WidgetList::LetterDown(g);
        g->SetButtonImage();
      }
    }
  }
  if (mode == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (mode != 0) {
    return;
  }
  o = v->GroupList(1, cc->m_bit);
  if (o) {
    int n;

    if (!(o->m_key.m_players & cc->m_bit)) {
      return;
    }
    n = o->m_key.m_key;
    if (!n) {
      n = 0xFF;
    }
    if (k == n) {
      o->FocusNext(g);
    }
  }
  g->SetButtonImage();
}

void Scene::KeysInit() {
  SetKey(0, 0, 0);
  m_players[0].m_bit = 1;
  m_players[0].m_scene = this;
  m_keys[0].m_player = &m_players[0];
  SetKey(1, 0, KeyUp);
  SetKey(2, 0, KeyDown);
  SetKey(4, 0, KeyLeft);
  SetKey(3, 0, KeyRight);
  SetKey(5, 0, KeyPress);
  SetKey(6, 0, KeyBack);
  SetKey(21, 0, KeyClear);
  SetKey(0, 1, 0);
  m_players[1].m_bit = 2;
  m_players[1].m_scene = this;
  m_keys[1].m_player = &m_players[1];
  SetKey(1, 1, KeyUp);
  SetKey(2, 1, KeyDown);
  SetKey(4, 1, KeyLeft);
  SetKey(3, 1, KeyRight);
  SetKey(5, 1, KeyPress);
  SetKey(6, 1, KeyBack);
  SetKey(21, 1, KeyClear);
  SetButtonImage();
}

/* The state from the view's pairs of entries. */
void Scene::SetButtonImage() {
  ScenePage *v = m_page;
  int i;
  WidgetList *o;

  if (!v) {
    return;
  }
  m_image = 0;
  for (i = 0; i < v->m_views + 1; i++) {
    o = v->GroupList(1, i + 1);
    if (o && o->m_wrap != WidgetList::WRAP_FIXED && o->Active(1)) {
      m_image = 3;
    }
    o = v->GroupList(0, i + 1);
    if (o && o->m_wrap != WidgetList::WRAP_FIXED && o->Active(0)) {
      if (m_image == 3) {
        m_image = 1;
      } else {
        m_image = 2;
      }
    }
  }
}

// The shape is the original's (the id's two calls merged, the element's state
// read through it each time); the second packet word's store in a do { } while
// (0) (tools/sweep.py dowhile) gave the next packets' registers; the draw
// mode's word in a local before the call put every instruction in place, and
// the first link as a statement expression (ADD_PRIM22E) gave two of its
// registers (21 off); left: the first loop's counter and flag zeroed in the
// other order, and the links' registers (the original's asm outputs come after
// the pointer and the mode in local alloc's order). Group 2i: p's assignment
// before SetDM22 in a do { } while (0): 21 to 19. Group 2m: the second scan's
// flag a variable of its own (found2): the first loop's flag and counter are
// zeroed in the original's order; and the draw mode packet (an inline before)
// written out (p[6] = tag, p += 6, p[1] = mode),
// the pointer kept in one register as the original: 17 off, no opcode out of
// place. Left: the links' registers and the draw mode packet's pointer ($a1
// where the original has $v0). Group 3ai: matched with the mode packet written
// as chunk_44's HudFeed::Draw (matched) writes it.
void Scene::DrawButtons() {
  int mode = m_state;

  if ((mode == STATE_SHOWN || mode == STATE_TYPING) &&
      (m_flags & FLAG_BUTTONS)) {
    void *img = 0;
    Font *font;

    switch (m_image) {
    case 0:
      img = m_images[0];
      break;
    case 1:
      img = m_images[1];
      break;
    case 2:
      img = m_images[2];
      break;
    case 3:
      img = m_images[3];
      break;
    case 4:
      img = m_images[4];
      break;
    case 5:
      img = m_images[5];
      break;
    case 6:
      img = m_images[6];
      break;
    case 7:
      img = m_images[7];
      break;
    }
    font = (Font *)m_font;
    if (font) {
      ScenePage *v;
      char *t;
      int found, i, found2;

      if (mode == STATE_CLOSING || mode == STATE_OPEN_DONE) {
        v = m_prev;
      } else {
        v = m_page;
      }
      Font::s_flags = 0x100;
      if (Font::s_mode || Font::s_grey != 0x80) {
        Font::s_mode = 0;
        Font::s_grey = 0x80;
        Font::SetColour();
      }
      gSpriteMode = 0;
      gSpriteLevel = 0x80;
      if (img) {
        ((VrmTexture *)img)->Draw(0x120, m_okX, m_buttonY);
        t = gTexts->Get(m_okText);
        if (t) {
          font->DrawText(t, m_okX + 5, m_buttonY);
        }
      }
      found = 0;
      for (i = 0; i < (v->m_views + 1) * 3; i++) {
        WidgetList *o = v->GroupList(i, 0);

        if (o && o->m_count &&
            (o->m_widgets[o->m_focus]->m_flags & Widget::STATE_BITS) ==
                Widget::STATE_PRESSABLE) {
          found = 1;
        }
      }
      if (found) {
        if (m_images[8]) {
          ((VrmTexture *)m_images[8])->Draw(0x120, m_nextX, m_buttonY);
        }
        t = gTexts->Get(m_nextText);
        if (t) {
          font->DrawText(t, m_nextX + 5, m_buttonY);
        }
      }
      found2 = 0;
      if (m_state == STATE_TYPING) {
        for (i = 0; i < 3; i++) {
          WidgetList *o = v->GroupList(i, 0);

          if (o) {
            int j;

            for (j = 0; j < o->m_count; j++) {
              Widget *e = o->m_widgets[j];

              if ((e->m_flags & Widget::STATE_BITS) &&
                  e->m_action == Widget::ACTION_TEXT) {
                CobjetText *w;

                w = (e->m_object->m_flags & Cobjet::FLAG_FLAT)
                        ? ((Cobjet2dVFonts *)e->m_object)->m_text
                        : ((CobjetVFonts *)e->m_object)->m_text;
                if ((e->m_object->m_flags & Cobjet::FLAG_SHOWN) &&
                    (w->m_flags & CobjetText::FLAG_TYPED) &&
                    ((WidgetText *)e)->m_which > 0) {
                  found2 = 1;
                }
              }
            }
          }
        }
      }
      if ((m_depth != 1 || found2) && !(m_flags & FLAG_NO_BACK)) {
        if (m_images[9]) {
          ((VrmTexture *)m_images[9])->Draw(0x120, m_backX, m_buttonY);
        }
        if (!v->m_30_9) {
          t = gTexts->Get(v->m_title);
        } else {
          t = gTexts->Get(m_backText);
        }
        if (t) {
          font->DrawText(t, m_backX + 5, m_buttonY);
        }
      }
      if (m_buttonBand) {
        u32 *q = (u32 *)gPacketNext;
        u32 *p;

        q[0] = 0x05000000;
        q[1] = 0x2A101010;
        q[2] = XY(0, m_buttonY - 7);
        q[3] = XY(0x200, m_buttonY - 7);
        q[4] = XY(0, m_buttonY + 7);
        q[5] = XY(0x200, m_buttonY + 7);
        ADD_PRIM(gOt + 1, gPacketNext);
        // The mode packet as HudFeed::Draw writes it: the pointer copied from
        // the reloaded global, the add through it. A workaround
        // (docs/decomp.md, "Loop-note workarounds"): its step in a do-while
        // (0), for the registers of the two links' temporaries
        p = (u32 *)gPacketNext;
        p[6] = 0x01000000;
        p += 6;
        p[1] = (GPU_DRAW_MODE << GPU_CODE_SHIFT | GPU_DRAW_DITHER |
                2 << GPU_DRAW_RATE_SHIFT);
        gPacketNext = (u8 *)p;
        ADD_PRIM(gOt + 1, p);
        do {
          p += 2;
        } while (0);
        gPacketNext = (u8 *)p;
      }
    }
  }
}

void Scene::SetPadTypeKey(int player, SceneKeyFn f) {
  m_keys[player].m_padType = f;
}

void Scene::SetKey(int i, int set, SceneKeyFn f) {
  switch (i) {
  case 0:
    m_keys[set].m_digital[0] = f;
    m_keys[set].m_analog[0] = f;
    m_keys[set].m_digital[1] = f;
    m_keys[set].m_analog[1] = f;
    m_keys[set].m_digital[2] = f;
    m_keys[set].m_analog[2] = f;
    m_keys[set].m_digital[3] = f;
    m_keys[set].m_analog[3] = f;
    m_keys[set].m_digital[5] = f;
    m_keys[set].m_analog[5] = f;
    m_keys[set].m_digital[4] = f;
    m_keys[set].m_analog[4] = f;
    m_keys[set].m_digital[6] = f;
    m_keys[set].m_analog[6] = f;
    m_keys[set].m_digital[7] = f;
    m_keys[set].m_analog[7] = f;
    m_keys[set].m_digital[13] = f;
    m_keys[set].m_analog[13] = f;
    m_keys[set].m_digital[8] = f;
    m_keys[set].m_analog[8] = f;
    m_keys[set].m_digital[12] = f;
    m_keys[set].m_analog[12] = f;
    m_keys[set].m_digital[14] = f;
    m_keys[set].m_analogAny = f;
    break;
  case 21:
    m_keys[set].m_digital[14] = f;
    m_keys[set].m_analogAny = f;
    break;
  case 1:
    m_keys[set].m_digital[0] = f;
    m_keys[set].m_analog[0] = f;
    break;
  case 2:
    m_keys[set].m_digital[1] = f;
    m_keys[set].m_analog[1] = f;
    break;
  case 3:
    m_keys[set].m_digital[3] = f;
    m_keys[set].m_analog[3] = f;
    break;
  case 4:
    m_keys[set].m_digital[2] = f;
    m_keys[set].m_analog[2] = f;
    break;
  case 5:
    m_keys[set].m_digital[5] = f;
    m_keys[set].m_analog[5] = f;
    break;
  case 6:
    m_keys[set].m_digital[4] = f;
    m_keys[set].m_analog[4] = f;
    break;
  case 7:
    m_keys[set].m_digital[6] = f;
    m_keys[set].m_analog[6] = f;
    break;
  case 8:
    m_keys[set].m_digital[7] = f;
    m_keys[set].m_analog[7] = f;
    break;
  case 10:
    m_keys[set].m_digital[8] = f;
    m_keys[set].m_analog[8] = f;
    break;
  case 11:
    m_keys[set].m_digital[10] = f;
    m_keys[set].m_analog[10] = f;
    break;
  case 12:
    m_keys[set].m_digital[12] = f;
    m_keys[set].m_analog[12] = f;
    break;
  case 9:
  case 13:
    m_keys[set].m_digital[13] = f;
    m_keys[set].m_analog[13] = f;
    break;
  }
}

int Scene::GetKey(int kind, int set) {
  int r = 0;

  switch (kind) {
  case 1:
    r = (int)m_keys[set].m_digital[0];
    break;
  case 2:
    r = (int)m_keys[set].m_digital[1];
    break;
  case 3:
    r = (int)m_keys[set].m_digital[3];
    break;
  case 4:
    r = (int)m_keys[set].m_digital[2];
    break;
  case 5:
    r = (int)m_keys[set].m_digital[5];
    break;
  case 6:
    r = (int)m_keys[set].m_digital[4];
    break;
  case 7:
    r = (int)m_keys[set].m_digital[6];
    break;
  case 8:
    r = (int)m_keys[set].m_digital[7];
    break;
  case 10:
    r = (int)m_keys[set].m_digital[8];
    break;
  case 11:
    r = (int)m_keys[set].m_digital[10];
    break;
  case 12:
    r = (int)m_keys[set].m_digital[12];
    break;
  case 9:
  case 13:
    r = (int)m_keys[set].m_digital[13];
    break;
  }
  return r;
}
