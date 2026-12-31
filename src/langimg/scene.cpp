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

void WidgetControl::ListStep(ScenePage *page, int dir, Widget *widget) {
  int wrapped = 0;
  int back = 0;

  if (dir) {
    SceneList *names = page->FindList(m_name);

    if (names) {
      if (m_own) {
        m_index = widget->m_index;
      } else if (dir > 0) {
        int last;

        m_index++;
        m_scroll++;
        switch (m_listWrap) {
        case WidgetList::WRAP_ROUND:
          if (m_scroll >= names->m_n.m_count) {
            m_scroll = 0;
          }
          break;
        case WidgetList::WRAP_STOP:
        case WidgetList::WRAP_HOLD:
          if (names->m_n.m_count < m_scroll) {
            m_scroll = names->m_n.m_count;
          }
          break;
        }
        if (m_scrollIsIndex) {
          int prevIndex = m_prevIndex;

          if (prevIndex != -1 && m_backwards) {
            m_index = prevIndex;
          }
        }
        m_backwards = 0;
        last = names->m_n.m_count - 1;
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
            m_scroll = names->m_n.m_count - 1;
            break;
          case WidgetList::WRAP_STOP:
          case WidgetList::WRAP_HOLD:
            m_scroll = 0;
            break;
          }
        }
        if (m_scrollIsIndex) {
          int prevIndex = m_prevIndex;

          back = 1;
          if (prevIndex != -1 && !m_backwards) {
            m_index = prevIndex;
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
            m_index = names->m_n.m_count - 1;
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
        PageEvent *event = page->FindEventSeq(names->m_names[m_index]);
        int reverse;

        if (!back) {
          reverse = event->m_back;
        } else {
          reverse = !event->m_back;
        }
        if (event) {
          event->m_seq->Start(event->m_cont, reverse, -1);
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
void Widget::ControlsPress(ScenePage *page, WidgetList *list, int dir) {
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger != WidgetControl::TRIGGER_PRESS) {
      continue;
    }
    switch (control->m_type) {
    case WidgetControl::TYPE_COLOUR:
      if (m_object->m_flags & 0x40) {
        ((CobjetVFonts *)m_object)->m_colour = control->m_col.m_value;
      }
      break;
    case WidgetControl::TYPE_CURSOR: {
      Cobjet *object =
          page->m_objects->Find(control->m_name, strlen(control->m_name));

      page->m_objects->RemoveInterface((CobjetInterface *)object);
      page->m_objects->InsertInterface((CobjetInterface *)object, m_object);
      object->RestartAnims(-1);
      break;
    }
    case WidgetControl::TYPE_LIST:
      control->ListStep(page, dir, this);
      break;
    case WidgetControl::TYPE_FORWARD: {
      WidgetList *lists = page->m_groups[control->m_forward[1]].m_lists;

      if (lists) {
        WidgetList *forwardList = &lists[control->m_forward[0]];

        forwardList->m_widgets[list->m_focus]->ControlsPress(page, forwardList,
                                                             dir);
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

int Widget::ControlsFocus(ScenePage *page, WidgetList *list, int dir,
                          int probe) {
  int found = 0;
  WidgetControl *control = m_controls;

  if (!probe && dir) {
    page->m_scene->PlaySound(Widget::SOUND_FOCUS,
                             m_sounds[Widget::SOUND_FOCUS]);
  }
  for (; control; control = control->m_next) {
    if (control->m_trigger != WidgetControl::TRIGGER_FOCUS) {
      continue;
    }
    switch (control->m_type) {
    case WidgetControl::TYPE_COLOUR: {
      int greyed;
      int flat;
      int colour;
      Cobjet *object;

      if (probe) {
        found = 1;
        break;
      }
      greyed = ((WidgetWord *)this)->m_greyed;
      colour = control->m_col.m_value;
      if (greyed) {
        colour = m_grey;
      }
      flat = page->m_flat;
      object = m_object;
      if (flat) {
        if (!(object->m_flags & 0x41)) {
          break;
        }
        ((Cobjet2dVFonts *)object)->m_colour = colour;
        ((Cobjet2dVFonts *)object)->m_text->m_bits.m_page =
            control->m_col.m_page;
      } else {
        if (!(object->m_flags & 0x40)) {
          break;
        }
        ((CobjetVFonts *)object)->m_colour = colour;
        ((CobjetVFonts *)m_object)->m_text->m_bits.m_page =
            control->m_col.m_page;
      }
      break;
    }
    case WidgetControl::TYPE_CURSOR: {
      Cobjet *cursor;

      if (probe) {
        found = 1;
        break;
      }
      cursor = page->m_objects->Find(control->m_name, strlen(control->m_name));
      page->m_objects->RemoveInterface((CobjetInterface *)cursor);
      page->m_objects->InsertInterface((CobjetInterface *)cursor, m_object);
      cursor->RestartAnims(-1);
      break;
    }
    case WidgetControl::TYPE_LIST:
      if (probe) {
        found = 1;
        break;
      }
      control->ListStep(page, dir, this);
      if (dir) {
        page->m_scene->PlaySound(Widget::SOUND_LIST,
                                 m_sounds[Widget::SOUND_LIST]);
      }
      break;
    case WidgetControl::TYPE_VALUE:
      if (probe) {
        found = 1;
        break;
      }
      if (!dir) {
        if (control->m_num.m_script) {
          page->GroupShow(control->m_num.m_row, WidgetList::SHOW_UNFOCUSED, 0,
                          1, -1, 1);
          page->m_groups[control->m_num.m_row].m_value =
              control->m_num.m_script->Eval();
          page->GroupShow(control->m_num.m_row, WidgetList::SHOW_FOCUSED, 0, 1,
                          -1, 1);
        }
      } else {
        int value = page->m_groups[control->m_num.m_row].m_value;
        WidgetList *shownList;

        if (control->m_num.m_lo == control->m_num.m_hi) {
          value = control->m_num.m_lo;
        } else if (dir > 0) {
          value++;
          if (control->m_num.m_hi < value) {
            switch (control->m_num.m_wrap) {
            case WidgetList::WRAP_ROUND:
              value = control->m_num.m_lo;
              break;
            case WidgetList::WRAP_STOP:
            case WidgetList::WRAP_HOLD:
              value = control->m_num.m_hi;
              break;
            }
          }
        } else {
          value--;
          if (value < control->m_num.m_lo) {
            switch (control->m_num.m_wrap) {
            case WidgetList::WRAP_ROUND:
              value = control->m_num.m_hi;
              break;
            case WidgetList::WRAP_STOP:
            case WidgetList::WRAP_HOLD:
              value = control->m_num.m_lo;
              break;
            }
          }
        }
        shownList =
            page->GroupShow(control->m_num.m_row, WidgetList::SHOW_UNFOCUSED,
                            control->m_num.m_keepFocused, 0, -1, 1);
        page->m_groups[control->m_num.m_row].m_value = value;
        page->RunRules(PageRule::PHASE_LIST_CHANGED);
        page->GroupShow(control->m_num.m_row, WidgetList::SHOW_FOCUSED, 0,
                        !control->m_num.m_carryFocus, shownList->m_focus, 1);
        page->m_scene->PlaySound(Widget::SOUND_SET,
                                 m_sounds[Widget::SOUND_SET]);
      }
      break;
    case WidgetControl::TYPE_FORWARD:
      if (probe) {
        found = 1;
        break;
      } else {
        WidgetList *lists = page->m_groups[control->m_num.m_row].m_lists;

        if (lists) {
          WidgetList *shownList = &lists[control->m_col.m_value];

          shownList->m_focus = list->m_focus;
          shownList->m_widgets[list->m_focus]->ControlsFocus(page, shownList,
                                                             dir, 0);
        }
      }
      break;
    }
  }
  return found;
}

int Widget::Selected() {
  int r = 0;
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        control->m_type == WidgetControl::TYPE_LIST) {
      if (control->m_scrollIsIndex) {
        r = control->m_scroll;
      } else {
        r = control->m_index;
      }
      break;
    }
  }
  return r;
}

int Widget::Unselected() {
  int r = 0;
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_LEAVE &&
        control->m_type == WidgetControl::TYPE_LIST) {
      r = control->m_index;
      break;
    }
  }
  return r;
}

int Widget::SetSelected(int index) {
  WidgetControl *control = m_controls;
  int found = 0;

  for (; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        control->m_type == WidgetControl::TYPE_LIST) {
      if (control->m_scrollIsIndex) {
        control->m_scroll = index;
      } else {
        control->m_index = index;
      }
      found = 1;
      break;
    }
  }
  return found;
}

char *Widget::SelectedName(ScenePage *page) {
  char *name = 0;
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
        control->m_type == WidgetControl::TYPE_LIST) {
      SceneList *x = page->FindList(control->m_name);

      if (x) {
        name = x->m_names[control->m_index];
        break;
      }
    }
  }
  return name;
}

void Widget::ControlsLeave(ScenePage *page, WidgetList *list, int dir) {
  WidgetControl *control = m_controls;

  if (control) {
    WidgetControl *head = control;
    WidgetControl *first = 0;

    for (; control; control = control->m_next) {
      if (control->m_trigger == WidgetControl::TRIGGER_FOCUS &&
          control->m_type == WidgetControl::TYPE_LIST) {
        first = control;
        break;
      }
    }
    for (control = head; control; control = control->m_next) {
      if (control->m_trigger != WidgetControl::TRIGGER_LEAVE) {
        continue;
      }
      switch (control->m_type) {
      case WidgetControl::TYPE_COLOUR: {
        int greyed;
        int flat;
        int colour;
        Cobjet *object;

        greyed = ((WidgetWord *)this)->m_greyed;
        colour = control->m_col.m_value;
        if (greyed) {
          colour = m_grey;
        }
        flat = page->m_flat;
        object = m_object;
        if (flat) {
          if (!(object->m_flags & 0x41)) {
            break;
          }
          ((Cobjet2dVFonts *)object)->m_colour = colour;
          ((Cobjet2dVFonts *)object)->m_text->m_bits.m_page =
              control->m_col.m_page;
        } else {
          if (!(object->m_flags & 0x40)) {
            break;
          }
          ((CobjetVFonts *)object)->m_colour = colour;
          ((CobjetVFonts *)m_object)->m_text->m_bits.m_page =
              control->m_col.m_page;
        }
        break;
      }
      case WidgetControl::TYPE_CURSOR:
        if (dir) {
          Cobjet *cursor =
              page->m_objects->Find(control->m_name, strlen(control->m_name));

          page->m_objects->RemoveInterface((CobjetInterface *)cursor);
        }
        break;
      case WidgetControl::TYPE_LIST:
        if (!first) {
          break;
        }
        if (control->m_own) {
          control->ListStep(page, dir, this);
        } else {
          SceneList *names = page->FindList(control->m_name);

          if (names && first->m_index != -1) {
            PageEvent *event =
                page->FindEventSeq(names->m_names[first->m_index]);

            if (event) {
              page->m_seqs.Start(event->m_seq, event->m_cont, event->m_back,
                                 -1);
            }
          }
        }
        break;
      case WidgetControl::TYPE_FORWARD: {
        WidgetList *lists = page->m_groups[control->m_num.m_row].m_lists;

        if (lists) {
          WidgetList *event = &lists[control->m_col.m_value];

          event->m_widgets[list->m_focus]->ControlsLeave(page, event, dir);
        }
        break;
      }
      }
    }
  }
}

void Widget::SelectInit(int k) {
  WidgetControl *control;

  for (control = m_controls; control; control = control->m_next) {
    if (control->m_trigger == k &&
        control->m_type == WidgetControl::TYPE_LIST) {
      if (!control->m_init) {
        return;
      }
      if (control->m_scrollIsIndex) {
        int v = control->m_init->Eval();

        control->m_scroll = v;
        control->m_index = v;
        control->m_backwards = 1;
      } else {
        control->m_index = control->m_init->Eval();
      }
      return;
    }
  }
}

/* The letter stepped up, from 'A' to 'g'. */
void Widget::LetterUp() {
  Cobjet *object = m_object;
  CobjetText *text;

  if (object->m_flags & 1) {
    text = ((Cobjet2dVFonts *)object)->m_text;
  } else {
    text = ((CobjetVFonts *)object)->m_text;
  }
  if ((text->m_flags & (CobjetText::FLAG_FROM_TEXTS | CobjetText::KIND_MASK)) ==
      CobjetText::KIND_LETTERS) {
    if (++text->m_letter >= 0x68) {
      text->m_letter = 0x41;
    }
  }
}

/* The letter stepped down. */
void Widget::LetterDown() {
  Cobjet *object = m_object;
  CobjetText *text;

  if (object->m_flags & 1) {
    text = ((Cobjet2dVFonts *)object)->m_text;
  } else {
    text = ((CobjetVFonts *)object)->m_text;
  }
  if ((text->m_flags & (CobjetText::FLAG_FROM_TEXTS | CobjetText::KIND_MASK)) ==
      CobjetText::KIND_LETTERS) {
    if (--text->m_letter < 0x41) {
      text->m_letter = 0x67;
    }
  }
}

void WidgetText::Next(Scene *scene) {
  m_which++;
  scene->PlaySound(Widget::SOUND_PRESS, m_sounds[Widget::SOUND_PRESS]);
  {
    int i = m_which;

    if (i >= m_count) {
      i = -1;
    }
    Select(i, scene, 0);
  }
}

void WidgetText::Prev(Scene *scene) {
  if (--m_which >= 0) {
    Select(m_which, scene, 0);
    scene->PlaySound(Widget::SOUND_BACK, m_sounds[Widget::SOUND_BACK]);
  } else {
    m_which = 0;
  }
}

/* Choice i of the menu shown (or none, for -1). */
void WidgetText::Select(int i, Scene *scene, ScenePage *page) {
  Cobjet *object = m_object;
  CobjetText *text;

  if (object->m_flags & 1) {
    text = ((Cobjet2dVFonts *)object)->m_text;
  } else {
    text = ((CobjetVFonts *)object)->m_text;
  }
  if (i != -1) {
    if (!scene) {
      return;
    }
    if (scene->m_state != Scene::STATE_SHOWN &&
        scene->m_state != Scene::STATE_OPENING &&
        scene->m_state != Scene::STATE_TYPING) {
      return;
    }
    m_which = i;
    if (page) {
      page->m_state = Scene::STATE_TYPING;
    } else {
      scene->m_page->m_state = Scene::STATE_TYPING;
    }
    text->m_flags |= CobjetText::FLAG_TYPING;
    text->m_which = i;
    text->m_typingFontMode = m_firstLetter;
    text->m_letter = Font::ToSymbol(text->m_letters[i]);
  } else if (text->m_flags & CobjetText::FLAG_TYPING) {
    if (page) {
      page->m_state = Scene::STATE_SHOWN;
    } else if (scene) {
      scene->m_page->m_state = Scene::STATE_SHOWN;
    }
    text->m_flags &= ~CobjetText::FLAG_TYPING;
    text->m_which = 0;
    text->m_lastWhich = 0;
    m_which = -1;
  }
}

/* The slider's value written into its character's letters, and its
 * view's sequence (its name and the slider's suffix) started at the
 * value's place along it. */
void WidgetStepper::Show(Scene *scene) {
  ScenePage *page;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  if (scene->m_state != Scene::STATE_SHOWN) {
    return;
  }
  if (m_object->m_flags & 0x40) {
    Cobjet *object = m_object;
    CobjetText *text;

    if ((int)(page->Bits() << 6) >> 30) {
      if (object->m_flags & 0x41) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      }
    } else {
      text = ((CobjetVFonts *)object)->m_text;
    }
    if (!(text->m_flags & CobjetText::FLAG_FROM_TEXTS) && text->m_letters) {
      sprintf(text->m_letters, "%d", *m_var);
    }
  }
  if (m_seq[0]) {
    char buf[0x100];
    PageEvent *event;

    page = scene->View();
    sprintf(buf, "%s_%s", page->m_name, (char *)m_seq);
    event = page->FindEventSeq(buf);
    if (event) {
      Seq *seq = event->m_seq;

      page->m_seqs.Start(event->m_seq, 1, event->m_back,
                         seq->m_duration * (*m_var - m_min) /
                             (m_max + 1 - m_min));
      seq->Step();
      seq->ResetLinks(-1);
    }
  }
}

inline void SceneBindings::FindAction(const char *name, SceneAction **action) {
  int j;

  for (j = 0; j < m_actionCount; j++) {
    if (!stricmp(m_actions[j].m_name, name)) {
      *action = &m_actions[j];
      break;
    }
  }
}

/* The slider stepped up: past its highest, back to its lowest (mode 0),
 * stopped there (1, nothing else done) or held (2); then the sound and the
 * entry's handler called with 3. */
void WidgetStepper::Up(Scene *scene, int mode) {
  int stop = 0;
  int *var = m_var;

  if (var) {
    int x = *var + m_step;
    int max = m_max;

    if (max < x) {
      switch (mode) {
      case WidgetList::WRAP_ROUND:
        x = m_min;
        break;
      case WidgetList::WRAP_STOP:
        stop = 1;
      case WidgetList::WRAP_HOLD:
        x = max;
        break;
      }
    }
    *var = x;
    if (!stop) {
      SceneAction *action;

      scene->PlaySound(Widget::SOUND_FOCUS, m_sounds[Widget::SOUND_FOCUS]);
      action = 0;
      scene->m_bindings->FindAction(m_fn, &action);
      if (action && action->m_fn) {
        action->m_fn(scene, SceneAction::WHY_STEPPED, this);
      }
    }
  }
}

/* The slider stepped down, as WidgetStepper::Up. */
void WidgetStepper::Down(Scene *scene, int mode) {
  int stop = 0;
  int *var = m_var;

  if (var) {
    int x = *var - m_step;
    int min = m_min;

    if (x < min) {
      switch (mode) {
      case WidgetList::WRAP_ROUND:
        x = m_max;
        break;
      case WidgetList::WRAP_STOP:
        stop = 1;
      case WidgetList::WRAP_HOLD:
        x = min;
        break;
      }
    }
    *var = x;
    if (!stop) {
      SceneAction *action;

      scene->PlaySound(Widget::SOUND_FOCUS, m_sounds[Widget::SOUND_FOCUS]);
      action = 0;
      scene->m_bindings->FindAction(m_fn, &action);
      if (action && action->m_fn) {
        action->m_fn(scene, SceneAction::WHY_STEPPED, this);
      }
    }
  }
}

/* How many of the table's enabled entries are active: those
 * Widget::ControlsFocus says are, of kind 4, or letter entries (kind 5, only
 * with flag) whose character has bit 22 and a value at 0x50. */
int WidgetList::Active(int flag) {
  int i;
  int count = 0;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & Widget::STATE_BITS &&
        widget->m_object->m_flags & Cobjet::FLAG_SHOWN) {
      int active = 1;
      CobjetText *text;

      if (widget->m_action == Widget::ACTION_TEXT) {
        if (widget->m_object->m_flags & Cobjet::FLAG_FLAT) {
          text = ((Cobjet2dVFonts *)widget->m_object)->m_text;
        } else {
          text = ((CobjetVFonts *)widget->m_object)->m_text;
        }
        if (!flag) {
          active = 0;
        }
      }
      if (widget->ControlsFocus(0, 0, 0, 1) ||
          widget->m_action == Widget::ACTION_STEP ||
          (widget->m_action == Widget::ACTION_TEXT &&
           text->m_flags & CobjetText::FLAG_TYPED &&
           ((WidgetText *)widget)->m_which != -1)) {
        if (active) {
          count++;
        }
      }
    }
  }
  return count;
}

void WidgetList::ShowSteppers(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_action == Widget::ACTION_STEP) {
      ((WidgetStepper *)widget)->Show(scene);
    }
  }
}

void WidgetList::TextNext(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & Widget::STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        ((WidgetText *)widget)->Next(scene);
      }
    }
  }
}

void WidgetList::TextPrev(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & Widget::STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        ((WidgetText *)widget)->Prev(scene);
      }
    }
  }
}

/* The table's letter entries (kind 5, flagged): each one's letter stepped
 * up, then the sound Scene::PlaySound(g, -1, 8). */
void WidgetList::LetterUp(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & Widget::STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        widget->Widget::LetterUp();
        scene->PlaySound(-1, 8);
      }
    }
  }
}

/* The same, stepped down. */
void WidgetList::LetterDown(Scene *scene) {
  int i;

  for (i = 0; i < m_count; i++) {
    Widget *widget = m_widgets[i];

    if (widget->m_flags & Widget::STATE_BITS &&
        widget->m_action == Widget::ACTION_TEXT) {
      Cobjet *object = widget->m_object;
      CobjetText *text;

      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
      if (widget->m_object->m_flags & Cobjet::FLAG_SHOWN &&
          text->m_flags & CobjetText::FLAG_TYPED &&
          ((WidgetText *)widget)->m_which != -1) {
        widget->Widget::LetterDown();
        scene->PlaySound(-1, 8);
      }
    }
  }
}

/* The group's cursor moved on to the next menu that can be chosen (as its
 * mode says at the end); then the old menu's handler called with 1 and it
 * drawn unchosen, the new one's with 0 and it drawn chosen. A slider then
 * chosen is stepped up. */
void WidgetList::FocusNext(Scene *scene) {
  ScenePage *page = scene->View();
  int stop = 0;
  int tries = 0;
  short old = m_focus;
  SceneAction *action;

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
    if (m_count < tries) {
      stop = 1;
    }
    if (stop) {
      break;
    }
    Cobjet *object = m_widgets[m_focus]->m_object;
    int flags = object->m_flags;
    short model;

    if (flags & 1) {
      model = 0;
    } else {
      model = *object->m_lods;
    }
    tries++;
    if (m_widgets[m_focus]->m_flags & Widget::STATE_BITS &&
        (flags & 2 || model == -1)) {
      break;
    }
  }
  if (!stop) {
    Widget **items;
    short focus;

    scene->PlaySound(Widget::SOUND_FOCUS_MOVE,
                     m_widgets[m_focus]->m_sounds[Widget::SOUND_FOCUS_MOVE]);
    action = 0;
    scene->m_bindings->FindAction(m_widgets[old]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_LEFT, m_widgets[old]);
    }
    if (old != m_focus) {
      m_widgets[old]->SelectInit(0);
    }
    focus = m_focus;
    m_focus = old;
    m_widgets[old]->ControlsLeave(page, this, 1);
    m_focus = focus;
    items = m_widgets;
    action = 0;
    scene->m_bindings->FindAction(items[focus]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_FOCUSED, m_widgets[m_focus]);
    }
    if (old != m_focus) {
      m_widgets[m_focus]->SelectInit(0);
    }
    m_widgets[m_focus]->ControlsFocus(page, this, 1, 0);
  }
  if (m_widgets[m_focus]->m_action == Widget::ACTION_STEP) {
    ((WidgetStepper *)m_widgets[m_focus])->Up(scene, m_wrap);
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

void WidgetList::FocusPrev(Scene *scene) {
  ScenePage *x = scene->View();
  int done = 0;
  int tries = 0;
  short start = m_focus;
  SceneAction *action;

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
    if (m_count < tries) {
      done = 1;
    }
    if (done) {
      break;
    }
    Cobjet *object = m_widgets[m_focus]->m_object;
    int flags = object->m_flags;
    short model;

    if (flags & 1) {
      model = 0;
    } else {
      model = *object->m_lods;
    }
    tries++;
    if (m_widgets[m_focus]->m_flags & Widget::STATE_BITS &&
        (flags & 2 || model == -1)) {
      break;
    }
  }
  if (!done) {
    Widget **items;
    short focus;

    scene->PlaySound(Widget::SOUND_FOCUS_MOVE,
                     m_widgets[m_focus]->m_sounds[Widget::SOUND_FOCUS_MOVE]);
    action = 0;
    scene->m_bindings->FindAction(m_widgets[start]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_LEFT, m_widgets[start]);
    }
    if (start != m_focus) {
      m_widgets[start]->SelectInit(1);
    }
    focus = m_focus;
    m_focus = start;
    m_widgets[start]->ControlsLeave(x, this, -1);
    m_focus = focus;
    items = m_widgets;
    action = 0;
    scene->m_bindings->FindAction(items[focus]->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(scene, SceneAction::WHY_FOCUSED, m_widgets[m_focus]);
    }
    if (start != m_focus) {
      m_widgets[m_focus]->SelectInit(0);
    }
    m_widgets[m_focus]->ControlsFocus(x, this, -1, 0);
  }
  if (m_widgets[m_focus]->m_action == Widget::ACTION_STEP) {
    ((WidgetStepper *)m_widgets[m_focus])->Down(scene, m_wrap);
  }
}

void WidgetList::Show(ScenePage *page, int mode, int keepFocused, int initFocus,
                      int focus, int force) {
  int i;

  if ((m_flags & FLAG_SHOWN) && !force) {
    return;
  }
  if (!initFocus && focus != -1) {
    m_focus = focus;
  }
  for (i = 0; i < m_count; i++) {
    Widget *widget;

    if (m_widgets[i]->m_action == Widget::ACTION_TEXT) {
      ((WidgetText *)m_widgets[i])
          ->Select(((WidgetText *)m_widgets[i])->m_saved, page->m_scene, 0);
    }
    widget = m_widgets[i];
    if (widget->m_action == Widget::ACTION_STEP) {
      SceneAction *action = 0;

      page->m_scene->m_bindings->FindAction(((WidgetStepper *)widget)->m_fn,
                                            &action);
      if (action && action->m_fn) {
        action->m_fn(page->m_scene, SceneAction::WHY_STEPPED, widget);
      }
    }
    if (i == m_focus && !keepFocused) {
      if (mode == SHOW_FOCUSED || mode == SHOW_ALL) {
        m_widgets[i]->SelectInit(0);
        m_widgets[i]->ControlsFocus(page, this, 0, 0);
      }
    } else if (mode == SHOW_UNFOCUSED || mode == SHOW_ALL) {
      short focus = m_focus;

      m_focus = i;
      m_widgets[i]->SelectInit(1);
      m_widgets[i]->ControlsLeave(page, this, 0);
      m_focus = focus;
    }
  }
  if (!force) {
    m_flags |= FLAG_SHOWN;
  }
}

void ScenePage::ShowSteppers(Scene *scene) {
  int i;
  int j;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    for (j = 0; j < m_groups[i].m_count; j++) {
      if (m_groups[i].m_lists) {
        m_groups[i].m_lists[j].WidgetList::ShowSteppers(scene);
      }
    }
  }
}

CobjetText *ScenePage::ObjectText(const char *name) {
  CobjetText *text = 0;

  if (name) {
    Cobjet *object = m_objects->Find(name, -1);

    if (object->m_flags & 0x40) {
      if (object->m_flags & 1) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      } else {
        text = ((CobjetVFonts *)object)->m_text;
      }
    }
  }
  return text;
}

void ScenePage::RuleRotate(PageRule *rule, Cobjet *x) {
  int v;

  if (this) {
    SceneList *names = FindList((char *)rule->m_arg);
    int k = rule->m_value->Eval();

    if (!(names->m_word & 0x3000000)) {
      v = names->m_words[k];
    } else {
      v = atoi(names->m_names[k]);
    }
  } else if (rule->m_arg[0]) {
    v = atoi((char *)rule->m_arg);
  } else {
    v = rule->m_value->Eval();
  }
  v = (v << 12) / 360;
  if (rule->m_sub == 9) {
    x->RotateX(v);
  } else if (rule->m_sub == 10) {
    x->RotateY(v);
  } else {
    x->RotateZ(v);
  }
}

// An entry's picture: by the scene's bits 24-25, the one at 0x10 (flags f &
// 0x41) or at 0x58 (g, its flag 0x40), else unset. The caller takes both from
// the flags before its switch (the original's andi before the first case test;
// tested here as f & 0x40, it's four instructions short).
inline CobjetText *ScenePage::TextOf(Cobjet *object, u32 f, u32 g) {
  CobjetText *text;

  if ((int)(Bits() << 6) >> 30) {
    if (f & 0x41) {
      text = ((Cobjet2dVFonts *)object)->m_text;
    }
  } else if (g) {
    text = ((CobjetVFonts *)object)->m_text;
  }
  return text;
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
      PageRule *rule = &m_rules[i];

      if (rule->m_phase != a || (rule->m_cond && !rule->m_cond->Eval())) {
        continue;
      }
      switch (rule->m_kind) {
      case PageRule::KIND_VISIBILITY: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        switch (rule->m_sub) {
        case 0:
          object->m_lods[0] = -1;
          object->m_flags =
              (object->m_flags | Cobjet::FLAG_SHOWN) & ~Cobjet::FLAG_NO_MODEL;
          break;
        case 3:
          object->m_flags &= ~Cobjet::FLAG_SHOWN;
          break;
        case 4:
          object->m_flags |= Cobjet::FLAG_SHOWN;
          break;
        case 5:
          if (m_rules[i].m_value->Eval()) {
            object->m_flags |= Cobjet::FLAG_SHOWN;
          } else {
            object->m_flags &= ~Cobjet::FLAG_SHOWN;
          }
          break;
        case 9:
          ((ScenePage *)0)->RuleRotate(rule, object); // no page: its own value
          break;
        case 10:
          ((ScenePage *)0)->RuleRotate(rule, object); // no page: its own value
          break;
        case 11:
          ((ScenePage *)0)->RuleRotate(rule, object); // no page: its own value
          break;
        }
        break;
      }
      case PageRule::KIND_VISIBILITY_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        switch (rule->m_sub) {
        case 0:
          FindList((char *)rule->m_arg);
          rule->m_value->Eval();
          object->m_lods[0] = -1;
          object->m_flags =
              (object->m_flags | Cobjet::FLAG_SHOWN) & ~Cobjet::FLAG_NO_MODEL;
          break;
        case 3:
          object->m_flags &= ~Cobjet::FLAG_SHOWN;
          break;
        case 4:
          object->m_flags |= Cobjet::FLAG_SHOWN;
          break;
        case 9:
        case 10:
        case 11:
          RuleRotate(rule, object);
          break;
        }
        break;
      }
      case PageRule::KIND_SEQUENCE:
        if (rule->m_sub == 1) {
          PageEvent *event = FindEventSeq((char *)rule->m_arg);

          if (event) {
            event->m_seq->Start(event->m_cont, event->m_back, -1);
          }
        }
        break;
      case PageRule::KIND_SEQUENCE_LIST:
        if (rule->m_sub == 1) {
          SceneList *names = FindList((char *)rule->m_arg);
          PageEvent *event =
              FindEventSeq(names->m_names[rule->m_value->Eval()]);

          if (event) {
            event->m_seq->Start(event->m_cont, event->m_back, -1);
          }
        }
        break;
      case PageRule::KIND_WIDGET_STATE: {
        Widget *widget = FindWidget(rule->m_object);

        switch (rule->m_sub) {
        case 0:
          break;
        case 2: {
          int *p = m_scene->m_vars.Find((char *)rule->m_arg);

          m_scene->m_vars.SlotOf(p)->m_set = 1;
          *p = widget->Selected();
          break;
        }
        case 3:
          ((WidgetWord *)widget)->m_state = 0;
          break;
        case 4:
          ((WidgetWord *)widget)->m_state = Widget::STATE_PRESSABLE;
          break;
        case 6:
          ((WidgetWord *)widget)->m_greyed = 1;
          break;
        case 7:
          ((WidgetWord *)widget)->m_greyed = 0;
          break;
        case 8: {
          u32 w = (*(u32 *)widget & 0xFFCFFFFF) |
                  ((m_rules[i].m_value->Eval() & 3) << 20);

          *(u32 *)widget = w;
          if ((int)(this->Bits() << 6) >> 30) {
            if (widget->m_object->m_flags & 0x41) {
              if ((int)(w << 10) >> 30) {
                ((Cobjet2dVFonts *)widget->m_object)->m_colour = widget->m_grey;
              } else {
                ((Cobjet2dVFonts *)widget->m_object)->m_colour = 0xFFFFFF;
              }
            }
          } else if (widget->m_object->m_flags & 0x40) {
            if ((int)(w << 10) >> 30) {
              ((CobjetVFonts *)widget->m_object)->m_colour = widget->m_grey;
            } else {
              ((CobjetVFonts *)widget->m_object)->m_colour = 0xFFFFFF;
            }
          }
          break;
        }
        }
        break;
      }
      case PageRule::KIND_SCRIPT:
        rule->m_value->Eval();
        break;
      case PageRule::KIND_MODEL: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0:
          TextOf(object, f, g)->m_model = rule->m_argi;
          break;
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_MODEL_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0: {
          CobjetText *text = TextOf(object, f, g);
          SceneList *names = FindList((char *)rule->m_arg);

          text->m_model = names->m_words[rule->m_value->Eval()];
          break;
        }
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_TEXT: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0:
          TextOf(object, f, g)->m_letters = (char *)rule->m_arg;
          break;
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_TEXT_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));
        u32 f = object->m_flags;
        u32 g = f & 0x40;

        switch (rule->m_sub) {
        case 0: {
          CobjetText *text = TextOf(object, f, g);
          SceneList *names = FindList((char *)rule->m_arg);

          text->m_letters = names->m_names[rule->m_value->Eval()];
          break;
        }
        case 3:
          object->m_flags = f & ~2;
          break;
        case 4:
          object->m_flags = f | 2;
          break;
        }
        break;
      }
      case PageRule::KIND_VALUE: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        if (rule->m_sub == 0) {
          ((CobjetVFonts *)object)->m_colour = rule->m_value->Eval();
        }
        break;
      }
      case PageRule::KIND_VALUE_LIST: {
        Cobjet *object =
            m_objects->Find(rule->m_object, strlen(rule->m_object));

        if (rule->m_sub == 0) {
          SceneList *names = FindList((char *)rule->m_arg);

          ((CobjetVFonts *)object)->m_colour =
              names->m_words[rule->m_value->Eval()];
        }
        break;
      }
      case PageRule::KIND_SPRITE:
        if (rule->m_sub == 0) {
          SetSpriteNamed(rule->m_object, rule->m_argi);
        }
        break;
      case PageRule::KIND_SPRITE_LIST:
        if (rule->m_sub == 0) {
          SceneList *names = FindList((char *)rule->m_arg);

          SetSpriteNamed(rule->m_object, names->m_words[rule->m_value->Eval()]);
        }
        break;
      }
    }
  }
}

// A zero word after the jump tables above, which ends this part's .rodata on
// 8 (nothing reads it)
extern const int gScenePagesRodataPad __attribute__((section(".rodata"))) = 0;

void ScenePage::SetSprite(Cobjet *object, int id) {
  CobjetText *text;
  VrmChunk *b;

  if (object) {
    text = 0;
    if ((int)(this->Bits() << 6) >> 30) {
      if (object->m_flags & 0x41) {
        text = ((Cobjet2dVFonts *)object)->m_text;
      }
    } else if (object->m_flags & 0x40) {
      text = ((CobjetVFonts *)object)->m_text;
    }
    b = Vrm::FindChunk(id);
    if (b && b->m_tag == VRM_TAG_BLKS) {
      text->m_sprite = (int)(gVrmData + b->m_offset);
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
  Widget *widget = 0;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (widget) {
      break;
    }
    for (j = 0; j < m_groups[i].m_count; j++) {
      if (m_groups[i].m_lists) {
        WidgetList *list = &m_groups[i].m_lists[j];

        for (k = 0; k < list->m_count; k++) {
          if (!stricmp(list->m_widgets[k]->m_name, name)) {
            widget = list->m_widgets[k];
            break;
          }
        }
      }
    }
  }
  return widget;
}

int ScenePage::WidgetTextSelect(const char *name, int select, int save) {
  int found = 0;
  Widget *widget = FindWidget(name);

  if (widget && widget->m_action == Widget::ACTION_TEXT) {
    int selected = 0;

    if (!select) {
      selected = -1;
    }
    ((WidgetText *)widget)->Select(selected, m_scene, this);
    if (save) {
      ((WidgetText *)widget)->m_saved = selected;
    }
    found = 1;
  }
  return found;
}

SceneList *ScenePage::FindList(const char *name) {
  SceneList *names = 0;
  SceneList *l;

  for (l = m_lists; l; l = l->m_next) {
    if (!stricmp(l->m_name, name)) {
      names = l;
      break;
    }
  }
  if (!names) {
    names = m_scene->FindList(name);
  }
  return names;
}

WidgetList *ScenePage::GroupShow(int group, int mode, int keepFocused,
                                 int initFocus, int focus, int force) {
  WidgetList *list = GroupList(group, 0);
  int j;

  for (j = 0; j < m_groups[group].m_count; j++) {
    if (initFocus) {
      m_groups[group].m_lists[j].m_focus =
          m_groups[group].m_lists[j].m_init.Eval();
    }
    if (m_groups[group].m_lists && list == &m_groups[group].m_lists[j]) {
      list->Show(this, mode, keepFocused, initFocus, focus, force);
    }
  }
  return list;
}

void ScenePage::GroupsInit() {
  int i;
  int j;
  int k;

  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    m_groups[i].m_value = 0;
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *list = &m_groups[i].m_lists[j];

        if (list) {
          for (k = 0; k < list->m_count; k++) {
            short cur = list->m_focus;

            list->m_focus = k;
            list->m_widgets[k]->ControlsLeave(this, list, 0);
            list->m_focus = cur;
          }
        }
      }
    }
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *list = &m_groups[i].m_lists[j];
        int one = 1;
        int none = -1;

        if (list && (list->m_flags & WidgetList::FLAG_INIT_FOCUS)) {
          m_groups[i].m_value = j;
          list->m_focus = list->m_init.Eval();
          list->Show(this, WidgetList::SHOW_FOCUSED, 0, one, none, 0);
        }
      }
    }
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    GroupShow(i, WidgetList::SHOW_FOCUSED, 0, 1, -1, 0);
  }
  for (i = 0; i < (((int)(this->Bits() << 2) >> 30) + 1) * 3; i++) {
    if (m_groups[i].m_lists) {
      for (j = 0; j < m_groups[i].m_count; j++) {
        WidgetList *list = &m_groups[i].m_lists[j];

        if (list) {
          list->m_flags &= ~WidgetList::FLAG_SHOWN;
        }
      }
    }
  }
}

WidgetList *ScenePage::GroupList(int group, int player) {
  WidgetList *list = 0;
  int k = (int)(this->Bits() << 2) >> 30;
  int i;
  int j;

  player--;
  if (!k) {
    player = -1;
  }
  if (player >= 0) {
    group += player * 3;
  }
  if (m_groups[group].m_lists) {
    if (m_groups[group].m_value >= 0) {
      for (i = 0; i < (k + 1) * 3; i++) {
        int any;
        int same;

        if (i == group) {
          continue;
        }
        any = 0;
        same = 0;
        if (m_groups[i].m_lists && m_groups[i].m_value >= 0) {
          for (j = 0; j < m_groups[group].m_count; j++) {
            if (m_groups[group].m_lists[j].m_forFocus != -1 &&
                m_groups[group].m_lists[j].m_forValue == m_groups[i].m_value) {
              any = 1;
              if (m_groups[group].m_lists[j].m_forFocus ==
                  m_groups[i]
                      .m_lists[m_groups[group].m_lists[j].m_forValue]
                      .m_focus) {
                same = 1;
                break;
              }
            }
          }
        }
        if (!any) {
          list = &m_groups[group].m_lists[m_groups[group].m_value];
        } else if (same) {
          list = &m_groups[group].m_lists[j];
        }
      }
    }
  }
  return list;
}

PageEvent *ScenePage::FindEvent(int kind, const s8 *name) {
  PageEvent *event = 0;
  int i;

  if (name) {
    if (kind != PageEvent::TYPE_LIST) {
      if (!name[0]) {
        for (i = 0; i < m_eventCount; i++) {
          if (!m_events[i].m_name[0] && m_events[i].m_type == kind &&
              m_events[i].m_cond && m_events[i].m_cond->Eval()) {
            event = &m_events[i];
            break;
          }
        }
      }
      if (!event) {
        for (i = 0; i < m_eventCount; i++) {
          if (!stricmp((char *)m_events[i].m_name, (const char *)name) &&
              m_events[i].m_type == kind) {
            event = &m_events[i];
            break;
          }
        }
      }
    } else {
      event = FindEventSeq((const char *)name);
    }
  }
  return event;
}

PageEvent *ScenePage::FindEventSeq(const char *name) {
  int i;
  PageEvent *event = 0;

  for (i = 0; i < m_eventCount; i++) {
    if (m_events[i].m_seq && !stricmp(m_events[i].m_seq->Get(), name)) {
      event = &m_events[i];
      break;
    }
  }
  return event;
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
  SceneList *names = 0;
  SceneList *l;

  for (l = m_lists; l; l = l->m_next) {
    if (!stricmp(l->m_name, name)) {
      names = l;
      break;
    }
  }
  return names;
}

// The file's data, each piece before the first function that reads it. The
// strings are named: Scene::Frame reads "" and "NULL" twice each, and the data
// has them once (the file's literals aren't merged). The extern declarations
// above come first, so GCC doesn't take the short ones for small data.
int gSceneOverlayOn = 1;
char gCamMotionName[] = "CamMotion";

void Scene::Draw(int state) {
  Display *display;

  if (m_flags & FLAG_FREED) {
    return;
  }
  display = gDisplayTable.GetDisplay(state);
  if (display) {
    Screen *cam = (Screen *)gDisplay->SelectScreen(m_screen);
    Camera *v = cam->m_camera;
    ScenePage *page;

    if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
      page = m_prev;
    } else {
      page = m_page;
    }
    if (page && v) {
      CobjetCameraMotion *p =
          (CobjetCameraMotion *)page->m_objects->Find(gCamMotionName, 9);
      Cobjet *object;
      CobjetList *l;
      Vector3 *fp;
      int d;

      m_frustum->SetLens(&cam->m_lens);
      object = p;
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

        object->GetAngles(&r);
        v->m_matrix.RotationYXZ(&r);
        t = (object)->m_pos;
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
      if (page->m_onDraw) {
        page->m_onDraw(this);
      }
      gDisplay->SelectScreen(m_screen);
      l = page->m_objects;
      d = page->m_flat;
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
      if (page->m_onEndDraw) {
        page->m_onEndDraw(this);
      }
      if (m_overlay && gSceneOverlayOn && m_overlay->m_count) {
        m_overlay->SetFlags(0x10, 0, 0, 0x10000);
        m_overlay->Draw(0, m_overlay->m_count);
      }
    }
  }
  m_layer.Draw();
  display->SelectScreen(0);
  DrawButtons();
  gBlinkTime += gTimer.m_elapsed;
}

/* The colour zone off (0), set from the table (1) or fading (2, 3). */
void Scene::SetLayer(int mode, SceneLayerSet *set) {
  SceneLayer *layer;

  switch (mode) {
  case SceneLayer::MODE_OFF:
    m_layer.m_mode = SceneLayer::MODE_OFF;
    break;
  case SceneLayer::MODE_TILES:
    if (m_colours) {
      int topLeft = 0;
      int topRight = 0;
      int bottomLeft = 0;
      int bottomRight = 0;

      if (set->m_colour0 >= 0 && set->m_colour0 < m_colourCount) {
        topLeft = m_colours[set->m_colour0];
      }
      if (set->m_colour1 >= 0 && set->m_colour1 < m_colourCount) {
        topRight = m_colours[set->m_colour1];
      }
      if (set->m_colour2 >= 0 && set->m_colour2 < m_colourCount) {
        bottomLeft = m_colours[set->m_colour2];
      }
      if (set->m_colour3 >= 0 && set->m_colour3 < m_colourCount) {
        bottomRight = m_colours[set->m_colour3];
      }
      layer = &m_layer;
      layer->SetTiles(topLeft, topRight, bottomLeft, bottomRight);
      {
        int x = set->m_speedX;
        int y = set->m_speedY;

        layer->m_speedX = x;
        layer->m_speedY = y;
      }
    }
    break;
  case SceneLayer::MODE_COLOURS:
  case SceneLayer::MODE_COLOURS_UNDRAWN: {
    int colours[4];

    colours[0] = set->m_colour0;
    colours[1] = set->m_colour1;
    colours[2] = set->m_colour2;
    colours[3] = set->m_colour3;
    layer = &m_layer;
    layer->SetColours(mode, &colours[0], &colours[1], &colours[2], &colours[3]);
    {
      int topLeft = set->m_speedX;
      int topRight = set->m_speedY;

      layer->m_speedX = topLeft;
      layer->m_speedY = topRight;
      {
        int x = set->m_cellW;
        int y = set->m_cellH;

        layer->m_cellW = x;
        layer->m_cellH = y;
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
inline char *Scene::HookName(const char *fmt, const char *item) {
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
  ScenePage *page;
  SceneLayer *k;
  ScenePage *cur;
  int started;
  int opened;

  if (m_flags & FLAG_FREED) {
    return;
  }
  if (m_state == STATE_CLOSING) {
    page = this->m_prev;
  } else {
    page = this->m_page;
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
      m_state = page->m_state;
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
    Cobjet *object = page->m_objects->Find(gLightMotionName, 11);
    Vector3 p;

    {
      int i = m_light;

      gEnvMap.m_index = i;
      gEnvMap.m_texture = (VrmTexture *)Vrm::s_table[i];
    }
    p = object->m_pos;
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
        PageEvent *event;

        ((&this->m_prev->m_seqs)->Find(this->m_prev->m_name))->ResetLinks(-1);
        char n[0x40];
        SceneHook *hook;

        sprintf(n, gHookCloseFormat, this->m_prev->m_name);
        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
        if ((m_flags & FLAG_BACK_ONE) == 0) {
          kind = PageEvent::TYPE_CLOSE_FORWARD;
          name = this->m_prev->m_caller;
        } else {
          kind = PageEvent::TYPE_CLOSE_BACK;
          name = this->m_prev->m_caller;
        }
        event = m_prev->FindEvent(kind, name);
        if (!event) {
          event = m_prev->FindEvent(kind, gEmptyName);
        }
        m_flags &= ~FLAG_OPEN_SEQ;
        if (event && stricmp(event->m_seq->Get(), gNullSeqName)) {
          (&this->m_prev->m_seqs)
              ->Start(event->m_seq, event->m_cont, event->m_back, -1);
          started = 1;
          event->m_seq->Step();
          m_flags |= FLAG_OPEN_SEQ;
        }
        if ((u32)(this->m_prev->m_layer - 2) < 2 && event) {
          int a, b, c, d;

          k->m_fadeTime = event->m_seq->m_duration;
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
      PageEvent *event;
      SceneHook *hook;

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
        Seq *seq = m_seqs.Find(this->m_prev->m_seqName);

        seq->TurnLinks(1, -1);
        seq->FlagObjects(0x180000, 0);
      }
      CobjetAngles::Clear();
      {
        char *n = HookName(gHookPreOpenFormat, this->m_page->m_name);

        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
        }
      }
      if (this->m_page->m_seqName) {
        m_seqs.StartNamed(this->m_page->m_seqName, 0, 0, -1);
      }
      event = 0;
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
          event = m_page->FindEvent(kind, name);
        }
        if (!event) {
          event = m_page->FindEvent(kind, gEmptyName);
        }
        m_flags &= ~FLAG_OPEN_SEQ;
        if (event && stricmp(event->m_seq->Get(), gNullSeqName)) {
          (&this->m_page->m_seqs)
              ->Start(event->m_seq, event->m_cont, event->m_back, -1);
          opened = 1;
          event->m_seq->Step();
          m_flags |= FLAG_OPEN_SEQ;
        }
      }
      m_page->RunRules(PageRule::PHASE_OPENING);
      // The layer's mode SceneLayer::MODE_COLOURS or MODE_COLOURS_UNDRAWN
      // (the two compares, or a range test, build differently)
      if (m_page && (u32)(this->m_page->m_layer - 2) < 2 && event) {
        int a, b, c, d;

        k->m_fadeTime = event->m_seq->m_duration;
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

        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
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
        SceneHook *hook;

        hook = 0;
        m_bindings->FindHook(n, &hook);
        if (hook && hook->m_fn) {
          hook->m_fn(this, (m_flags ^ FLAG_BACK_ONE) & FLAG_BACK_ONE);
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
    page = this->m_prev;
  } else {
    page = this->m_page;
  }
  if (page) {
    page->m_seqs.Step();
  }
  m_seqs.Step();
}

ScenePage *Scene::FindPage(const char *name) {
  int i = 0;
  ScenePage *page = m_pages;

  do {
    if (!stricmp(page->m_name, name)) {
      return page;
    }
    i++;
    page++;
  } while (i < m_pageCount);
  return 0;
}

/* An item made current by name; two names go back instead. */
char gEndMenuName[] = "EndMenu"; // chunk_23's too
char gGoBackName[] = "GoBack";

ScenePage *Scene::OpenPage(const char *name, int dec) {
  ScenePage *page = 0;

  if (!stricmp(name, gEndMenuName)) {
    m_flags |= FLAG_LEAVE;
  } else if (!stricmp(name, gGoBackName)) {
    Back(1);
  } else {
    page = FindPage(name);
    if (dec) {
      m_depth--;
    }
    if (page) {
      PlaySound(Widget::SOUND_PAGE, m_pageSound);
      m_pageSound = -1;
      m_page = page;
    }
  }
  return page;
}

ScenePage *Scene::SetPage(ScenePage *page, int dec) {
  if (dec) {
    m_depth--;
  }
  m_page = page;
  return page;
}

/* Back n items in the history. */
void Scene::Back(int n) {
  if (!(m_flags & FLAG_BACK_JUMP)) {
    PlaySound(Widget::SOUND_BACK_PAGE, m_backSound);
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

void Scene::Press(WidgetList *list) {
  ScenePage *page;
  Widget *widget;
  int *p;
  int i;

  if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
    page = m_prev;
  } else {
    page = m_page;
  }
  Loading::SetStartPhase(2);
  if (!list || !list->m_count) {
    return;
  }
  widget = list->m_widgets[list->m_focus];
  if ((widget->m_flags & Widget::STATE_BITS) != Widget::STATE_PRESSABLE) {
    return;
  }
  m_pageSound = widget->m_sounds[4];
  m_backSound = widget->m_sounds[6];
  widget->ControlsPress(page, list, 1);
  p = m_vars.Find(gCurALSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Selected();
  p = m_vars.Find(gCurALUnSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Unselected();
  m_flags &= ~FLAG_PAGE_ASKED;
  if (widget->m_scripts) {
    for (i = 0; i < widget->m_scriptCount; i++) {
      widget->m_scripts[i].Eval();
    }
  }
  {
    SceneAction *action = 0;

    m_bindings->FindAction(widget->m_name, &action);
    if (action && action->m_fn) {
      action->m_fn(this, SceneAction::WHY_PRESSED, widget);
    }
  }
  if (widget->m_action != Widget::ACTION_SCRIPTS &&
      widget->m_action != Widget::ACTION_STEP) {
    PlaySound(Widget::SOUND_PRESS, widget->m_sounds[Widget::SOUND_PRESS]);
  }
  switch (widget->m_action) {
  case Widget::ACTION_PAGE:
    if (!page->m_callerFromList) {
      strcpy((char *)page->m_caller, widget->m_name);
    } else {
      strcpy((char *)page->m_caller, widget->SelectedName(page));
    }
    if (((WidgetPage *)widget)->m_suffix) {
      char buf[0x40];

      for (i = 0; (u32)i < strlen((char *)page->m_caller); i++) {
        if (page->m_caller[i] == '_') {
          break;
        }
      }
      sprintf(buf, gPageCallerFormat, ((WidgetPage *)widget)->m_page,
              page->m_caller + i + 1);
      OpenPage(buf, ((WidgetPage *)widget)->m_replace);
    } else {
      OpenPage(((WidgetPage *)widget)->m_page,
               ((WidgetPage *)widget)->m_replace);
    }
    break;
  case Widget::ACTION_SET:
    page->GroupShow(((WidgetSet *)widget)->m_shownGroup,
                    WidgetList::SHOW_UNFOCUSED, 0, 1, -1, 1);
    page->RunRules(PageRule::PHASE_LIST_CHANGED);
    page->m_groups[((WidgetSet *)widget)->m_groupIndex].m_value =
        ((WidgetSet *)widget)->m_groupIndex;
    page->GroupShow(((WidgetSet *)widget)->m_shownGroup,
                    WidgetList::SHOW_FOCUSED, 0, 1, -1, 1);
    PlaySound(Widget::SOUND_SET, widget->m_sounds[Widget::SOUND_SET]);
    break;
  case Widget::ACTION_BACK:
    Back(((WidgetBack *)widget)->m_count);
    break;
  case Widget::ACTION_LEAVE:
    m_flags |= FLAG_LEAVE;
    break;
  }
}

void Scene::BackKey(WidgetList *list) {
  ScenePage *page;
  Widget *widget;
  int *p;

  if (m_state == STATE_CLOSING || m_state == STATE_OPEN_DONE) {
    page = m_prev;
  } else {
    page = m_page;
  }
  if (!list || !list->m_count || !(widget = list->m_widgets[list->m_focus])) {
    return;
  }
  if (m_depth >= 2) {
    PlaySound(Widget::SOUND_BACK, widget->m_sounds[Widget::SOUND_BACK]);
  }
  p = m_vars.Find(gCurALSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Selected();
  p = m_vars.Find(gCurALUnSelectName);
  m_vars.SlotOf(p)->m_set = 1;
  *p = widget->Unselected();
  switch (widget->m_action) {
  case Widget::ACTION_SCRIPTS:
  case Widget::ACTION_PAGE:
  case Widget::ACTION_BACK:
  case Widget::ACTION_LEAVE:
    BackOne();
    if (!page->m_callerFromList) {
      strcpy((char *)page->m_caller, widget->m_name);
    } else {
      strcpy((char *)page->m_caller, widget->SelectedName(page));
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

int Scene::Disp(Scene *scene) {
  if (scene) {
    ScenePage *page;

    if (scene->m_state == Scene::STATE_CLOSING ||
        scene->m_state == Scene::STATE_OPEN_DONE) {
      page = scene->m_prev;
    } else {
      page = scene->m_page;
    }
    if (page && page->m_onDisp) {
      page->m_onDisp(scene);
    }
  }
  return 1;
}

/* An entry of a named list, by number. */
int Scene::ScriptPageDLInt(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int value = 0;
  ScenePage *page;
  int i;
  char buf[24];
  SceneList *names;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  i = stack[-1];
  sprintf(buf, "TabInt%02d", stack[-2]);
  names = page->FindList(buf);
  if (names) {
    value = names->m_words[i];
  }
  return value;
}

int Scene::ScriptIf(void *, int *stack, int) {
  return stack[-3] ? stack[-2] : stack[-1];
}

// Read twice, stored once: a named string, not two literals, defined after
// its readers (with -G1024, defined before them, its 9 bytes would make it
// small data to them and its address one la; the original's lui is apart)
extern char gPageListName[];

int Scene::ScriptChangePage(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  ScenePage *page;
  int flags;
  int condition;
  int i;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  condition = stack[-2];
  i = stack[-1];
  if (!(flags & Scene::FLAG_PAGE_ASKED) && condition) {
    scene->m_flags = flags | Scene::FLAG_PAGE_ASKED;
    if (i == -1) {
      scene->m_flags = flags | (Scene::FLAG_PAGE_ASKED | Scene::FLAG_LEAVE);
    } else {
      SceneList *names = page->FindList(gPageListName);

      if (names) {
        scene->OpenPage(names->m_names[i], 0);
      }
    }
  }
  return 0;
}

int Scene::ScriptCondChangePage(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  ScenePage *page;
  int flags;
  int condition;
  int i;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  condition = stack[-3];
  if (!(flags & Scene::FLAG_PAGE_ASKED)) {
    scene->m_flags = flags | Scene::FLAG_PAGE_ASKED;
    if (condition) {
      i = stack[-2];
    } else {
      i = stack[-1];
    }
    if (i == -1) {
      scene->m_flags |= Scene::FLAG_LEAVE;
    } else {
      SceneList *names = page->FindList(gPageListName);

      if (names) {
        scene->OpenPage(names->m_names[i], 0);
      }
    }
  }
  return 0;
}

char gPageListName[] = "PAGELIST";

int Scene::ScriptGoBackPage(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int flags = scene->m_flags;
  int condition = stack[-1];

  if (!(flags & Scene::FLAG_PAGE_ASKED) && condition) {
    scene->m_flags = flags | Scene::FLAG_PAGE_ASKED;
    scene->Back(1);
  }
  return condition;
}

int Scene::ScriptEndMenu(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int condition = stack[-1];
  int flags = scene->m_flags;

  if (!(flags & Scene::FLAG_PAGE_ASKED) && condition) {
    scene->m_flags = flags | (Scene::FLAG_PAGE_ASKED | Scene::FLAG_LEAVE);
  }
  return condition;
}

int Scene::ScriptPlaySnd(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int condition = stack[-2];

  if (condition) {
    scene->PlaySound(-1, scene->m_sounds[stack[-1]]);
  }
  return condition;
}

int Scene::ScriptCondPlaySnd(void *ctx, int *stack, int) {
  Scene *scene = (Scene *)ctx;
  int condition = stack[-3];

  if (condition) {
    scene->PlaySound(-1, scene->m_sounds[stack[-2]]);
  } else {
    scene->PlaySound(-1, scene->m_sounds[stack[-1]]);
  }
  return condition;
}

void Scene::KeyClear(Ev *ev, CModule *module, ScenePlayer *player) {
  int i = player->m_bit;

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
void Scene::KeyPress(Ev *ev, CModule *module, ScenePlayer *player) {
  ScenePlayer *keyPlayer = player;
  Scene *scene = keyPlayer->m_scene;
  ScenePage *page;
  int i;
  int flags;
  int value;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  i = 0;
  if (gSceneKeyTaken[keyPlayer->m_bit - 1]) {
    return;
  }
  flags = scene->m_flags;
  value = ev->val;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == Scene::STATE_TYPING && value == 0xFF) {
    for (; i < 3; i++) {
      WidgetList *list = page->GroupList(i, keyPlayer->m_bit);

      if (list) {
        if (!(list->m_key.m_players & keyPlayer->m_bit)) {
          return;
        }
        list->TextNext(scene);
      }
    }
  } else {
    if (scene->m_state != Scene::STATE_SHOWN) {
      return;
    }
    for (i = 0; i < 3; i++) {
      WidgetList *list = page->GroupList(i, keyPlayer->m_bit);

      if (list) {
        if (!(list->m_key.m_players & keyPlayer->m_bit)) {
          return;
        }
        if (value == (int)list->m_key.m_key) {
          scene->Press(list);
        }
      }
    }
  }
  scene->SetButtonImage();
  gSceneKeyTaken[keyPlayer->m_bit - 1] = 1;
}

/* As Scene::KeyPress, unless the flag 0x200 is set: the letters stepped
 * down, or Scene::BackKey for each entry and again for those whose number
 * (0xFE for 0xFF) is the key. */
void Scene::KeyBack(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  int i;
  int flags;
  int value;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  i = 0;
  flags = scene->m_flags;
  value = ev->val;
  if (flags & Scene::FLAG_NO_BACK) {
    return;
  }
  if (gSceneKeyTaken[player->m_bit - 1]) {
    return;
  }
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == Scene::STATE_TYPING && value == 0xFF) {
    for (; i < 3; i++) {
      WidgetList *list = page->GroupList(i, player->m_bit);

      if (list) {
        if (!(list->m_key.m_players & player->m_bit)) {
          return;
        }
        list->TextPrev(scene);
      }
    }
  } else {
    if (scene->m_state != Scene::STATE_SHOWN) {
      return;
    }
    for (i = 0; i < 3; i++) {
      WidgetList *list = page->GroupList(i, player->m_bit);

      if (list) {
        int n;

        if (!(list->m_key.m_players & player->m_bit)) {
          return;
        }
        scene->BackKey(list);
        n = list->m_key.m_key;
        if (n == 0xFE) {
          n = EV_PRESSED;
        }
        if (value == n) {
          scene->BackKey(list);
        }
      }
    }
  }
  scene->SetButtonImage();
  gSceneKeyTaken[player->m_bit - 1] = 1;
}

void Scene::KeyLeft(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  int flags;
  int value;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->val;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (scene->m_state != Scene::STATE_SHOWN) {
    return;
  }
  list = page->GroupList(0, player->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & player->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusPrev(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeyRight(Ev *ev, CModule *module, ScenePlayer *player) {
  Scene *scene = player->m_scene;
  ScenePage *page;
  int flags;
  int value;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->val;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  if (scene->m_state == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (scene->m_state != Scene::STATE_SHOWN) {
    return;
  }
  list = page->GroupList(0, player->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & player->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusNext(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeyUp(Ev *ev, CModule *module, ScenePlayer *player) {
  ScenePlayer *keyPlayer = player;
  Scene *scene = keyPlayer->m_scene;
  ScenePage *page;
  int flags;
  int value;
  int mode;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->val;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  mode = scene->m_state;
  if (mode == Scene::STATE_TYPING) {
    list = page->GroupList(1, keyPlayer->m_bit);
    if (list) {
      int step;

      if (!(list->m_key.m_players & keyPlayer->m_bit)) {
        return;
      }
      step = 0;
      switch (value) {
      case EV_PRESSED:
        step = 1;
        scene->m_holdTime = gTimer.m_elapsed;
        break;
      case EV_HELD:
        if (!scene->m_holdTime || scene->m_holdTime > REPEAT_DELAY) {
          int repeat = scene->m_repeatTime;

          if (repeat > REPEAT_RATE) {
            scene->m_repeatTime = 0;
            step = 1;
            repeat = 0;
          }
          {
            int n = repeat + gTimer.m_elapsed;

            scene->m_holdTime = 0;
            scene->m_repeatTime = n;
          }
        } else {
          scene->m_holdTime += gTimer.m_elapsed;
        }
        break;
      case 0:
        scene->m_holdTime = 0;
        break;
      }
      if (step) {
        list->WidgetList::LetterUp(scene);
        scene->SetButtonImage();
      }
    }
  }
  if (mode == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (mode != STATE_SHOWN) {
    return;
  }
  list = page->GroupList(1, keyPlayer->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & keyPlayer->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusPrev(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeyDown(Ev *ev, CModule *module, ScenePlayer *player) {
  ScenePlayer *keyPlayer = player;
  Scene *scene = keyPlayer->m_scene;
  ScenePage *page;
  int flags;
  int value;
  int mode;
  WidgetList *list;

  if (scene->m_state == Scene::STATE_CLOSING ||
      scene->m_state == Scene::STATE_OPEN_DONE) {
    page = scene->m_prev;
  } else {
    page = scene->m_page;
  }
  flags = scene->m_flags;
  value = ev->val;
  if (flags & Scene::FLAG_WAIT_RELEASE) {
    if (value) {
      return;
    }
    scene->m_flags = flags & ~Scene::FLAG_WAIT_RELEASE;
  }
  mode = scene->m_state;
  if (mode == Scene::STATE_TYPING) {
    list = page->GroupList(1, keyPlayer->m_bit);
    if (list) {
      int step;

      if (!(list->m_key.m_players & keyPlayer->m_bit)) {
        return;
      }
      step = 0;
      switch (value) {
      case EV_PRESSED:
        step = 1;
        scene->m_holdTime = gTimer.m_elapsed;
        break;
      case EV_HELD:
        if (!scene->m_holdTime || scene->m_holdTime > REPEAT_DELAY) {
          int repeat = scene->m_repeatTime;

          if (repeat > REPEAT_RATE) {
            scene->m_repeatTime = 0;
            step = 1;
            repeat = 0;
          }
          {
            int n = repeat + gTimer.m_elapsed;

            scene->m_holdTime = 0;
            scene->m_repeatTime = n;
          }
        } else {
          scene->m_holdTime += gTimer.m_elapsed;
        }
        break;
      case 0:
        scene->m_holdTime = 0;
        break;
      }
      if (step) {
        list->WidgetList::LetterDown(scene);
        scene->SetButtonImage();
      }
    }
  }
  if (mode == 8) { // a state nothing sets (Scene::m_state)
    return;
  }
  if (mode != STATE_SHOWN) {
    return;
  }
  list = page->GroupList(1, keyPlayer->m_bit);
  if (list) {
    int n;

    if (!(list->m_key.m_players & keyPlayer->m_bit)) {
      return;
    }
    n = list->m_key.m_key;
    if (!n) {
      n = EV_PRESSED;
    }
    if (value == n) {
      list->FocusNext(scene);
    }
  }
  scene->SetButtonImage();
}

void Scene::KeysInit() {
  SetKey(KEY_MENU, 0, 0);
  m_players[0].m_bit = 1;
  m_players[0].m_scene = this;
  m_keys[0].m_player = &m_players[0];
  SetKey(KEY_UP, 0, KeyUp);
  SetKey(KEY_DOWN, 0, KeyDown);
  SetKey(KEY_LEFT, 0, KeyLeft);
  SetKey(KEY_RIGHT, 0, KeyRight);
  SetKey(KEY_PRESS, 0, KeyPress);
  SetKey(KEY_BACK, 0, KeyBack);
  SetKey(KEY_ANY, 0, KeyClear);
  SetKey(KEY_MENU, 1, 0);
  m_players[1].m_bit = 2;
  m_players[1].m_scene = this;
  m_keys[1].m_player = &m_players[1];
  SetKey(KEY_UP, 1, KeyUp);
  SetKey(KEY_DOWN, 1, KeyDown);
  SetKey(KEY_LEFT, 1, KeyLeft);
  SetKey(KEY_RIGHT, 1, KeyRight);
  SetKey(KEY_PRESS, 1, KeyPress);
  SetKey(KEY_BACK, 1, KeyBack);
  SetKey(KEY_ANY, 1, KeyClear);
  SetButtonImage();
}

/* The state from the view's pairs of entries. */
void Scene::SetButtonImage() {
  ScenePage *page = m_page;
  int i;
  WidgetList *list;

  if (!page) {
    return;
  }
  m_image = 0;
  for (i = 0; i < page->m_views + 1; i++) {
    list = page->GroupList(1, i + 1);
    if (list && list->m_wrap != WidgetList::WRAP_FIXED && list->Active(1)) {
      m_image = 3;
    }
    list = page->GroupList(0, i + 1);
    if (list && list->m_wrap != WidgetList::WRAP_FIXED && list->Active(0)) {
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
      ScenePage *page;
      char *t;
      int found, i, found2;

      if (mode == STATE_CLOSING || mode == STATE_OPEN_DONE) {
        page = m_prev;
      } else {
        page = m_page;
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
      for (i = 0; i < (page->m_views + 1) * 3; i++) {
        WidgetList *list = page->GroupList(i, 0);

        if (list && list->m_count &&
            (list->m_widgets[list->m_focus]->m_flags & Widget::STATE_BITS) ==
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
          WidgetList *list = page->GroupList(i, 0);

          if (list) {
            int j;

            for (j = 0; j < list->m_count; j++) {
              Widget *widget = list->m_widgets[j];

              if ((widget->m_flags & Widget::STATE_BITS) &&
                  widget->m_action == Widget::ACTION_TEXT) {
                CobjetText *text;

                text = (widget->m_object->m_flags & Cobjet::FLAG_FLAT)
                           ? ((Cobjet2dVFonts *)widget->m_object)->m_text
                           : ((CobjetVFonts *)widget->m_object)->m_text;
                if ((widget->m_object->m_flags & Cobjet::FLAG_SHOWN) &&
                    (text->m_flags & CobjetText::FLAG_TYPED) &&
                    ((WidgetText *)widget)->m_which > 0) {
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
        if (!page->m_30_9) {
          t = gTexts->Get(page->m_title);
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

void Scene::SetPadTypeKey(int player, SceneKeyFn handler) {
  m_keys[player].m_padType = handler;
}

void Scene::SetKey(int i, int set, SceneKeyFn handler) {
  switch (i) {
  case 0:
    m_keys[set].m_digital[0] = handler;
    m_keys[set].m_analog[0] = handler;
    m_keys[set].m_digital[1] = handler;
    m_keys[set].m_analog[1] = handler;
    m_keys[set].m_digital[2] = handler;
    m_keys[set].m_analog[2] = handler;
    m_keys[set].m_digital[3] = handler;
    m_keys[set].m_analog[3] = handler;
    m_keys[set].m_digital[5] = handler;
    m_keys[set].m_analog[5] = handler;
    m_keys[set].m_digital[4] = handler;
    m_keys[set].m_analog[4] = handler;
    m_keys[set].m_digital[6] = handler;
    m_keys[set].m_analog[6] = handler;
    m_keys[set].m_digital[7] = handler;
    m_keys[set].m_analog[7] = handler;
    m_keys[set].m_digital[13] = handler;
    m_keys[set].m_analog[13] = handler;
    m_keys[set].m_digital[8] = handler;
    m_keys[set].m_analog[8] = handler;
    m_keys[set].m_digital[12] = handler;
    m_keys[set].m_analog[12] = handler;
    m_keys[set].m_digital[14] = handler;
    m_keys[set].m_analogAny = handler;
    break;
  case 21:
    m_keys[set].m_digital[14] = handler;
    m_keys[set].m_analogAny = handler;
    break;
  case 1:
    m_keys[set].m_digital[0] = handler;
    m_keys[set].m_analog[0] = handler;
    break;
  case 2:
    m_keys[set].m_digital[1] = handler;
    m_keys[set].m_analog[1] = handler;
    break;
  case 3:
    m_keys[set].m_digital[3] = handler;
    m_keys[set].m_analog[3] = handler;
    break;
  case 4:
    m_keys[set].m_digital[2] = handler;
    m_keys[set].m_analog[2] = handler;
    break;
  case 5:
    m_keys[set].m_digital[5] = handler;
    m_keys[set].m_analog[5] = handler;
    break;
  case 6:
    m_keys[set].m_digital[4] = handler;
    m_keys[set].m_analog[4] = handler;
    break;
  case 7:
    m_keys[set].m_digital[6] = handler;
    m_keys[set].m_analog[6] = handler;
    break;
  case 8:
    m_keys[set].m_digital[7] = handler;
    m_keys[set].m_analog[7] = handler;
    break;
  case 10:
    m_keys[set].m_digital[8] = handler;
    m_keys[set].m_analog[8] = handler;
    break;
  case 11:
    m_keys[set].m_digital[10] = handler;
    m_keys[set].m_analog[10] = handler;
    break;
  case 12:
    m_keys[set].m_digital[12] = handler;
    m_keys[set].m_analog[12] = handler;
    break;
  case 9:
  case 13:
    m_keys[set].m_digital[13] = handler;
    m_keys[set].m_analog[13] = handler;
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
